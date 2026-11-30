#include "SceneManager.h"

// C++
#include <cassert>

//=================================================================================================//
// 初期化処理

void SceneManager::Initialize(const SceneContext& context, IScene* firstScene) {

	assert(firstScene);

	// 最初のシーン設定
	currentScene_ = firstScene;
	currentScene_->Initialize(context);
}

//=================================================================================================//
// 更新処理

void SceneManager::Update(Input* input, bool isPlaying, const Matrix4x4* viewProjectionMatrix, const Matrix4x4* cameraMatrix) {

	//===========================================//
	// CurrentScene更新
	//===========================================//

	currentScene_->Update(input, isPlaying, viewProjectionMatrix, cameraMatrix);
}

//=================================================================================================//
// 描画処理

void SceneManager::Draw() {

	//===========================================//
	// CurrentScene描画
	//===========================================//

	currentScene_->Draw();
}

//=================================================================================================//
// 終了処理

void SceneManager::Finalize() {

	//===========================================//
	// CurrentScene解放
	//===========================================//

	if (currentScene_ != nullptr) {

		currentScene_->Finalize();

		delete currentScene_;

		currentScene_ = nullptr;
	}

}

//=================================================================================================//
// モデル一覧の取得

ModelCollection* SceneManager::GetModelCollection() {

	if (currentScene_ != nullptr) {
		return currentScene_->GetModelCollection();
	}

	return nullptr;
}