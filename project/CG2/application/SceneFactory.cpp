#include "SceneFactory.h"
#include "TitleScene.h"
#include "GameScene.h"

//=================================================================================================//
// シーン生成

IScene* SceneFactory::CreateScene(const std::string& sceneName) {
	// 次のシーンの生成
	IScene* newScene = nullptr;

	if (sceneName == "TITLE") {
		newScene = new TitleScene();
	} else if (sceneName == "GAMEPLAY") {
		newScene = new GameScene();
	}

	return newScene;
}
