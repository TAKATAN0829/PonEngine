#include "GameObject.h"

GameObject::GameObject(std::string name) : name_(std::move(name)) {}

GameObject::~GameObject() {
	dead_ = true;
	// 後から追加した機能から順に終了する。所有者は終了処理中も有効。
	while (!components_.empty()) {
		auto component = std::move(components_.back());
		components_.pop_back();
		component->Finalize();
	}
}

//=================================================================================================//
// 更新処理

void GameObject::Start() {
	// 追加でvectorが再確保されても、ヒープ上のComponentの位置は変わらない。
	for (size_t i = 0; i < frameCount_ && IsActive(); ++i) {
		Component& component = *components_[i];
		if (!component.removed_ && !component.started_) {
			component.started_ = true;
			component.Start();
		}
	}
}

void GameObject::Update(float deltaTime) {
	for (size_t i = 0; i < frameCount_ && IsActive(); ++i) {
		Component& component = *components_[i];
		if (component.started_ && !component.removed_) {
			component.Update(deltaTime);
		}
	}
}

void GameObject::LateUpdate(float deltaTime) {
	for (size_t i = 0; i < frameCount_ && IsActive(); ++i) {
		Component& component = *components_[i];
		if (component.started_ && !component.removed_) {
			component.LateUpdate(deltaTime);
		}
	}
}

//=================================================================================================//
// 描画処理

void GameObject::Draw() {
	const size_t count = components_.size();
	for (size_t i = 0; i < count && IsActive(); ++i) {
		Component& component = *components_[i];
		if (component.started_ && !component.removed_) {
			component.Draw();
		}
	}
}

//=================================================================================================//
// 削除予約の反映

void GameObject::RemoveDeletedComponents() {
	for (size_t i = components_.size(); i > 0; --i) {
		if (components_[i - 1]->removed_) {
			auto component = std::move(components_[i - 1]);
			components_.erase(components_.begin() + (i - 1));
			component->Finalize();
		}
	}
}
