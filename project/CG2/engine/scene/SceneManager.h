#pragma once

// 自作
#include "IScene.h"
#include "ModelCollection.h"
#include "ModelRenderer.h"
#include "Input.h"

class SceneManager {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(const SceneContext& context, IScene* firstScene);

	//===========================================//
	// 更新処理
	//===========================================//

	void Update(Input* input, bool isPlaying, const Matrix4x4* viewProjectionMatrix, const Matrix4x4* cameraMatrix);

	//===========================================//
	// 描画処理
	//===========================================//

	void Draw();

	//===========================================//
	// モデル一覧の取得
	//===========================================//

	ModelCollection* GetModelCollection();

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize();

private:

	//===========================================//
	// 現在のシーン
	//===========================================//

	IScene* currentScene_;
};
