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
	// SpritePipeline初期化
	//===========================================//

	spritePipeline_ = std::make_unique<SpritePipeline>();

	spritePipeline_->Initialize(dxCommon_.get(), srvManager_.get(), shaderCompiler_.get());

	//===========================================//
	// シーン画像とポストエフェクトの初期化
	//===========================================//

	sceneTexture_.Initialize(dxCommon_.get(), srvManager_.get(), WinApp::kClientWidth, WinApp::kClientHeight);
	const char* masks[] = { "resources/noise0.png", "resources/noise1.png" };
	for (size_t i = 0; i < std::size(masks); ++i) {
		TextureManager::GetInstance()->Load(masks[i]);
		postEffectSettings_.maskSrv[i] = TextureManager::GetInstance()->GetSrvHandleGPU(masks[i]);
	}
	postEffectPipeline_.Initialize(dxCommon_->GetDevice(), shaderCompiler_.get());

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
	sceneTexture_.PreDraw();

}

//=================================================================================================//
// 描画後処理

void Engine::CopySceneToBackBuffer() {
	// シーンの書き込みを終え、同じ画像を t0 から読み取る。
	sceneTexture_.PostDraw();
	auto commands = dxCommon_->GetCommandList();

	// 深度読み取りの切り替え
	const bool useDepth = postEffectSettings_.type == PostEffectType::DepthOutline;
	if (useDepth) {
		sceneTexture_.TransitionDepth(true);
	}

	// 全画面描画
	postEffectPipeline_.Bind(commands, sceneTexture_.GetGPUHandle(), sceneTexture_.GetDepthGPUHandle(), postEffectSettings_);
	commands->DrawInstanced(3, 1, 0, 0);
	if (useDepth) {
		// 次のフレームで深度をクリアして書き込める状態に戻す。
		sceneTexture_.TransitionDepth(false);
	}
}

void Engine::PostDraw() {

	//===========================================//
	// 描画後処理
	//===========================================//

	dxCommon_->PostDraw();
}

//=================================================================================================//
// 終了処理

void Engine::Finalize() {
	sceneTexture_.Finalize();
	postEffectPipeline_ = {};

	//===========================================//
	// SpritePipeline解放
	//===========================================//

	spritePipeline_->Finalize();
	spritePipeline_.reset();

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

SceneContext Engine::GetSceneContext() {
	SceneContext context{};
	context.projectionInverse = &postEffectSettings_.projectionInverse;
	context.object3dPipeline = object3dPipeline_.get();
	context.spritePipeline = spritePipeline_.get();
	context.particleRenderer = particleRenderer_.get();
	return context;
}
