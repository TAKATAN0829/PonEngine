#ifdef USE_IMGUI
#include "Rigidbody.h"
#include "Collider.h"
#include "imgui/imgui.h"


//=================================================================================================//
// 質量と重力の設定

void Rigidbody::DrawImGui() {
	if (ImGui::TreeNode("Rigidbody")) {
		float mass = GetMass();
		if (ImGui::DragFloat("Mass", &mass, 0.05f)) {
			SetMass(mass);
		}
		ImGui::Checkbox("Gravity", &isGravityEnabled_);
		ImGui::TreePop();
	}
}

//=================================================================================================//
// 箱の寸法設定

void BoxCollider::DrawImGui() {
	if (ImGui::TreeNode("BoxCollider")) {
		Vector3 size = GetSize();
		if (ImGui::DragFloat3("Size", &size.x, 0.01f)) {
			SetSize(size);
		}
		ImGui::TreePop();
	}
}

//=================================================================================================//
// 球の半径設定

void SphereCollider::DrawImGui() {
	if (ImGui::TreeNode("SphereCollider")) {
		float radius = GetRadius();
		if (ImGui::DragFloat("Radius", &radius, 0.01f)) {
			SetRadius(radius);
		}
		ImGui::TreePop();
	}
}
#endif
