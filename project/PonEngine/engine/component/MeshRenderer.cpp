#include "MeshRenderer.h"
#include "GameObject.h"

#include <utility>

#ifdef USE_IMGUI
#include "imgui/imgui.h"

void MeshRenderer::DrawImGui() {
	ModelInstance* model = models_.FindModel(modelId_);
	if (!model || model->owner != gameObject_) {
		return;
	}

	// モデルの描画設定
	if (ImGui::TreeNode("MeshRenderer")) {
		auto& data = model->data;
		ImGui::TextUnformatted(data.modelFile.c_str());
		ImGui::ColorEdit4("Color", &data.color.x);
		ImGui::Checkbox("Lighting", &data.enableLighting);
		ImGui::DragFloat("Shininess", &data.shininess, 0.1f, 0.01f, 256.0f);
		ImGui::Checkbox("UseRootNodeMatrix", &data.useRootNodeMatrix);
		ImGui::TreePop();
	}
}
#endif

//=================================================================================================//
// モデルの登録情報

MeshRenderer::MeshRenderer(ModelCollection& models, std::string modelFile, std::string textureFile)
	: models_(models), modelFile_(std::move(modelFile)), textureFile_(std::move(textureFile)) {}

//=================================================================================================//
// モデル登録

void MeshRenderer::Initialize() {
	modelId_ = models_.AddModel(gameObject_->GetName(), modelFile_, textureFile_);
	// モデル一覧の一括描画から外し、所有者の有効状態に合わせて描画する。
	models_.FindModel(modelId_)->owner = gameObject_;
}

//=================================================================================================//
// 描画処理

void MeshRenderer::Draw() {
	// 一覧が読み込みで置き換わった場合、同じIDの別モデルは操作しない。
	ModelInstance* model = models_.FindModel(modelId_);
	if (model && model->owner == gameObject_) {
		model->object->Draw();
	}
}

//=================================================================================================//
// 終了処理

void MeshRenderer::Finalize() {
	ModelInstance* model = models_.FindModel(modelId_);
	if (model && model->owner == gameObject_) {
		models_.RemoveModel(modelId_);
	}
}
