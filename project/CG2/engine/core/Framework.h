#pragma once

#include <memory>

#include "Engine.h"
#include "SceneManager.h"
#include "ImGuiSystem.h"
#include "AbstractSceneFactory.h"
#ifdef USE_IMGUI
#include "../../editor/Editor.h"
#endif

// 共通機能の起動・更新・描画・終了と、ゲーム全体の実行順を管理する。
class Framework {
public:
	virtual ~Framework() = default;

	//===========================================//
	// 実行処理
	//===========================================//

	void Run();

	//===========================================//
	// 初期化
	//===========================================//

	virtual void Initialize();

	//===========================================//
	// 更新
	//===========================================//

	virtual void Update();

	//===========================================//
	// 描画
	//===========================================//

	virtual void Draw() = 0;

	//===========================================//
	// 終了
	//===========================================//

	virtual void Finalize();

	//===========================================//
	// 終了要求の確認
	//===========================================//

	bool IsEndRequest() const { return engine_.IsEndRequest(); }

protected:
	// エンジン
	Engine engine_;
	// シーン
	SceneManager sceneManager_;

	// MyGameで生成し、Frameworkが所有・解放する。
	std::unique_ptr<AbstractSceneFactory> sceneFactory_;

private:
	ImGuiSystem imGuiSystem_;
#ifdef USE_IMGUI
	Editor editor_;
#endif

};
