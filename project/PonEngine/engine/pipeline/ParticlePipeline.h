#pragma once

// DirectX
#include <d3d12.h>
#include <wrl.h>

// 自作
#include "BlendMode.h"

using Microsoft::WRL::ComPtr;

class DirectXCommon;
class ShaderCompiler;

class ParticlePipeline {
public:
	enum class Pass { Initialize, Emit, Update };

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(DirectXCommon* dxCommon, ShaderCompiler* shaderCompiler);

	//===========================================//
	// CPUパーティクルの描画設定
	//===========================================//

	void Bind(BlendMode blendMode);

	//===========================================//
	// GPUパーティクルの準備・描画設定
	//===========================================//

	void PrepareGPU();
	void BindCompute(Pass pass);
	void BindGPU();

private:
	//===========================================//
	// 共通機能の参照
	//===========================================//

	DirectXCommon* dxCommon_;
	ShaderCompiler* compiler_;

	//===========================================//
	// CPUパーティクルのパイプライン
	//===========================================//

	ComPtr<ID3D12RootSignature> rootSignature_;
	ComPtr<ID3D12PipelineState> pipelineStates_[kCountOfBlendMode];

	//===========================================//
	// GPUパーティクルのパイプライン
	//===========================================//

	ComPtr<ID3D12RootSignature> computeRoot_;
	ComPtr<ID3D12PipelineState> initialize_;
	ComPtr<ID3D12PipelineState> emit_;
	ComPtr<ID3D12PipelineState> update_;
	ComPtr<ID3D12PipelineState> gpuDraw_;
};
