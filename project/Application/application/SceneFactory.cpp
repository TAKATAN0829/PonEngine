#include "SceneFactory.h"
#include "TitleScene.h"
#include "GameScene.h"

//=================================================================================================//
// シーン生成

std::unique_ptr<IScene> SceneFactory::CreateScene(const std::string& sceneName) {
	// 次のシーンの生成
	std::unique_ptr<IScene> newScene = nullptr;

	if (sceneName == "TITLE") {
		newScene = std::make_unique<TitleScene>();
	} else if (sceneName == "GAMEPLAY") {
		newScene = std::make_unique<GameScene>();
	}

	return newScene;
}
