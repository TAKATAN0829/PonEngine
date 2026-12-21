#pragma once

#include <memory>

// 自作
#include "WinApp.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "Input.h"
#include "AudioSystem.h"
#include "ShaderCompiler.h"
#include "Object3dPipeline.h"
#include "SpritePipeline.h"
#include "ParticleRenderer.h"
#include "RenderTexture.h"
#include "PostEffectPipeline.h"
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
	void CopySceneToBackBuffer();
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
	WinApp* GetWindow() const { return winApp_.get(); }
	DirectXCommon* GetDirectXCommon() const { return dxCommon_.get(); }
	SrvManager* GetSrvManager() const { return srvManager_.get(); }
	Input* GetInput() const { return input_.get(); }
	PostEffectSettings& GetPostEffectSettings() { return postEffectSettings_; }
	SceneContext GetSceneContext();

private:
	RenderTexture sceneTexture_;
	PostEffectPipeline postEffectPipeline_;
	PostEffectSettings postEffectSettings_;

	//===========================================//
	// ゲーム終了フラグ
	//===========================================//

	bool endRequest_;

	//===========================================//
	// Window
	//===========================================//

	std::unique_ptr<WinApp> winApp_;

	//===========================================//
	// DirectXCommon
	//===========================================//

	std::unique_ptr<DirectXCommon> dxCommon_;

	//===========================================//
	// SrvManager
	//===========================================//

	std::unique_ptr<SrvManager> srvManager_;

	//===========================================//
	// Input
	//===========================================//

	std::unique_ptr<Input> input_;

	//===========================================//
	// AudioSystem
	//===========================================//

	std::unique_ptr<AudioSystem> audioSystem_;

	//===========================================//
	// ShaderCompiler
	//===========================================//

	std::unique_ptr<ShaderCompiler> shaderCompiler_;

	//===========================================//
	// Renderer
	//===========================================//

	std::unique_ptr<Object3dPipeline> object3dPipeline_;

	//===========================================//
	// SpritePipeline
	//===========================================//

	std::unique_ptr<SpritePipeline> spritePipeline_;

	std::unique_ptr<ParticleRenderer> particleRenderer_;

};
