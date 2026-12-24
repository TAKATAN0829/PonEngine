#include "GameScene.h"
#include "Animator.h"
#include "TimeManager.h"
#include "MeshRenderer.h"
#include "WinApp.h"
#include "ModelManager.h"

#ifdef USE_IMGUI
#include "PlayerModelInspector.h"

#endif

//=================================================================================================//
// 初期化処理

void GameScene::Initialize(const SceneContext& context) {

	//===========================================//
	// ModelCollection初期化
	//===========================================//

	timeManager_ = context.timeManager;
	projectionInverse_ = context.projectionInverse;
	modelCollection_.Initialize(context.object3dPipeline);

	//===========================================//
	// Camera初期化
	//===========================================//

	camera_ = std::make_unique<Camera>();
	camera_->Initialize(WinApp::kClientWidth, WinApp::kClientHeight);
	cameraTransform_ = camera_->GetTransform();
	cameraTransform_.translate = { 0.f,0.f,-30.f };

	//===========================================//
	// Object3dPipeline取得
	//===========================================//

	object3dPipeline_ = context.object3dPipeline;

	//===========================================//
	// モデル初期化
	//===========================================//

	//==================//
	// メインモデル

	// 生成
	GameObject* player = gameObjectManager_.Create("Player");
	auto* mesh = player->AddComponent<MeshRenderer>(modelCollection_, "human/walk.gltf");

	// 設定
	playerId_ = mesh->GetModelId();
#ifdef USE_IMGUI
	player->AddComponent<PlayerModelInspector>(modelCollection_);
#endif

	// 人物モデルに収録された歩行を繰り返す。
	auto* animator = player->AddComponent<Animator>();
	animator->Play(LoadAnimationFile("resources/human", "walk.gltf"));
	player->GetTransform().SetScale({ 5.0f, 5.0f, 5.0f });

	//==================//
	// サブモデル

	// 生成
	GameObject* axis = gameObjectManager_.Create("Axis");
	axis->AddComponent<MeshRenderer>(modelCollection_, "axis.obj");

	// 設定
	axis->GetTransform().SetTranslate({ 3.0f, 0.0f, 0.0f });

	//===========================================//
	// Particle初期化
	//===========================================//

	// 生成
	particle_ = std::make_unique<Particle>();
	particle_->Initialize(context.particleRenderer);
	particle_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	particle_->SetBlendMode(kBlendModeAdd);
	gpuParticle_ = std::make_unique<GPUParticle>(context.particleRenderer, "resources/circle.png");
	particle_->SetTexture("resources/circle.png");

	//===========================================//
	// Sprite初期化
	//===========================================//

	// 描画機能の取得
	spritePipeline_ = context.spritePipeline;

	// 生成
	sprite_ = std::make_unique<Sprite>();
	sprite_->Initialize(spritePipeline_, "resources/uvChecker.png");
	sprite_->SetPosition({ 100.f, 100.f });
	sprite_->SetSize({ 256.f, 256.f });

	//===========================================//
	// 平行光源初期化
	//===========================================//

	directionalLight_.color = { 1.0f,1.0f,1.0f,1.0f };
	directionalLight_.direction = { 0.0f,-1.0f,0.0f };
	directionalLight_.intensity = 1.0f;

	//===========================================//
	// 点光源初期化
	//===========================================//

	pointLight_ = {
		{ 1.0f,1.0f,1.0f,1.0f },
		{ 0.0f,2.0f,0.0f },
		1.0f,
		10.0f,
		1.0f
	};

	//===========================================//
	// スポットライト初期化
	//===========================================//

	spotLight_ = {
		{ 1.0f,1.0f,1.0f,1.0f },
		{ 2.0f,1.25f,0.0f },
		4.0f,
		{ -1.0f,-1.0f,0.0f },
		7.0f,
		2.0f,
		0.5f,
		1.0f
	};
}

//=================================================================================================//
// 更新処理

void GameScene::Update(Input* input, bool isPlaying, const Matrix4x4* viewProjectionMatrix, const Matrix4x4* cameraMatrix) {

	//===========================================//
	// ゲーム用カメラ更新
	//===========================================//

	if (isPlaying) {
		UpdateCamera();
	}

	//===========================================//
	// 再生中だけ時間を進める
	//===========================================//

	float deltaTime = 0.0f;
	if (isPlaying) {
		deltaTime = timeManager_->GetDeltaTime();
	}
	// 各インスタンスが自分の設定を編集し、このフレームの更新に反映する。
	gameObjectManager_.DrawImGui();
	
	timeManager_->DrawImGui();
	gpuParticle_->DrawImGui();
	particle_->DrawImGui();
	directionalLight_.DrawImGui();
	pointLight_.DrawImGui();
	spotLight_.DrawImGui();
	sprite_->DrawImGui();
	
	//===========================================//
	// オブジェクトとパーティクルの更新
	//===========================================//

	gameObjectManager_.Update(deltaTime);

	if (isPlaying) {
		particle_->Simulate(deltaTime);
		if (gpuParticle_->IsEnabled()) { gpuParticle_->Simulate(deltaTime); }
	}

	//===========================================//
	// 描画に使用するカメラの選択
	//===========================================//

	if (!isPlaying && viewProjectionMatrix != nullptr && cameraMatrix != nullptr) {
		UpdateObject(*viewProjectionMatrix, *cameraMatrix);
	} else {
		const Matrix4x4 gameCameraMatrix = MathUtility::Inverse(camera_->GetViewMatrix());

		UpdateObject(camera_->GetViewProjectionMatrix(), gameCameraMatrix);
	}
}

//=================================================================================================//
// 描画処理

void GameScene::Draw() {

	//===========================================//
	// モデル描画
	//===========================================//

	// 共通の3D描画設定と一覧単独のモデル描画を先に行う。
	modelCollection_.Draw();
	gameObjectManager_.Draw();

	//===========================================//
	// Particle描画
	//===========================================//

	particle_->Draw();
	if (gpuParticle_->IsEnabled()) { gpuParticle_->Draw(particleViewProjection_, particleCamera_); }

	//===========================================//
	// Sprite描画
	//===========================================//

	spritePipeline_->DrawSettingCommon();
	sprite_->Draw();
}

//=================================================================================================//
// 終了処理

void GameScene::Finalize() {

	//===========================================//
	// モデル一覧と描画用Object3dの解放
	//===========================================//

	gameObjectManager_.Finalize();
	modelCollection_.Finalize();

	//===========================================//
	// Particle解放
	//===========================================//

	particle_->Finalize();
	particle_.reset();
	gpuParticle_.reset();

	//===========================================//
	// Sprite解放
	//===========================================//

	sprite_->Finalize();
	sprite_.reset();
	spritePipeline_ = nullptr;

	//===========================================//
	// Camera解放
	//===========================================//

	camera_.reset();
}

//=================================================================================================//
// Camera更新

void GameScene::UpdateCamera() {

	//===========================================//
	// Camera更新
	//===========================================//

	camera_->SetTransform(cameraTransform_);
	camera_->Update();
}

//=================================================================================================//
// Object更新

void GameScene::UpdateObject(const Matrix4x4& viewProjectionMatrix, const Matrix4x4& cameraMatrix) {

	//===========================================//
	// カメラ位置をObject3dPipelineへ送る
	//===========================================//

	// カメラのワールド行列 × ビュー射影行列で、この描画の射影行列を取り出す。
	if (projectionInverse_) {
		*projectionInverse_ = MathUtility::Inverse(MathUtility::Multiply(cameraMatrix, viewProjectionMatrix));
	}
	object3dPipeline_->SetCameraPosition({ cameraMatrix.m[3][0],cameraMatrix.m[3][1],cameraMatrix.m[3][2] });

	//===========================================//
	// モデル更新
	//===========================================//

	// 各モデルが描画用Object3dを所有する。

	// ライト設定
	ModelInstance* player = modelCollection_.FindModel(playerId_);
	Object3d* playerObject = nullptr;
	if (player != nullptr) {
		playerObject = player->object.get();
	}

	if (playerObject != nullptr) {
		playerObject->SetDirectionalLight(directionalLight_.color, directionalLight_.direction, directionalLight_.intensity);
		playerObject->SetPointLight(pointLight_);
		spotLight_.direction = MathUtility::Normalize(spotLight_.direction);
		playerObject->SetSpotLight(spotLight_);
	}

	//===========================================//
	// Particle更新
	//===========================================//

	particle_->Update(viewProjectionMatrix, cameraMatrix);
	particleViewProjection_ = viewProjectionMatrix;
	particleCamera_ = cameraMatrix;

	//===========================================//
	// Sprite更新
	//===========================================//

	sprite_->Update();

	// 全モデルのデータ反映と行列更新。UIで変更した設定も反映する。
	modelCollection_.Update(viewProjectionMatrix);
}
