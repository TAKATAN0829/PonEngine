#include "ModelRenderer.h"
#include "Animator.h"
#include "GameObject.h"
#include "ModelCollection.h"
#include "ModelManager.h"
#include "Object3dPipeline.h"
#include <cassert>

//=================================================================================================//
// 初期化処理

void ModelRenderer::Initialize(Object3dPipeline* object3dPipeline) {
	assert(object3dPipeline != nullptr);
	object3dPipeline_ = object3dPipeline;
}

//=================================================================================================//
// モデルの描画準備

void ModelRenderer::CreateObject(ModelInstance& model) {
	// データ読み込み
	ModelManager::GetInstance()->LoadModel(model.data.modelFile);

	// 生成
	if (model.object == nullptr) {
		model.object = std::make_unique<Object3d>();
		model.object->Initialize(object3dPipeline_);
	}
	Object3d* object = model.object.get();
	object->SetModel(ModelManager::GetInstance()->FindModel(model.data.modelFile));

	// テクスチャ設定
	if (!model.data.textureFile.empty()) {
		object->SetTexture(model.data.textureFile);
	}
}

//=================================================================================================//
// 更新処理

void ModelRenderer::Update(const std::vector<ModelInstance>& models, const Matrix4x4& viewProjectionMatrix) {
	for (const ModelInstance& model : models) {
		// データの反映
		Object3d& object = *model.object;
		object.SetTransform(model.data.transform);
		object.SetColor(model.data.color);
		object.SetEnableLighting(model.data.enableLighting);
		object.SetShininess(model.data.shininess);
		object.SetUseRootNodeMatrix(model.data.useRootNodeMatrix);

		// 行列の更新
		const Animator* animator = nullptr;
		if (model.owner != nullptr) {
			animator = model.owner->GetComponent<Animator>();
		}
		object.Update(viewProjectionMatrix, animator);
	}
}

//=================================================================================================//
// 描画処理

void ModelRenderer::Draw(const std::vector<ModelInstance>& models) {
	object3dPipeline_->DrawSettingCommon();
	for (const ModelInstance& model : models) {
		// GameObjectに属するモデルはMeshRenderer側で一度だけ描画する。
		if (!model.owner) {
			model.object->Draw();
		}
	}
}

//=================================================================================================//
// 終了処理

void ModelRenderer::Finalize() {
	object3dPipeline_ = nullptr;
}
