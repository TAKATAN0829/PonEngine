#pragma once

#include <memory>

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
	virtual std::unique_ptr<IScene> CreateScene(const std::string& sceneName) = 0;
};