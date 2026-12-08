#pragma once

#include <memory>

// 自作
#include "IScene.h"
#include "ModelCollection.h"
#include "Input.h"
#include "AbstractSceneFactory.h"

class SceneManager {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(const SceneContext& context);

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

	//===========================================//
	// シーンファクトリー
	//===========================================//

	// Frameworkが所有するファクトリーを借りる。ここでは解放しない。
	void SetSceneFactory(AbstractSceneFactory* sceneFactory) { sceneFactory_ = sceneFactory; }

	//===========================================//
	// 次シーンの予約
	//===========================================//

	void ChangeScene(const std::string& sceneName);

private:

	//===========================================//
	// 現在のシーン
	//===========================================//

	std::unique_ptr<IScene> currentScene_;
	std::unique_ptr<IScene> nextScene_;
	SceneContext context_;

	//===========================================//
	// シーンファクトリー
	//===========================================//

	AbstractSceneFactory* sceneFactory_;
};
