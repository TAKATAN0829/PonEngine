#pragma once
#include "AbstractSceneFactory.h"

// このゲーム用のシーンを生成する。
class SceneFactory : public AbstractSceneFactory {
public:
	//===========================================//
	// シーン生成
	//===========================================//

	std::unique_ptr<IScene> CreateScene(const std::string& sceneName) override;
};
