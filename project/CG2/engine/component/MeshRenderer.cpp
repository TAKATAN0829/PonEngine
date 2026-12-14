#include "MeshRenderer.h"
#include "GameObject.h"

#include <utility>

MeshRenderer::MeshRenderer(ModelCollection& models, std::string modelFile, std::string textureFile)
	: models_(models), modelFile_(std::move(modelFile)), textureFile_(std::move(textureFile)) {}

//=================================================================================================//
// モデル登録

void MeshRenderer::Initialize() {
	modelId_ = models_.AddModel(gameObject_->GetName(), modelFile_, textureFile_);
	models_.FindModel(modelId_)->owner = gameObject_;
}

//=================================================================================================//
// 描画・終了処理

void MeshRenderer::Draw() {
	// 一覧が読み込みで置き換わった場合、同じIDの別モデルは操作しない。
	ModelInstance* model = models_.FindModel(modelId_);
	if (model && model->owner == gameObject_) {
		model->object->Draw();
	}
}

void MeshRenderer::Finalize() {
	ModelInstance* model = models_.FindModel(modelId_);
	if (model && model->owner == gameObject_) {
		models_.RemoveModel(modelId_);
	}
}
