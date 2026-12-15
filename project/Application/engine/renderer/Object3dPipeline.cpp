#include "Object3dPipeline.h"

// C++
#include <cassert>

// 自作
#include "DirectXCommon.h"
#include "PipelineManager.h"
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
	PipelineManager pipelineManager;
	ID3D12Device* device = dxCommon_->GetDevice();

	// t0～t2は行列、元の頂点、ウェイト。u0は変形後の頂点、b0は頂点数。
	D3D12_ROOT_PARAMETER parameters[5]{};
	for (UINT i = 0; i < 3; ++i) {
		parameters[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
		parameters[i].Descriptor.ShaderRegister = i;
	}
	parameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
	parameters[3].Descriptor.ShaderRegister = 0;
	parameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	parameters[4].Descriptor.ShaderRegister = 0;

	D3D12_ROOT_SIGNATURE_DESC desc{};
	desc.pParameters = parameters;
	desc.NumParameters = _countof(parameters);
	skinningComputeRootSignature_ = pipelineManager.CreateRootSignature(device, desc);
	auto shader = shaderCompiler_->CompileShader(L"resources/shaders/Skinning.CS.hlsl", L"cs_6_0");
	skinningComputeState_ = pipelineManager.CreateComputePipelineState(
		device, skinningComputeRootSignature_.Get(), shader.Get());
}

//=================================================================================================//
// 共通描画設定

void Object3dPipeline::DrawSettingCommon() {

	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	commandList->SetGraphicsRootSignature(rootSignature_.Get());

	commandList->SetPipelineState(pipelineStates_[kBlendModeNormal].Get());

	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	commandList->SetGraphicsRootConstantBufferView(4, cameraResource_->GetGPUVirtualAddress());
}

//=================================================================================================//
// BlendMode設定

void Object3dPipeline::SetBlendMode(BlendMode blendMode, bool skinned) {

	dxCommon_->GetCommandList()->SetPipelineState((skinned ? skinStates_ : pipelineStates_)[blendMode].Get());
}

//=================================================================================================//
// RootSignatureの作成

void Object3dPipeline::CreateRootSignature() {

	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};

	descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	D3D12_DESCRIPTOR_RANGE descriptorRange[1]{};

	descriptorRange[0].BaseShaderRegister = 0;
	descriptorRange[0].NumDescriptors = 1;
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER rootParameters[kPaletteSlot + 1]{};
	// 頂点シェーダーのt0に行列パレットを直接バインドする。
	rootParameters[kPaletteSlot].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
	rootParameters[kPaletteSlot].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	rootParameters[kPaletteSlot].Descriptor.ShaderRegister = 0;

	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[0].Descriptor.ShaderRegister = 0;

	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	rootParameters[1].Descriptor.ShaderRegister = 0;

	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;
	rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;

	rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[3].Descriptor.ShaderRegister = 1;

	rootParameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[4].Descriptor.ShaderRegister = 2;

	rootParameters[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[5].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[5].Descriptor.ShaderRegister = 3;

	rootParameters[6].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[6].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[6].Descriptor.ShaderRegister = 4;

	descriptionRootSignature.pParameters = rootParameters;

	descriptionRootSignature.NumParameters = _countof(rootParameters);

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

	PipelineManager pipelineManager;

	rootSignature_ = pipelineManager.CreateRootSignature(dxCommon_->GetDevice(), descriptionRootSignature);
}

//=================================================================================================//
// GraphicsPipelineの生成

void Object3dPipeline::CreateGraphicsPipeline() {

	CreateRootSignature();

	ComPtr<IDxcBlob> vertexShaderBlob = shaderCompiler_->CompileShader(L"resources/shaders/Object3d.VS.hlsl", L"vs_6_0");

	ComPtr<IDxcBlob> pixelShaderBlob = shaderCompiler_->CompileShader(L"resources/shaders/Object3d.PS.hlsl", L"ps_6_0");

	PipelineManager pipelineManager;

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = pipelineManager.CreateInputLayout();
	auto skinShader = shaderCompiler_->CompileShader(L"resources/shaders/SkinningObject3d.VS.hlsl", L"vs_6_0");
	const auto* base = inputLayoutDesc.pInputElementDescs;
	D3D12_INPUT_ELEMENT_DESC elements[] = {
		base[0], base[1], base[2],
		{ "WEIGHT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "INDEX", 0, DXGI_FORMAT_R32G32B32A32_SINT, 1, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};
	D3D12_INPUT_LAYOUT_DESC skinLayout{ elements, _countof(elements) };

	D3D12_RASTERIZER_DESC rasterizerDesc = pipelineManager.CreateRasterizerState();

	D3D12_DEPTH_STENCIL_DESC depthStencilDesc = pipelineManager.CreateDepthStencilState();

	// BlendModeの数だけPSOを生成
	for (int blendMode = 0; blendMode < kCountOfBlendMode; ++blendMode) {

		D3D12_BLEND_DESC blendDesc = pipelineManager.CreateBlendState(static_cast<BlendMode>(blendMode));

		pipelineStates_[blendMode] = pipelineManager.CreateGraphicsPipelineState(
			dxCommon_->GetDevice(),
			rootSignature_.Get(),
			inputLayoutDesc,
			blendDesc,
			rasterizerDesc,
			depthStencilDesc,
			vertexShaderBlob.Get(),
			pixelShaderBlob.Get());

		skinStates_[blendMode] = pipelineManager.CreateGraphicsPipelineState(
			dxCommon_->GetDevice(), rootSignature_.Get(), skinLayout, blendDesc,
			rasterizerDesc, depthStencilDesc, skinShader.Get(), pixelShaderBlob.Get());
	}
}

//=================================================================================================//
// カメラ用リソース生成

void Object3dPipeline::CreateCameraResource() {

	cameraResource_ = ResourceManager::CreateBufferResource(dxCommon_->GetDevice(), sizeof(CameraForGPU), "cameraResource");

	cameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&cameraData_));

	cameraData_->worldPosition = { 0.0f,0.0f,0.0f };
}
