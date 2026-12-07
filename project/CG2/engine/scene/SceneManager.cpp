#include "SceneManager.h"

// C++
#include <cassert>

//=================================================================================================//
// 初期化処理

void SceneManager::Initialize(const SceneContext& context) {
	context_ = context;
	context_.sceneManager = this;
	currentScene_ = nullptr;
	nextScene_ = nullptr;
	sceneFactory_ = nullptr;
}

//=================================================================================================//
// 次シーンの予約

void SceneManager::ChangeScene(const std::string& sceneName) {
	assert(sceneFactory_ != nullptr);
	if (sceneFactory_ == nullptr || nextScene_ != nullptr) {
		return;
	}

	// 生成だけを行い、現在のシーンは次の更新の先頭まで残す。
	// 未登録の名前ならnullptrになり、現在のシーンを維持する。
	nextScene_ = sceneFactory_->CreateScene(sceneName);
}

//=================================================================================================//
// 更新処理

void SceneManager::Update(Input* input, bool isPlaying, const Matrix4x4* viewProjectionMatrix, const Matrix4x4* cameraMatrix) {

	//===========================================//
	// 予約されたシーンへの切り替え
	//===========================================//

	if (nextScene_ != nullptr) {
		if (currentScene_ != nullptr) {
			currentScene_->Finalize();
			delete currentScene_;
		}

		// 新しいシーンの初期化中にも、次の予約を受け付けられるようにする。
		currentScene_ = nextScene_;
		nextScene_ = nullptr;
		currentScene_->Initialize(context_);
	}

	//===========================================//
	// CurrentScene更新
	//===========================================//

	if (currentScene_ != nullptr) {
		currentScene_->Update(input, isPlaying, viewProjectionMatrix, cameraMatrix);
	}
}

//=================================================================================================//
// 描画処理

void SceneManager::Draw() {

	//===========================================//
	// CurrentScene描画
	//===========================================//

	if (currentScene_ != nullptr) {
		currentScene_->Draw();
	}
}

//=================================================================================================//
// 終了処理

void SceneManager::Finalize() {

	// 予約中のシーンは未初期化なので、Finalizeせずに破棄する。
	delete nextScene_;
	nextScene_ = nullptr;
	sceneFactory_ = nullptr;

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