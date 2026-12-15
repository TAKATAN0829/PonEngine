#pragma once

// DirectX
#include <d3d12.h>

// WRL
#include <wrl.h>

using Microsoft::WRL::ComPtr;

// 自作
#include "BlendMode.h"
#include "EngineStructs.h"

class DirectXCommon;
class ShaderCompiler;
class SrvManager;

class Object3dPipeline {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler);

	//===========================================//
	// 共通描画設定
	//===========================================//

	void DrawSettingCommon();

	//===========================================//
	// BlendMode設定
	//===========================================//

	static constexpr UINT kPaletteSlot = 7;
	void SetBlendMode(BlendMode blendMode, bool skinned = false);

	//===========================================//
	// カメラ位置設定
	//===========================================//

	void SetCameraPosition(const Vector3& position) { cameraData_->worldPosition = position; }

	//===========================================//
	// Getter
	//===========================================//

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

	SrvManager* GetSrvManager() const { return srvManager_; }

private:

	//===========================================//
	// RootSignatureの作成
	//===========================================//

	void CreateRootSignature();

	//===========================================//
	// GraphicsPipelineの生成
	//===========================================//

	void CreateGraphicsPipeline();
	void CreateSkinningComputePipeline();

	//===========================================//
	// カメラ用リソース生成
	//===========================================//

	void CreateCameraResource();

private:

	//===========================================//
	// カメラ（GPU転送用）
	//===========================================//

	struct CameraForGPU {
		Vector3 worldPosition;
	};

	//===========================================//
	// DirectXCommon
	//===========================================//

	DirectXCommon* dxCommon_ = nullptr;

	//===========================================//
	// SrvManager
	//===========================================//

	SrvManager* srvManager_ = nullptr;

	//===========================================//
	// ShaderCompiler
	//===========================================//

	ShaderCompiler* shaderCompiler_ = nullptr;

	//===========================================//
	// RootSignature
	//===========================================//

	ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;

	//===========================================//
	// PipelineState
	//===========================================//

	ComPtr<ID3D12PipelineState> pipelineStates_[kCountOfBlendMode];
	ComPtr<ID3D12PipelineState> skinStates_[kCountOfBlendMode];
	ComPtr<ID3D12RootSignature> skinningComputeRootSignature_;
	ComPtr<ID3D12PipelineState> skinningComputeState_;

	//===========================================//
	// カメラ
	//===========================================//

	ComPtr<ID3D12Resource> cameraResource_ = nullptr;

	CameraForGPU* cameraData_ = nullptr;
};
