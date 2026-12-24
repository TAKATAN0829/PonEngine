#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif
#include "LightStructs.h"

//=================================================================================================//
// 平行光源の設定

void DirectionalLight::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("DirectionalLight")) {
		ImGui::PushID(this);
		ImGui::ColorEdit4("Color", &color.x);
		ImGui::SliderFloat3("Direction", &direction.x, -1.0f, 1.0f);
		ImGui::DragFloat("Intensity", &intensity, 0.01f, 0.0f, 10.0f);
		ImGui::PopID();
	}
	ImGui::End();
#endif
}

//=================================================================================================//
// 点光源の設定

void PointLight::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("PointLight")) {
		ImGui::PushID(this);
		ImGui::ColorEdit4("Color", &color.x);
		ImGui::DragFloat3("Position", &position.x, 0.1f);
		ImGui::DragFloat("Intensity", &intensity, 0.01f, 0.0f, 10.0f);
		ImGui::DragFloat("Radius", &radius, 0.1f, 0.01f, 100.0f);
		ImGui::DragFloat("Decay", &decay, 0.01f, 0.0f, 10.0f);
		ImGui::PopID();
	}
	ImGui::End();
#endif
}

//=================================================================================================//
// スポットライトの設定

void SpotLight::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("SpotLight")) {
		ImGui::PushID(this);
		ImGui::ColorEdit4("Color", &color.x);
		ImGui::DragFloat3("Position", &position.x, 0.1f);
		ImGui::DragFloat("Intensity", &intensity, 0.01f, 0.0f, 10.0f);
		ImGui::SliderFloat3("Direction", &direction.x, -1.0f, 1.0f);

		// 照射距離と角度による減衰
		ImGui::DragFloat("Distance", &distance, 0.1f, 0.01f, 100.0f);
		ImGui::DragFloat("Decay", &decay, 0.01f, 0.0f, 10.0f);
		ImGui::SliderFloat("CosAngle", &cosAngle, 0.0f, 1.0f);
		ImGui::SliderFloat("CosFalloffStart", &cosFalloffStart, 0.0f, 1.0f);
		ImGui::PopID();
	}
	ImGui::End();
#endif
}
