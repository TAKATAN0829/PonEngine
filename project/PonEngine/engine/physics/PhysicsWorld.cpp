#include "PhysicsWorld.h"
#include "Collider.h"
#include "GameObject.h"
#include "Rigidbody.h"

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/BroadPhase/ObjectVsBroadPhaseLayerFilterTable.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>
#include <Jolt/Physics/Collision/TransformedShape.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>

#include <algorithm>
#include <stdexcept>
#include <unordered_map>

namespace {
//=================================================================================================//
// Joltの初期化・終了処理

// Joltの型登録はプロセス共通。シーン切り替え時に他のワールドの登録を消さない。
struct JoltRuntime {
	JoltRuntime() {
		JPH::RegisterDefaultAllocator();
		JPH::Factory::sInstance = new JPH::Factory();
		JPH::RegisterTypes();
	}

	~JoltRuntime() {
		JPH::UnregisterTypes();
		delete JPH::Factory::sInstance;
		JPH::Factory::sInstance = nullptr;
	}
};

//=================================================================================================//
// 座標と回転角の型変換

JPH::Vec3 ToJolt(const Vector3& value) {
	return { value.x, value.y, value.z };
}

Vector3 FromJolt(JPH::Vec3Arg value) {
	return { value.GetX(), value.GetY(), value.GetZ() };
}

//=================================================================================================//
// ボディの登録情報

// 形状や質量が変更されたときだけボディを作り直す。
struct BodySettings {
	Collider::Shape shape;
	float width;
	float height;
	float depth;
	float mass;

	bool operator==(const BodySettings&) const = default;
};

struct Body {
	JPH::BodyID id;
	BodySettings settings;
};
}

//=================================================================================================//
// 物理空間の管理

struct PhysicsWorld::Impl {
	// 衝突判定のレイヤーと組み合わせ
	JPH::BroadPhaseLayerInterfaceTable layers{ 2, 2 };
	JPH::ObjectLayerPairFilterTable pairs{ 2 };
	std::unique_ptr<JPH::ObjectVsBroadPhaseLayerFilterTable> filter;

	// 物理演算に使用する作業領域と実行環境
	JPH::TempAllocatorMalloc allocator;
	JPH::JobSystemSingleThreaded jobs{ JPH::cMaxPhysicsJobs };
	JPH::PhysicsSystem system;

	// GameObjectはシーン側が所有し、解放前に対応するボディを削除する。
	std::unordered_map<GameObject*, Body> bodies;
	// 次の更新へ持ち越す秒数
	double remaining = 0.0;

	//===========================================//
	// 物理空間の初期化
	//===========================================//

	Impl() {
		// 固定物同士の判定を省き、動く物体とだけ判定する。
		layers.MapObjectToBroadPhaseLayer(kStatic, JPH::BroadPhaseLayer(0));
		layers.MapObjectToBroadPhaseLayer(kDynamic, JPH::BroadPhaseLayer(1));
		pairs.EnableCollision(kStatic, kDynamic);
		pairs.EnableCollision(kDynamic, kDynamic);
		filter = std::make_unique<JPH::ObjectVsBroadPhaseLayerFilterTable>(layers, 2, pairs, 2);
		system.Init(4096, 0, 8192, 4096, layers, *filter, pairs);
	}

	//===========================================//
	// ボディの登録・同期
	//===========================================//

	void Sync(GameObject& object, const Collider& collider, const Rigidbody* rigidbody) {

		//==============//
		// 形状と質量の取得

		const Vector3& size = collider.GetSize();
		float mass = 0.0f;
		if (rigidbody != nullptr) {
			mass = rigidbody->GetMass();
		}
		const BodySettings settings{ collider.GetShape(), size.x, size.y, size.z, mass };

		//==============//
		// 位置と回転の取得

		const auto& local = object.GetTransform().GetLocalTransform();
		const auto position = ToJolt(local.translate);
		const auto rotation = JPH::Quat::sEulerAngles(ToJolt(local.rotate));
		// ボディの検索
		auto& api = system.GetBodyInterface();
		auto it = bodies.find(&object);
		if (it != bodies.end() && it->second.settings != settings) {
			Remove(object);
			it = bodies.end();
		}

		//==============//
		// ボディの生成・姿勢の反映

		auto activation = JPH::EActivation::DontActivate;
		if (rigidbody != nullptr) {
			activation = JPH::EActivation::Activate;
		}
		if (it == bodies.end()) {
			JPH::RefConst<JPH::Shape> shape;
			if (settings.shape == Collider::Shape::Box) {
				shape = new JPH::BoxShape(ToJolt(size) * 0.5f);
			} else {
				shape = new JPH::SphereShape(size.x * 0.5f);
			}

			// Rigidbodyの有無で運動の種類と衝突レイヤーを揃える。
			auto motionType = JPH::EMotionType::Static;
			JPH::ObjectLayer layer = kStatic;
			if (rigidbody != nullptr) {
				motionType = JPH::EMotionType::Dynamic;
				layer = kDynamic;
			}
			JPH::BodyCreationSettings info(shape, position, rotation, motionType, layer);

			// 質量の設定
			if (rigidbody) {
				info.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
				info.mMassPropertiesOverride.mMass = settings.mass;
			}

			// 物理ボディの登録
			const auto id = api.CreateAndAddBody(info, activation);
			if (id.IsInvalid()) {
				throw std::runtime_error("Jolt body capacity exceeded");
			}
			it = bodies.emplace(&object, Body{ id, settings }).first;
		} else {
			// ゲーム側で位置を変えた場合だけ反映し、静止した物体を毎回起こさない。
			api.SetPositionAndRotationWhenChanged(it->second.id, position, rotation, activation);
		}

		if (rigidbody) {
			// 重力の切り替え時に休止中のボディも計算対象へ戻す。
			float gravity = 0.0f;
			if (rigidbody->GetUseGravity()) {
				gravity = 1.0f;
			}
			if (api.GetGravityFactor(it->second.id) != gravity) {
				api.SetGravityFactor(it->second.id, gravity);
				api.ActivateBody(it->second.id);
			}
		}
	}

	//===========================================//
	// ボディの削除
	//===========================================//

	void Remove(GameObject& object) {
		auto it = bodies.find(&object);
		if (it == bodies.end()) {
			return;
		}
		auto& api = system.GetBodyInterface();
		// 床を消したとき、その上で休止している物体も落下を再開させる。
		const auto bounds = api.GetTransformedShape(it->second.id).GetWorldSpaceBounds();
		api.RemoveBody(it->second.id);
		api.ActivateBodiesInAABox(bounds, {}, {});
		api.DestroyBody(it->second.id);
		bodies.erase(it);
	}
};

PhysicsWorld::PhysicsWorld() = default;
PhysicsWorld::~PhysicsWorld() = default;

//=================================================================================================//
// 更新処理

void PhysicsWorld::Update(std::span<const std::unique_ptr<GameObject>> objects, float deltaTime) {

	//===========================================//
	// ボディの登録・同期
	//===========================================//

	for (const auto& object : objects) {
		auto* collider = object->GetComponent<Collider>();
		// 親を持つ座標はローカル空間なので、ワールド座標として登録しない。
		if (!object->IsActive() || !collider || !collider->IsStarted() || object->GetTransform().GetParent()) {
			Remove(*object);
			continue;
		}

		// Colliderを使わないシーンでは物理空間を確保しない。
		if (!impl_) {
			static JoltRuntime runtime;
			impl_ = std::make_unique<Impl>();
		}
		auto* rigidbody = object->GetComponent<Rigidbody>();
		if (rigidbody != nullptr && !rigidbody->IsStarted()) {
			rigidbody = nullptr;
		}
		impl_->Sync(*object, *collider, rigidbody);
	}

	if (!impl_ || deltaTime <= 0.0f) {
		return;
	}

	//===========================================//
	// 固定時間ステップでの物理演算
	//===========================================//

	// 時間倍率を反映済みの秒数を蓄積する。端数を次回へ残し、過負荷時は最大12回に制限する。
	impl_->remaining += std::min<double>(deltaTime, kMaxSteps * kStep);
	if (impl_->remaining < kStep) {
		return;
	}
	while (impl_->remaining >= kStep) {
		const auto error = impl_->system.Update(static_cast<float>(kStep), 1, &impl_->allocator, &impl_->jobs);
		if (error != JPH::EPhysicsUpdateError::None) {
			throw std::runtime_error("Jolt physics update capacity exceeded");
		}
		impl_->remaining -= kStep;
	}

	//===========================================//
	// Transformの更新
	//===========================================//

	// 全ボディの計算終了後、LateUpdateで参照できるように位置と回転を書き戻す。
	for (const auto& [object, body] : impl_->bodies) {
		if (body.settings.mass > 0.0f) {
			JPH::RVec3 position;
			JPH::Quat rotation;
			impl_->system.GetBodyInterface().GetPositionAndRotation(body.id, position, rotation);
			object->GetTransform().SetTranslate(FromJolt(position));
			object->GetTransform().SetRotate(FromJolt(rotation.GetEulerAngles()));
		}
	}
}

//=================================================================================================//
// ボディの削除

void PhysicsWorld::Remove(GameObject& object) {
	if (impl_) {
		impl_->Remove(object);
	}
}

//=================================================================================================//
// 物理空間の解放

void PhysicsWorld::Clear() {
	impl_.reset();
}
