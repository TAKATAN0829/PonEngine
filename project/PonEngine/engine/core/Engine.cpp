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

	winApp_ = std::make_unique<WinApp>();

	winApp_->Initialize();

	//===========================================//
	// DirectXCommon初期化
	//===========================================//

	dxCommon_ = std::make_unique<DirectXCommon>();

	dxCommon_->Initialize(winApp_.get());

	//===========================================//
	// SrvManager初期化
	//===========================================//

	srvManager_ = std::make_unique<SrvManager>();

	srvManager_->Initialize(dxCommon_.get());

	//===========================================//
	// Input初期化
	//===========================================//

	input_ = std::make_unique<Input>();

	input_->Initialize(winApp_.get());

	//===========================================//
	// AudioSystem初期化
	//===========================================//

	audioSystem_ = std::make_unique<AudioSystem>();

	audioSystem_->Initialize();

	//===========================================//
	// TextureManager初期化
	//===========================================//

	TextureManager::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());

	TextureManager::GetInstance()->Load("resources/white1x1.png");

	//===========================================//
	// ModelManager初期化
	//===========================================//

	ModelManager::GetInstance()->Initialize(dxCommon_.get(), srvManager_.get());

	//===========================================//
	// ShaderCompiler初期化
	//===========================================//

	shaderCompiler_ = std::make_unique<ShaderCompiler>();

	shaderCompiler_->Initialize();

	//===========================================//
	// Renderer初期化
	//===========================================//

	object3dPipeline_ = std::make_unique<Object3dPipeline>();

	object3dPipeline_->Initialize(dxCommon_.get(), srvManager_.get(), shaderCompiler_.get());

	particleRenderer_ = std::make_unique<ParticleRenderer>();

	particleRenderer_->Initialize(dxCommon_.get(), srvManager_.get(), shaderCompiler_.get());

	//===========================================//
	// SpriteCommon初期化
	//===========================================//

	spriteCommon_ = std::make_unique<SpriteCommon>();

	spriteCommon_->Initialize(dxCommon_.get(), srvManager_.get(), shaderCompiler_.get());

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
	spriteCommon_.reset();

	//===========================================//
	// Renderer解放
	//===========================================//

	particleRenderer_->Finalize();
	particleRenderer_.reset();
	object3dPipeline_.reset();

	//===========================================//
	// ShaderCompiler終了
	//===========================================//

	shaderCompiler_->Finalize();
	shaderCompiler_.reset();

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
	audioSystem_.reset();

	//===========================================//
	// Input終了
	//===========================================//

	input_->Finalize();
	input_.reset();

	//===========================================//
	// SrvManager解放
	//===========================================//

	srvManager_.reset();

	//===========================================//
	// DirectXCommon終了
	//===========================================//

	dxCommon_->Finalize();
	dxCommon_.reset();

	//===========================================//
	// Window終了
	//===========================================//

	winApp_->Finalize();
	winApp_.reset();

	// LogSystem終了
	LogSystem::Finalize();

	// COM終了
	CoUninitialize();
}

//=================================================================================================//
// シーンに渡す描画機能

SceneContext Engine::GetSceneContext() const {
	SceneContext context{};
	context.object3dPipeline = object3dPipeline_.get();
	context.spriteCommon = spriteCommon_.get();
	context.particleRenderer = particleRenderer_.get();
	return context;
}
