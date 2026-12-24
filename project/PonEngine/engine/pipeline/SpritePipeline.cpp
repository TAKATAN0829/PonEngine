#include "SpritePipeline.h"

// C++
#include <cassert>

// 自作
#include "DirectXCommon.h"
#include "ShaderCompiler.h"
#include "Mesh.h"
#include "PipelineFactory.h"

using Microsoft::WRL::ComPtr;

//=================================================================================================//
// 初期化処理

void SpritePipeline::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler) {

	assert(dxCommon);

	assert(shaderCompiler);

	// 引数で受け取ってメンバ変数に記録する
	dxCommon_ = dxCommon;

	srvManager_ = srvManager;

	shaderCompiler_ = shaderCompiler;

	// GraphicsPipelineの生成
	CreateGraphicsPipeline();

	// 全Sprite共通の単位矩形Mesh生成
	mesh_ = std::make_unique<Mesh>();

	mesh_->Initialize(dxCommon_, MeshType::kSprite);
}

//=================================================================================================//
// 終了処理

void SpritePipeline::Finalize() {
	mesh_.reset();
}

//=================================================================================================//
// RootSignatureの作成

void SpritePipeline::CreateRootSignature() {

	ID3D12Device* device = dxCommon_->GetDevice();

	//===========================================//
	// RootSignature作成
	//===========================================//

	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};

	descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	//===========================================//
	// DescriptorRange作成
	//===========================================//

	D3D12_DESCRIPTOR_RANGE descriptorRange[1] = {};

	descriptorRange[0].BaseShaderRegister = 0;

	descriptorRange[0].NumDescriptors = 1;

	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;

	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	//===========================================//
	// RootParameter作成
	//===========================================//

	D3D12_ROOT_PARAMETER rootParameters[4] = {};

	// Material
	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[0].Descriptor.ShaderRegister = 0;

	// WVP
	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	rootParameters[1].Descriptor.ShaderRegister = 0;

	// Texture
	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;
	rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;

	// DirectionalLight
	rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[3].Descriptor.ShaderRegister = 1;

	descriptionRootSignature.pParameters = rootParameters;

	descriptionRootSignature.NumParameters = _countof (rootParameters);

	//===========================================//
	// Sampler作成
	//===========================================//

	D3D12_STATIC_SAMPLER_DESC staticSamplers[1] = {};

	staticSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;

	staticSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;

	staticSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;

	staticSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;

	staticSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;

	staticSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;

	staticSamplers[0].ShaderRegister = 0;

	staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	descriptionRootSignature.pStaticSamplers = staticSamplers;

	descriptionRootSignature.NumStaticSamplers = 1;

	//===========================================//
	// 共通の生成処理に設定を渡す。
	PipelineFactory factory;
	rootSignature_ = factory.CreateRootSignature(device, descriptionRootSignature);
}

//=================================================================================================//
// GraphicsPipelineの生成

void SpritePipeline::CreateGraphicsPipeline() {

	// GraphicsPipelineの生成にはRootSignatureが必要なので最初に作成する
	CreateRootSignature();

	ID3D12Device* device = dxCommon_->GetDevice();

	//===========================================//
	// スプライトは通常合成で両面を描き、深度判定を行わない。
	PipelineFactory factory;
	auto layout = factory.CreateInputLayout();
	auto blend = factory.CreateBlendState(kBlendModeNormal);
	auto raster = factory.CreateRasterizerState();
	raster.CullMode = D3D12_CULL_MODE_NONE;
	auto depth = factory.CreateDepthStencilState();
	depth.DepthEnable = false;
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;

	// シェーダーのコンパイルとPSO生成
	auto vs = shaderCompiler_->CompileShader(L"resources/shaders/Sprite.VS.hlsl", L"vs_6_0");
	auto ps = shaderCompiler_->CompileShader(L"resources/shaders/Sprite.PS.hlsl", L"ps_6_0");
	pipelineState_ = factory.CreateGraphicsPipelineState(device, rootSignature_.Get(), layout,
		blend, raster, depth, vs.Get(), ps.Get());
}

//=================================================================================================//
// 共通描画設定

void SpritePipeline::DrawSettingCommon() {

	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	// RootSignatureをセットするコマンド
	commandList->SetGraphicsRootSignature(rootSignature_.Get());

	// GraphicsPipelineStateをセットするコマンド
	commandList->SetPipelineState(pipelineState_.Get());

	// PrimitiveTopologyをセットするコマンド
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

}
