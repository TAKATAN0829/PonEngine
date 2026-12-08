#include "MyGame.h"
#include "SceneFactory.h"

//=================================================================================================//
// 初期化処理

void MyGame::Initialize() {
	// 共通機能を準備してから、このゲームの最初のシーンを登録する。
	Framework::Initialize();
	sceneFactory_ = std::make_unique<SceneFactory>();
	sceneManager_.SetSceneFactory(sceneFactory_.get());
	sceneManager_.ChangeScene("TITLE");
}

//=================================================================================================//
// 更新処理

void MyGame::Update() {
	Framework::Update();
}

//=================================================================================================//
// 描画処理

void MyGame::Draw() {
	Framework::Draw();
}

//=================================================================================================//
// 終了処理

void MyGame::Finalize() {
	Framework::Finalize();
}
