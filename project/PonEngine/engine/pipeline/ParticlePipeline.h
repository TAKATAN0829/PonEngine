#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "BlendMode.h"

class DirectXCommon;
class ShaderCompiler;

class ParticlePipeline {
public:
	enum class Pass { Initialize, Emit, Update };

	void Initialize(DirectXCommon* dxCommon, ShaderCompiler* shaderCompiler);
	void Bind(BlendMode blendMode);
	void PrepareGPU();
	void BindCompute(Pass pass);
	void BindGPU();

private:
	DirectXCommon* dxCommon_ = nullptr;
	ShaderCompiler* compiler_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_, computeRoot_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStates_[kCountOfBlendMode];
	Microsoft::WRL::ComPtr<ID3D12PipelineState> initialize_, emit_, update_, gpuDraw_;
};
