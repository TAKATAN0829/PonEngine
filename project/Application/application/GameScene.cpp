#include "GameScene.h"
#include "Animator.h"
#include "TimeManager.h"
#include "MeshRenderer.h"
#include "WinApp.h"
#include "ModelManager.h"

#ifdef USE_IMGUI
#include "imgui/imgui.h"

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

	// 設定
	modelIndex_ = 0;

	// 生成
	GameObject* player = gameObjectManager_.Create("Player");
	auto* mesh = player->AddComponent<MeshRenderer>(modelCollection_, "human/walk.gltf");

	// 設定
	playerId_ = mesh->GetModelId();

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

	// 設定
	color_ = { 1.0f,1.0f,1.0f,1.0f };
	particleBlendMode_ = kBlendModeAdd;
	useBillboard_ = true;
	useAccelerationField_ = false;

	// 生成
	particle_ = std::make_unique<Particle>();
	particle_->Initialize(context.particleRenderer);
	gpuParticle_ = std::make_unique<GPUParticle>(context.particleRenderer, "resources/circle.png");
	particle_->SetTexture("resources/circle.png");

	//===========================================//
	// Sprite初期化
	//===========================================//

	// 設定
	spritePosition_ = { 100.f,100.f };
	spriteRotation_ = 0.f;
	spriteSize_ = { 256.f,256.f };

	// 描画機能の取得
	spritePipeline_ = context.spritePipeline;

	// 生成
	sprite_ = std::make_unique<Sprite>();
	sprite_->Initialize(spritePipeline_, "resources/uvChecker.png");

	//===========================================//
	// 平行光源初期化
	//===========================================//

	lightColor_ = { 1.0f,1.0f,1.0f,1.0f };
	lightDirection_ = { 0.0f,-1.0f,0.0f };
	lightIntensity_ = 1.0f;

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

	gameObjectManager_.Update(isPlaying ? timeManager_->GetDeltaTime() : 0.0f);
	if (isPlaying) {
		// 加速度の設定を、このフレームのシミュレーションへ反映する。
		particle_->SetUseAccelerationField(useAccelerationField_);
		particle_->Simulate(timeManager_->GetDeltaTime());
		if (showGPU_) { gpuParticle_->Simulate(timeManager_->GetDeltaTime()); }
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
	if (showGPU_) { gpuParticle_->Draw(particleViewProjection_, particleCamera_); }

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
		playerObject->SetDirectionalLight(lightColor_, lightDirection_, lightIntensity_);
		playerObject->SetPointLight(pointLight_);
		spotLight_.direction = MathUtility::Normalize(spotLight_.direction);
		playerObject->SetSpotLight(spotLight_);
	}

	//===========================================//
	// Particle更新
	//===========================================//

	particle_->SetColor(color_);
	particle_->SetBlendMode(particleBlendMode_);
	particle_->SetUseBillboard(useBillboard_);
	particle_->SetUseAccelerationField(useAccelerationField_);
	particle_->Update(viewProjectionMatrix, cameraMatrix);
	particleViewProjection_ = viewProjectionMatrix;
	particleCamera_ = cameraMatrix;

	//===========================================//
	// Sprite更新
	//===========================================//

	sprite_->SetPosition(spritePosition_);
	sprite_->SetRotation(spriteRotation_);
	sprite_->SetSize(spriteSize_);
	sprite_->Update();

#ifdef USE_IMGUI

	//===========================================//
	// Particle設定UI
	//===========================================//

	ImGui::Begin("Settings");

	bool isPaused = timeManager_->IsPaused();
	if (ImGui::Checkbox("Pause", &isPaused)) {
		timeManager_->SetPaused(isPaused);
	}

	float timeScale = timeManager_->GetTimeScale();
	if (ImGui::SliderFloat("Time Scale", &timeScale, 0.0f, 2.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp)) {
		timeManager_->SetTimeScale(timeScale);
	}
	ImGui::Text("Game Time: %.2f s", timeManager_->GetTotalTime());
	ImGui::Separator();

	ImGui::Checkbox("GPU Particles", &showGPU_);
	auto& emitter = gpuParticle_->GetEmitter();
	ImGui::DragFloat3("GPU Position", &emitter.translate.x, 0.05f);
	ImGui::SliderFloat("GPU Radius", &emitter.radius, 0.f, 10.f);
	ImGui::SliderFloat("GPU Interval (s)", &emitter.frequency, 0.01f, 2.f);
	int count = static_cast<int>(emitter.count);
	if (ImGui::SliderInt("GPU Count", &count, 0, 1024, "%d", ImGuiSliderFlags_AlwaysClamp)) {
		emitter.count = static_cast<uint32_t>(count);
	}
	ImGui::Separator();
	ImGui::TextUnformatted("CPU Particles");
	ImGui::ColorEdit4("color", &color_.x);

	// ブレンド設定
	static const char* kBlendModeNames[kCountOfBlendMode] = {
		"kBlendModeNone",
		"kBlendModeNormal",
		"kBlendModeAdd",
		"kBlendModeSubtract",
		"kBlendModeMultiply",
		"kBlendModeScreen",
		"kBlendModeLighten",
		"kBlendModeDarken",
		"kBlendModeInvert",
	};
	int blendMode = static_cast<int>(particleBlendMode_);
	if (ImGui::Combo("Blend", &blendMode, kBlendModeNames, kCountOfBlendMode)) {
		particleBlendMode_ = static_cast<BlendMode>(blendMode);
	}

	// 発生設定
	ImGui::Checkbox("useBillboard", &useBillboard_);
	ImGui::Checkbox("useAccelerationField", &useAccelerationField_);
	ImGui::DragFloat3("EmitterTranslate", &particle_->GetEmitterTransform().translate.x, 0.01f, -100.0f, 100.0f);

	// パーティクル追加
	if (ImGui::Button("Add Particle")) {
		particle_->AddParticles();
	}
	ImGui::End();

	//===========================================//
	// メインモデル設定UI
	//===========================================//

	ImGui::Begin("Model Asset");
	static const char* kModelNames[] = { "human/walk.gltf", "human/sneakWalk.gltf", "plane.gltf", "axis.obj" };
	if (ImGui::Combo("ModelData", &modelIndex_, kModelNames, IM_ARRAYSIZE(kModelNames))) {
		if (player != nullptr && playerObject != nullptr) {
			const std::string file = kModelNames[modelIndex_];
			const bool isPlane = file == "plane.gltf";
			modelCollection_.SetModelFiles(playerId_, file, isPlane ? "resources/uvChecker.png" : "");
			if (auto* animator = player->owner ? player->owner->GetComponent<Animator>() : nullptr) {
				if (file == "axis.obj") {
					animator->Stop();
				} else {
					animator->Play(LoadAnimationFile("resources", isPlane ? "plane-motion.gltf" : file));
				}
			}
			playerObject = player->object.get();
		}
	}
	if (player != nullptr) {
		ImGui::Checkbox("UseRootNodeMatrix", &player->data.useRootNodeMatrix);
	}
	ImGui::End();

	//===========================================//
	// 平行光源設定UI
	//===========================================//

	ImGui::Begin("DirectionalLight");
	ImGui::ColorEdit4("Color", &lightColor_.x);
	ImGui::SliderFloat3("Direction", &lightDirection_.x, -1.0f, 1.0f);
	ImGui::DragFloat("Intensity", &lightIntensity_, 0.01f, 0.0f, 10.0f);
	ImGui::End();

	//===========================================//
	// 点光源設定UI
	//===========================================//

	ImGui::Begin("PointLight");
	ImGui::ColorEdit4("Color", &pointLight_.color.x);
	ImGui::DragFloat3("Position", &pointLight_.position.x, 0.1f);
	ImGui::DragFloat("Intensity", &pointLight_.intensity, 0.01f, 0.0f, 10.0f);
	ImGui::DragFloat("Radius", &pointLight_.radius, 0.1f, 0.01f, 100.0f);
	ImGui::DragFloat("Decay", &pointLight_.decay, 0.01f, 0.0f, 10.0f);
	ImGui::End();

	//===========================================//
	// スポットライト設定UI
	//===========================================//

	ImGui::Begin("SpotLight");
	ImGui::ColorEdit4("Color", &spotLight_.color.x);
	ImGui::DragFloat3("Position", &spotLight_.position.x, 0.1f);
	ImGui::DragFloat("Intensity", &spotLight_.intensity, 0.01f, 0.0f, 10.0f);
	ImGui::SliderFloat3("Direction", &spotLight_.direction.x, -1.0f, 1.0f);
	ImGui::DragFloat("Distance", &spotLight_.distance, 0.1f, 0.01f, 100.0f);
	ImGui::DragFloat("Decay", &spotLight_.decay, 0.01f, 0.0f, 10.0f);
	ImGui::SliderFloat("CosAngle", &spotLight_.cosAngle, 0.0f, 1.0f);
	ImGui::SliderFloat("CosFalloffStart", &spotLight_.cosFalloffStart, 0.0f, 1.0f);
	ImGui::End();

	//===========================================//
	// Sprite設定UI
	//===========================================//

	ImGui::Begin("Sprite");
	ImGui::SliderFloat2("Position", &spritePosition_.x, 0.f, static_cast<float>(WinApp::kClientWidth));
	ImGui::SliderAngle("Rotation", &spriteRotation_);
	ImGui::SliderFloat2("Size", &spriteSize_.x, 0.f, 512.f);
	ImGui::End();

#endif

	// 全モデルのデータ反映と行列更新。UIで変更した設定も反映する。
	modelCollection_.Update(viewProjectionMatrix);
}
