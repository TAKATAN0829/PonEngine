#pragma once

// 自作
#include "WinApp.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "Input.h"
#include "AudioSystem.h"
#include "ShaderCompiler.h"
#include "Object3dPipeline.h"
#include "SpriteCommon.h"
#include "ParticleRenderer.h"
#include "IScene.h"

class Engine {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize();

	//===========================================//
	// 更新処理
	//===========================================//

	void Update();

	//===========================================//
	// 描画処理
	//===========================================//

	void PreDraw();
	void PostDraw();

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize ();

	//===========================================//
	// 終了要求の確認
	//===========================================//

	bool IsEndRequest() const { return endRequest_; }

	// 共通機能を借りる。所有権はEngineに残る。
	WinApp* GetWindow() const { return winApp_; }
	DirectXCommon* GetDirectXCommon() const { return dxCommon_; }
	SrvManager* GetSrvManager() const { return srvManager_; }
	Input* GetInput() const { return input_; }
	SceneContext GetSceneContext() const;

private:

	//===========================================//
	// ゲーム終了フラグ
	//===========================================//

	bool endRequest_;

	//===========================================//
	// Window
	//===========================================//

	WinApp* winApp_ = nullptr;

	//===========================================//
	// DirectXCommon
	//===========================================//

	DirectXCommon* dxCommon_ = nullptr;

	//===========================================//
	// SrvManager
	//===========================================//

	SrvManager* srvManager_ = nullptr;

	//===========================================//
	// Input
	//===========================================//

	Input* input_ = nullptr;

	//===========================================//
	// AudioSystem
	//===========================================//

	AudioSystem* audioSystem_ = nullptr;

	//===========================================//
	// ShaderCompiler
	//===========================================//

	ShaderCompiler* shaderCompiler_ = nullptr;

	//===========================================//
	// Renderer
	//===========================================//

	Object3dPipeline* object3dPipeline_ = nullptr;

	//===========================================//
	// SpriteCommon
	//===========================================//

	SpriteCommon* spriteCommon_ = nullptr;

	ParticleRenderer* particleRenderer_ = nullptr;

};
