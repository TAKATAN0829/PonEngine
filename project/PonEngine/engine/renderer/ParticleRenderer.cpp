#include "ParticleRenderer.h"

//=================================================================================================//
// 初期化処理

void ParticleRenderer::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler) {
	dxCommon_ = dxCommon;
	srvManager_ = srvManager;
	pipeline_.Initialize(dxCommon, shaderCompiler);

	// CPU版とGPU版の両方で同じ板ポリゴンを使う。
	mesh_ = std::make_unique<Mesh>();
	mesh_->Initialize(dxCommon_, MeshType::kPlane);
}

//=================================================================================================//
// 終了処理

void ParticleRenderer::Finalize() {
	mesh_.reset();
}

//=================================================================================================//
// CPUパーティクルの描画設定

void ParticleRenderer::PreDraw(BlendMode blendMode) {
	pipeline_.Bind(blendMode);
}

//=================================================================================================//
// GPUパイプラインの準備

void ParticleRenderer::PrepareGPU() {
	pipeline_.PrepareGPU();
}

//=================================================================================================//
// GPU計算の設定

void ParticleRenderer::BeginGPUCompute(Pass pass) {
	pipeline_.BindCompute(pass);
}

//=================================================================================================//
// GPUパーティクルの描画設定

void ParticleRenderer::PreDrawGPU() {
	pipeline_.BindGPU();
}

//=================================================================================================//
// 描画処理

void ParticleRenderer::Draw(uint32_t instanceCount) {
	mesh_->Draw(instanceCount);
}
