#pragma once

#include <memory>

// DirectX
#include <d3d12.h>

// WRL
#include <wrl.h>

using Microsoft::WRL::ComPtr;

class DirectXCommon;
class ShaderCompiler;
class SrvManager;
#include "Mesh.h"

//=================================================================================================//
// スプライト共通部

class SpritePipeline {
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
	// 終了処理
	//===========================================//

	void Finalize();

	//===========================================//
	// Getter
	//===========================================//

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

	SrvManager* GetSrvManager() const { return srvManager_; }

	Mesh* GetMesh() const { return mesh_.get(); }

private:

	//===========================================//
	// RootSignatureの作成
	//===========================================//

	void CreateRootSignature();

	//===========================================//
	// GraphicsPipelineの生成
	//===========================================//

	void CreateGraphicsPipeline();

private:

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

	ComPtr<ID3D12PipelineState> pipelineState_ = nullptr;

	//===========================================//
	// 全Sprite共通の単位矩形Mesh
	//===========================================//

	std::unique_ptr<Mesh> mesh_;
};
