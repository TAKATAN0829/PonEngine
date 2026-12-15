#pragma once

#include <vector>
#include "EngineStructs.h"

class Object3dPipeline;
struct ModelInstance;

class ModelRenderer {
public:
	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(Object3dPipeline* object3dPipeline);

	//===========================================//
	// モデルの描画準備
	//===========================================//

	void CreateObject(ModelInstance& model);

	//===========================================//
	// 更新・描画処理
	//===========================================//

	void Update(const std::vector<ModelInstance>& models, const Matrix4x4& viewProjectionMatrix);
	void Draw(const std::vector<ModelInstance>& models);

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize();

private:
	Object3dPipeline* object3dPipeline_;
};
