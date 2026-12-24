#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif
#include "Particle.h"

// C++
#include <cassert>

// 自作
#include "ParticleRenderer.h"
#include "Mesh.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "ResourceManager.h"
#include "TextureManager.h"
#include "MathUtility.h"
#include "Random.h"

//=================================================================================================//
// 初期化処理

void Particle::Initialize(ParticleRenderer* renderer) {

	assert(renderer);

	renderer_ = renderer;

	DirectXCommon* dxCommon = renderer_->GetDxCommon();

	ID3D12Device* device = dxCommon->GetDevice();

	SrvManager* srvManager = renderer_->GetSrvManager();

	//===========================================//
	// Material生成
	//===========================================//

	material_ = std::make_unique<Material>();

	material_->Initialize(dxCommon, srvManager);

	//===========================================//
	// Instancing用のTransformationMatrixリソースを作る
	//===========================================//

	instancingResource_ = ResourceManager::CreateBufferResource(device, sizeof(ParticleForGPU) * kNumMaxInstance, "instancingResource");

	//===========================================//
	// 書き込むためのアドレスを取得
	//===========================================//

	instancingResource_->Map(0, nullptr, reinterpret_cast<void**>(&instancingData_));

	// 単位行列を書き込んでおく
	for (uint32_t index = 0; index < kNumMaxInstance; ++index) {

		instancingData_[index].WVP = MathUtility::MakeIdentity4x4();

		instancingData_[index].World = MathUtility::MakeIdentity4x4();
	}

	//===========================================//
	// SRV生成
	//===========================================//

	instancingSrvIndex_ = srvManager->Allocate();

	srvManager->CreateSRVforStructuredBuffer(
		instancingSrvIndex_,
		instancingResource_.Get(),
		kNumMaxInstance,
		sizeof(ParticleForGPU));
}

//=================================================================================================//
// 時間経過による更新

void Particle::Simulate(float deltaTime) {
	if (deltaTime <= 0.0f) {
		return;
	}

	//===========================================//
	// 粒の発生
	//===========================================//

	// 頻度による発生
	emitter_.frequencyTime += deltaTime;

	if (emitter_.frequency <= emitter_.frequencyTime) {
		particles_.splice(particles_.end(), Emit());
		emitter_.frequencyTime -= emitter_.frequency;
	}

	//===========================================//
	// 移動と寿命の更新
	//===========================================//

	for (auto particleIterator = particles_.begin(); particleIterator != particles_.end();) {

		if (particleIterator->lifeTime <= particleIterator->currentTime) {

			particleIterator = particles_.erase(particleIterator);

			continue;
		}

		if (useAccelerationField_ && MathUtility::IsCollision(accelerationField_.area, particleIterator->transform.translate)) {

			particleIterator->velocity = MathUtility::Add(particleIterator->velocity, MathUtility::Multiply(deltaTime, accelerationField_.acceleration));
		}

		particleIterator->transform.translate = MathUtility::Add(particleIterator->transform.translate, MathUtility::Multiply(deltaTime, particleIterator->velocity));

		particleIterator->currentTime += deltaTime;

		++particleIterator;
	}
}

//=================================================================================================//
// 更新処理

void Particle::Update(const Matrix4x4& viewProjectionMatrix, const Matrix4x4& cameraMatrix) {

	// ビルボード行列
	Matrix4x4 billboardMatrix = MathUtility::MakeIdentity4x4();

	if (useBillboard_) {
		billboardMatrix = cameraMatrix;
		billboardMatrix.m[3][0] = 0.f;
		billboardMatrix.m[3][1] = 0.f;
		billboardMatrix.m[3][2] = 0.f;
	}

	// 描画対象の集計
	numInstance_ = 0;

	for (std::list<ParticleData>::iterator particleIterator = particles_.begin(); particleIterator != particles_.end();) {

		if (numInstance_ < kNumMaxInstance) {

			Matrix4x4 scaleMatrix = MathUtility::MakeScaleMatrix(particleIterator->transform.scale);

			Matrix4x4 translateMatrix = MathUtility::MakeTranslateMatrix(particleIterator->transform.translate);

			Matrix4x4 worldMatrix = MathUtility::Multiply(MathUtility::Multiply(scaleMatrix, billboardMatrix), translateMatrix);

			// 行列と色の書き込み
			instancingData_[numInstance_].WVP = MathUtility::Multiply(worldMatrix, viewProjectionMatrix);

			instancingData_[numInstance_].World = worldMatrix;

			instancingData_[numInstance_].color = particleIterator->color;

			instancingData_[numInstance_].color.w = 1.0f - (particleIterator->currentTime / particleIterator->lifeTime);

			++numInstance_;
		}

		++particleIterator;
	}
}

//=================================================================================================//
// 描画処理

void Particle::Draw() {
	if (numInstance_ == 0) { return; }

	// 確保したResourceの数を超えて描画しない
	assert(numInstance_ <= kNumMaxInstance);

	//===========================================//
	// 描画前設定
	//===========================================//

	renderer_->PreDraw(blendMode_);

	//===========================================//
	// Material・Texture設定
	//===========================================//

	material_->Bind();

	//===========================================//
	// Instancing用のStructuredBufferのSRVを設定
	//===========================================//

	renderer_->GetSrvManager()->SetGraphicsRootDescriptorTable(1, instancingSrvIndex_);

	//===========================================//
	// インスタンス数だけ描画
	//===========================================//

	renderer_->Draw(numInstance_);
}

//=================================================================================================//
// 終了処理

void Particle::Finalize() {

	material_.reset();
}

//=================================================================================================//
// 色設定

void Particle::SetColor(const Vector4& color) {

	material_->SetColor(color);
}

//=================================================================================================//
// Texture設定

void Particle::SetTexture(const std::string& filePath) {

	uint32_t textureIndex = TextureManager::GetInstance()->Load(filePath);

	material_->SetTextureIndex(textureIndex);
}

//=================================================================================================//
// BlendMode設定

void Particle::SetBlendMode(BlendMode blendMode) {

	blendMode_ = blendMode;
}

//=================================================================================================//
// 新しいParticle生成

Particle::ParticleData Particle::MakeNewParticle(const Vector3& translate) {

	ParticleData particle{};

	particle.transform.scale = { 1.0f,1.0f,1.0f };
	particle.transform.rotate = { 0.0f,0.0f,0.0f };

	Vector3 randomTranslate = { Random::Range(-1.0f,1.0f),Random::Range(-1.0f,1.0f),Random::Range(-1.0f,1.0f) };

	particle.transform.translate = MathUtility::Add(translate, randomTranslate);

	particle.velocity = { Random::Range(-1.0f,1.0f),Random::Range(-1.0f,1.0f),Random::Range(-1.0f,1.0f) };

	particle.color = { Random::Range(0.0f,1.0f),Random::Range(0.0f,1.0f),Random::Range(0.0f,1.0f),1.0f };

	particle.lifeTime = Random::Range(1.0f, 3.0f);

	particle.currentTime = 0.0f;

	return particle;
}

//=================================================================================================//
// Emitterから指定個数のParticleを作る

std::list<Particle::ParticleData> Particle::Emit() {

	std::list<ParticleData> particles;

	for (uint32_t count = 0; count < emitter_.count; ++count) {

		particles.push_back(MakeNewParticle(emitter_.transform.translate));
	}

	return particles;
}

//=================================================================================================//
// CPUパーティクルの設定

void Particle::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("Settings")) {
		ImGui::PushID(this);
		ImGui::Separator();
		ImGui::TextUnformatted("CPU Particles");
		Vector4 color = material_->GetColor();
		if (ImGui::ColorEdit4("color", &color.x)) {
			SetColor(color);
		}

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
		int blendMode = static_cast<int>(blendMode_);
		if (ImGui::Combo("Blend", &blendMode, kBlendModeNames, kCountOfBlendMode)) {
			blendMode_ = static_cast<BlendMode>(blendMode);
		}

		// 発生設定
		ImGui::Checkbox("useBillboard", &useBillboard_);
		ImGui::Checkbox("useAccelerationField", &useAccelerationField_);
		ImGui::DragFloat3("EmitterTranslate", &GetEmitterTransform().translate.x, 0.01f, -100.0f, 100.0f);

		// パーティクル追加
		if (ImGui::Button("Add Particle")) {
			AddParticles();
		}
		ImGui::PopID();
	}
	ImGui::End();
#endif
}
