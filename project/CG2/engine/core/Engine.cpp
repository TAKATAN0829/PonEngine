#include "Engine.h"

// 自作
#include "TextureManager.h"
#include "ModelManager.h"
#include "LogSystem.h"
#include <cassert>

//=================================================================================================//
// 初期化処理

void Engine::Initialize() {

	//===========================================//
	// COM初期化
	//===========================================//

	HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	assert(SUCCEEDED(result));

	//===========================================//
	// LogSystem初期化
	//===========================================//

	LogSystem::Initialize();

	// 終了要求を初期化
	endRequest_ = false;

	//===========================================//
	// Window初期化
	//===========================================//

	winApp_ = new WinApp();

	winApp_->Initialize();

	//===========================================//
	// DirectXCommon初期化
	//===========================================//

	dxCommon_ = new DirectXCommon();

	dxCommon_->Initialize(winApp_);

	//===========================================//
	// SrvManager初期化
	//===========================================//

	srvManager_ = new SrvManager();

	srvManager_->Initialize(dxCommon_);

	//===========================================//
	// Input初期化
	//===========================================//

	input_ = new Input();

	input_->Initialize(winApp_);

	//===========================================//
	// AudioSystem初期化
	//===========================================//

	audioSystem_ = new AudioSystem();

	audioSystem_->Initialize();

	//===========================================//
	// TextureManager初期化
	//===========================================//

	TextureManager::GetInstance()->Initialize(dxCommon_, srvManager_);

	TextureManager::GetInstance()->Load("resources/white1x1.png");

	//===========================================//
	// ModelManager初期化
	//===========================================//

	ModelManager::GetInstance()->Initialize(dxCommon_, srvManager_);

	//===========================================//
	// ShaderCompiler初期化
	//===========================================//

	shaderCompiler_ = new ShaderCompiler();

	shaderCompiler_->Initialize();

	//===========================================//
	// Renderer初期化
	//===========================================//

	object3dPipeline_ = new Object3dPipeline();

	object3dPipeline_->Initialize(dxCommon_, srvManager_, shaderCompiler_);

	particleRenderer_ = new ParticleRenderer();

	particleRenderer_->Initialize(dxCommon_, srvManager_, shaderCompiler_);

	//===========================================//
	// SpriteCommon初期化
	//===========================================//

	spriteCommon_ = new SpriteCommon();

	spriteCommon_->Initialize(dxCommon_, srvManager_, shaderCompiler_);

}

//=================================================================================================//
// 更新処理

void Engine::Update() {

	//===========================================//
	// Windowsのメッセージ処理
	//===========================================//

	if (winApp_->ProcessMessage()) {
		endRequest_ = true;
	}

	if (IsEndRequest()) {
		return;
	}

	//===========================================//
	// Window更新
	//===========================================//

	winApp_->Update();

	//===========================================//
	// Input更新
	//===========================================//

	input_->Update();

}

//=================================================================================================//
// 描画処理

void Engine::PreDraw() {

	//===========================================//
	// 描画前処理
	//===========================================//

	dxCommon_->PreDraw();

	//===========================================//
	// SRVのDescriptorHeapを設定
	//===========================================//

	srvManager_->SetDescriptorHeap();

}

//=================================================================================================//
// 描画後処理

void Engine::PostDraw() {

	//===========================================//
	// 描画後処理
	//===========================================//

	dxCommon_->PostDraw();
}

//=================================================================================================//
// 終了処理

void Engine::Finalize() {

	//===========================================//
	// SpriteCommon解放
	//===========================================//

	spriteCommon_->Finalize();

	delete spriteCommon_;

	//===========================================//
	// Renderer解放
	//===========================================//

	particleRenderer_->Finalize();

	delete particleRenderer_;

	delete object3dPipeline_;

	//===========================================//
	// ShaderCompiler終了
	//===========================================//

	shaderCompiler_->Finalize();

	delete shaderCompiler_;

	//===========================================//
	// ModelManager終了
	//===========================================//

	ModelManager::GetInstance()->Finalize();

	//===========================================//
	// TextureManager終了
	//===========================================//

	TextureManager::GetInstance()->Finalize();

	//===========================================//
	// AudioSystem終了
	//===========================================//

	audioSystem_->Finalize();

	delete audioSystem_;

	//===========================================//
	// Input終了
	//===========================================//

	input_->Finalize();

	delete input_;

	//===========================================//
	// SrvManager解放
	//===========================================//

	delete srvManager_;

	//===========================================//
	// DirectXCommon終了
	//===========================================//

	dxCommon_->Finalize();

	delete dxCommon_;

	//===========================================//
	// Window終了
	//===========================================//

	winApp_->Finalize();

	delete winApp_;

	// LogSystem終了
	LogSystem::Finalize();

	// COM終了
	CoUninitialize();
}

//=================================================================================================//
// シーンに渡す描画機能

SceneContext Engine::GetSceneContext() const {
	SceneContext context{};
	context.object3dPipeline = object3dPipeline_;
	context.spriteCommon = spriteCommon_;
	context.particleRenderer = particleRenderer_;
	return context;
}
