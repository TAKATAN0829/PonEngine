#include "Object3dPipeline.h"

// C++
#include <cassert>

// 自作
#include "DirectXCommon.h"
#include "PipelineFactory.h"
#include "ShaderCompiler.h"
#include "ResourceManager.h"

using Microsoft::WRL::ComPtr;

//=================================================================================================//
// 初期化処理

void Object3dPipeline::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler) {

	assert(dxCommon);

	assert(shaderCompiler);

	dxCommon_ = dxCommon;

	srvManager_ = srvManager;

	shaderCompiler_ = shaderCompiler;

	CreateGraphicsPipeline();
	CreateSkinningComputePipeline();

	CreateCameraResource();
}

//=================================================================================================//
// スキニング用ComputeShaderのルートシグネチャとPSO生成

void Object3dPipeline::CreateSkinningComputePipeline() {
	PipelineFactory pipelineFactory;
	ID3D12Device* device = dxCommon_->GetDevice();

	// 行列・頂点・ウェイト（CS:t0～t2）
	D3D12_ROOT_PARAMETER parameters[5]{};
	D3D12_DESCRIPTOR_RANGE ranges[4]{};
	for (UINT i = 0; i < 4; ++i) {
		ranges[i].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		ranges[i].NumDescriptors = 1;
		ranges[i].BaseShaderRegister = i;
		parameters[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		parameters[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
		parameters[i].DescriptorTable = { 1, &ranges[i] };
	}

	// 変形後の頂点（CS:u0）
	ranges[3].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
	ranges[3].BaseShaderRegister = 0;

	// 頂点数（CS:b0）
	parameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	parameters[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
	parameters[4].Descriptor.ShaderRegister = 0;

	// ルートシグネチャの生成
	D3D12_ROOT_SIGNATURE_DESC desc{};
	desc.pParameters = parameters;
	desc.NumParameters = _countof(parameters);
	skinningComputeRootSignature_ = pipelineFactory.CreateRootSignature(device, desc);

	// スキニング用PSOの生成
	auto shader = shaderCompiler_->CompileShader(L"resources/shaders/Skinning.CS.hlsl", L"cs_6_0");
	skinningComputeState_ = pipelineFactory.CreateComputePipelineState(device, skinningComputeRootSignature_.Get(), shader.Get());
}

//=================================================================================================//
// 共通描画設定

void Object3dPipeline::DrawSettingCommon() {

	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	commandList->SetGraphicsRootSignature(rootSignature_.Get());

	commandList->SetPipelineState(pipelineStates_[kBlendModeNormal].Get());

	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// カメラ（PS:b2）
	commandList->SetGraphicsRootConstantBufferView(4, cameraResource_->GetGPUVirtualAddress());
}

//=================================================================================================//
// BlendMode設定

void Object3dPipeline::SetBlendMode(BlendMode blendMode) {
	dxCommon_->GetCommandList()->SetPipelineState(pipelineStates_[blendMode].Get());
}

void Object3dPipeline::BindSkinningCompute() {
	auto* commands = dxCommon_->GetCommandList();
	commands->SetComputeRootSignature(skinningComputeRootSignature_.Get());
	commands->SetPipelineState(skinningComputeState_.Get());
}

//=================================================================================================//
// RootSignatureの作成

void Object3dPipeline::CreateRootSignature() {

	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};
	descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	//===========================================//
	// テクスチャの参照範囲
	//===========================================//

	D3D12_DESCRIPTOR_RANGE descriptorRange[1]{};
	descriptorRange[0].BaseShaderRegister = 0;
	descriptorRange[0].NumDescriptors = 1;
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	//===========================================//
	// RootParameter設定
	//===========================================//

	D3D12_ROOT_PARAMETER rootParameters[7]{};

	// マテリアル（PS:b0）
	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[0].Descriptor.ShaderRegister = 0;

	// 座標変換行列（VS:b0）
	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	rootParameters[1].Descriptor.ShaderRegister = 0;

	// テクスチャ（PS:t0）
	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;
	rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;

	// 平行光源（PS:b1）
	rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[3].Descriptor.ShaderRegister = 1;

	// カメラ（PS:b2）
	rootParameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[4].Descriptor.ShaderRegister = 2;

	// 点光源（PS:b3）
	rootParameters[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[5].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[5].Descriptor.ShaderRegister = 3;

	// スポットライト（PS:b4）
	rootParameters[6].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[6].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[6].Descriptor.ShaderRegister = 4;

	// ルートパラメータの登録
	descriptionRootSignature.pParameters = rootParameters;
	descriptionRootSignature.NumParameters = _countof(rootParameters);

	//===========================================//
	// サンプラー（PS:s0）
	//===========================================//

	D3D12_STATIC_SAMPLER_DESC staticSamplers[1]{};
	staticSamplers[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	staticSamplers[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	staticSamplers[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	staticSamplers[0].MaxLOD = D3D12_FLOAT32_MAX;
	staticSamplers[0].ShaderRegister = 0;
	staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	descriptionRootSignature.pStaticSamplers = staticSamplers;
	descriptionRootSignature.NumStaticSamplers = _countof(staticSamplers);

	// ルートシグネチャの生成
	PipelineFactory pipelineFactory;

	rootSignature_ = pipelineFactory.CreateRootSignature(dxCommon_->GetDevice(), descriptionRootSignature);
}

//=================================================================================================//
// GraphicsPipelineの生成

void Object3dPipeline::CreateGraphicsPipeline() {

	CreateRootSignature();

	// シェーダーのコンパイル
	ComPtr<IDxcBlob> vertexShaderBlob = shaderCompiler_->CompileShader(L"resources/shaders/Object3d.VS.hlsl", L"vs_6_0");

	ComPtr<IDxcBlob> pixelShaderBlob = shaderCompiler_->CompileShader(L"resources/shaders/Object3d.PS.hlsl", L"ps_6_0");

	PipelineFactory pipelineFactory;

	// 頂点入力と描画状態
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = pipelineFactory.CreateInputLayout();

	D3D12_RASTERIZER_DESC rasterizerDesc = pipelineFactory.CreateRasterizerState();

	D3D12_DEPTH_STENCIL_DESC depthStencilDesc = pipelineFactory.CreateDepthStencilState();

	// BlendModeの数だけPSOを生成
	for (int blendMode = 0; blendMode < kCountOfBlendMode; ++blendMode) {

		D3D12_BLEND_DESC blendDesc = pipelineFactory.CreateBlendState(static_cast<BlendMode>(blendMode));

		pipelineStates_[blendMode] = pipelineFactory.CreateGraphicsPipelineState(
			dxCommon_->GetDevice(),
			rootSignature_.Get(),
			inputLayoutDesc,
			blendDesc,
			rasterizerDesc,
			depthStencilDesc,
			vertexShaderBlob.Get(),
			pixelShaderBlob.Get());
	}
}

//=================================================================================================//
// カメラ用リソース生成

void Object3dPipeline::CreateCameraResource() {

	cameraResource_ = ResourceManager::CreateBufferResource(dxCommon_->GetDevice(), sizeof(CameraForGPU), "cameraResource");

	cameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&cameraData_));

	cameraData_->worldPosition = { 0.0f,0.0f,0.0f };
}
