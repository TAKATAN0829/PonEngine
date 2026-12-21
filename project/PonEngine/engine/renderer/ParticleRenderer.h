#pragma once
#include <memory>
#include "Mesh.h"
#include "ParticlePipeline.h"

class SrvManager;

class ParticleRenderer {
public:
	using Pass = ParticlePipeline::Pass;

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler);
	void Finalize();
	void PreDraw(BlendMode blendMode);
	void PrepareGPU();
	void BeginGPUCompute(Pass pass);
	void PreDrawGPU();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }
	SrvManager* GetSrvManager() const { return srvManager_; }
	void Draw(uint32_t instanceCount);

private:
	DirectXCommon* dxCommon_ = nullptr;
	SrvManager* srvManager_ = nullptr;
	ParticlePipeline pipeline_;
	std::unique_ptr<Mesh> mesh_;
};
