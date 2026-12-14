#include "GameObjectManager.h"

GameObjectManager::~GameObjectManager() {
	Finalize();
}

//=================================================================================================//
// 生成・名前検索

GameObject* GameObjectManager::Create(const std::string& name) {
	if (finalizing_) {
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
	// 全員の対象数を先に確定する。処理中に生成したものは次回から参加する。
	const size_t count = objects_.size();
	for (size_t i = 0; i < count; ++i) {
		objects_[i]->frameCount_ = objects_[i]->components_.size();
	}
	for (size_t i = 0; i < count; ++i) {
		objects_[i]->Start();
	}

	// ポーズ中も初期表示と破棄予約は反映する。
	if (deltaTime > 0.0f) {
		for (size_t i = 0; i < count; ++i) {
			objects_[i]->Update(deltaTime);
		}
		// 追従処理が全員の移動結果を参照できるように分ける。
		for (size_t i = 0; i < count; ++i) {
			objects_[i]->LateUpdate(deltaTime);
		}
	}

	for (size_t i = 0; i < count; ++i) {
		GameObject& object = *objects_[i];
		if (object.IsActive()) {
			object.transform_.UpdateMatrix();
		}
		object.RemoveDeletedComponents();
	}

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
			auto removed = std::move(objects_[i - 1]);
			objects_.erase(objects_.begin() + (i - 1));
		}
	}
}

//=================================================================================================//
// 描画・終了処理

void GameObjectManager::Draw() {
	const size_t count = objects_.size();
	for (size_t i = 0; i < count; ++i) {
		objects_[i]->Draw();
	}
}

void GameObjectManager::Finalize() {
	finalizing_ = true;
	while (!objects_.empty()) {
		auto object = std::move(objects_.back());
		objects_.pop_back();
	}
	finalizing_ = false;
}
