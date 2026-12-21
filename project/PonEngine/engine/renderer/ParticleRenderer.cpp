#include "ParticleRenderer.h"

void ParticleRenderer::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler) {
	dxCommon_ = dxCommon;
	srvManager_ = srvManager;
	pipeline_.Initialize(dxCommon, shaderCompiler);

	// CPU版とGPU版の両方で同じ板ポリゴンを使う。
	mesh_ = std::make_unique<Mesh>();
	mesh_->Initialize(dxCommon_, MeshType::kPlane);
}

void ParticleRenderer::Finalize() {
	mesh_.reset();
}

void ParticleRenderer::PreDraw(BlendMode blendMode) {
	pipeline_.Bind(blendMode);
}

void ParticleRenderer::PrepareGPU() {
	pipeline_.PrepareGPU();
}

void ParticleRenderer::BeginGPUCompute(Pass pass) {
	pipeline_.BindCompute(pass);
}

void ParticleRenderer::PreDrawGPU() {
	pipeline_.BindGPU();
}

void ParticleRenderer::Draw(uint32_t instanceCount) {
	mesh_->Draw(instanceCount);
}
