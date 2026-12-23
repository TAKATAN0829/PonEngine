#include "GameObjectManager.h"
#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif

//=================================================================================================//
// 生成時の状態設定

GameObjectManager::GameObjectManager() {
	isFinalizing_ = false;
}

//=================================================================================================//
// 終了処理

GameObjectManager::~GameObjectManager() {
	Finalize();
}

//=================================================================================================//
// 生成・名前検索

GameObject* GameObjectManager::Create(const std::string& name) {
	if (isFinalizing_) {
		return nullptr;
	}
	objects_.push_back(std::make_unique<GameObject>(name));
	return objects_.back().get();
}

GameObject* GameObjectManager::Find(const std::string& name) const {
	for (const auto& object : objects_) {
		if (!object->IsDead() && object->GetName() == name) {
			return object.get();
		}
	}
	return nullptr;
}

//=================================================================================================//
// 更新処理

void GameObjectManager::Update(float deltaTime) {

	//===========================================//
	// 更新対象の確定と開始処理
	//===========================================//

	// 全員の対象数を先に確定する。処理中に生成したものは次回から参加する。
	const size_t count = objects_.size();
	for (size_t i = 0; i < count; ++i) {
		objects_[i]->frameCount_ = objects_[i]->components_.size();
	}
	for (size_t i = 0; i < count; ++i) {
		objects_[i]->Start();
	}

	//===========================================//
	// コンポーネントの更新
	//===========================================//

	// ポーズ中も初期表示と破棄予約は反映する。
	if (deltaTime > 0.0f) {
		for (size_t i = 0; i < count; ++i) {
			objects_[i]->Update(deltaTime);
		}
	}

	//===========================================//
	// 物理演算
	//===========================================//

	// Start前に確定した範囲だけを対象にし、移動結果を追従処理の前に反映する。
	physics_.Update({ objects_.data(), count }, deltaTime);

	if (deltaTime > 0.0f) {
		// 追従処理が全員の移動結果を参照できるように分ける。
		for (size_t i = 0; i < count; ++i) {
			objects_[i]->LateUpdate(deltaTime);
		}
	}

	//===========================================//
	// 更新結果の反映
	//===========================================//

	// 行列の更新とコンポーネントの削除
	for (size_t i = 0; i < count; ++i) {
		GameObject& object = *objects_[i];
		if (object.IsActive()) {
			object.transform_.UpdateMatrix();
		}
		object.RemoveDeletedComponents();
	}

	//===========================================//
	// 破棄予約の反映
	//===========================================//

	// 走査中の参照を無効にしないよう、全員の更新後に一覧から外して解放する。
	for (size_t i = count; i > 0; --i) {
		if (objects_[i - 1]->IsDead()) {
			// 親が消えた後に子の行列計算が解放済みのTransformを参照しないようにする。
			Transform* parent = &objects_[i - 1]->GetTransform();
			for (const auto& child : objects_) {
				if (child->GetTransform().GetParent() == parent) {
					child->GetTransform().SetParent(nullptr);
				}
			}
			physics_.Remove(*objects_[i - 1]);
			auto removed = std::move(objects_[i - 1]);
			objects_.erase(objects_.begin() + (i - 1));
		}
	}
}

//=================================================================================================//
// 描画処理

void GameObjectManager::Draw() {
	const size_t count = objects_.size();
	for (size_t i = 0; i < count; ++i) {
		objects_[i]->Draw();
	}
}

//=================================================================================================//
// 終了処理

void GameObjectManager::Finalize() {
	isFinalizing_ = true;
	// GameObjectを解放する前に、物理空間が保持する参照を破棄する。
	physics_.Clear();
	while (!objects_.empty()) {
		auto object = std::move(objects_.back());
		objects_.pop_back();
	}
	isFinalizing_ = false;
}

//=================================================================================================//
// パラメーターの描画

void GameObjectManager::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("Game Objects")) {
		// 操作中に生成したオブジェクトは次のフレームから表示する。
		const size_t count = objects_.size();
		for (size_t i = 0; i < count; ++i) {
			if (!objects_[i]->IsDead()) {
				objects_[i]->DrawImGui();
			}
		}
	}
	ImGui::End();
#endif
}
