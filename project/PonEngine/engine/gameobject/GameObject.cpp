#include "GameObject.h"
#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif

void GameObject::DrawImGui() {
#ifdef USE_IMGUI
	// 同名のオブジェクトでも開閉状態や入力先が混ざらないようにする。
	ImGui::PushID(this);
	if (ImGui::TreeNode("object", "%s", name_.c_str())) {
		ImGui::Checkbox("Active", &active_);
		if (ImGui::TreeNodeEx("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
			auto& local = transform_.local_;
			ImGui::DragFloat3("Position", &local.translate.x, 0.01f);
			ImGui::DragFloat3("Rotation (rad)", &local.rotate.x, 0.01f);
			ImGui::DragFloat3("Scale", &local.scale.x, 0.01f);
			ImGui::TreePop();
		}

		const size_t count = components_.size();
		for (size_t i = 0; i < count && !dead_; ++i) {
			Component* component = components_[i].get();
			if (!component->removed_) {
				ImGui::PushID(component);
				component->DrawImGui();
				ImGui::PopID();
			}
		}
		ImGui::TreePop();
	}
	ImGui::PopID();
#endif
}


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
