#pragma once

#include "IScene.h"
#include <string>

/// <summary>
/// シーン工場
/// </summary>
class AbstractSceneFactory {
public:
	// 仮想デストラクタ
	virtual ~AbstractSceneFactory() = default;
	// シーン生成
	virtual IScene* CreateScene(const std::string& sceneName) = 0;
};