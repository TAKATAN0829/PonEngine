#pragma once

#include <memory>

// DirectX
#include <d3d12.h>

// WRL
#include <wrl.h>

using Microsoft::WRL::ComPtr;

// 自作
#include "BlendMode.h"

class DirectXCommon;
class ShaderCompiler;
class SrvManager;
#include "Mesh.h"

class ParticleRenderer {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler);

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize();

	//===========================================//
	// 描画前設定
	//===========================================//

	void PreDraw(BlendMode blendMode);

	//===========================================//
	// Getter
	//===========================================//

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

	SrvManager* GetSrvManager() const { return srvManager_; }

	Mesh* GetMesh() const { return mesh_.get(); }

	void PrepareGPU();
	void PreDrawGPU();
	enum class Pass { Initialize, Emit, Update };
	void BeginGPUCompute(Pass pass);

private:
	ShaderCompiler* compiler_ = nullptr;
	ComPtr<ID3D12RootSignature> computeRoot_;
	ComPtr<ID3D12PipelineState> initialize_, emit_, update_, gpuDraw_;

	//===========================================//
	// DirectXCommon
	//===========================================//

	DirectXCommon* dxCommon_ = nullptr;

	//===========================================//
	// SrvManager
	//===========================================//

	SrvManager* srvManager_ = nullptr;

	//===========================================//
	// RootSignature
	//===========================================//

	ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;

	//===========================================//
	// PipelineState
	//===========================================//

	ComPtr<ID3D12PipelineState> pipelineStates_[kCountOfBlendMode];

	//===========================================//
	// 全Particle共通の板ポリMesh
	//===========================================//

	std::unique_ptr<Mesh> mesh_;
};
