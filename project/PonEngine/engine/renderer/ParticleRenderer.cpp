#include "ParticleRenderer.h"

// C++
#include <cassert>

// 自作
#include "DirectXCommon.h"
#include "PipelineManager.h"
#include "ShaderCompiler.h"
#include "Mesh.h"

using Microsoft::WRL::ComPtr;

//=================================================================================================//
// 初期化処理

void ParticleRenderer::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, ShaderCompiler* shaderCompiler) {

	assert(dxCommon);

	dxCommon_ = dxCommon;
	compiler_ = shaderCompiler;

	srvManager_ = srvManager;

	ID3D12Device* device = dxCommon_->GetDevice();

	PipelineManager pipelineManager;

	ComPtr<IDxcBlob> vertexShaderBlob = shaderCompiler->CompileShader(L"resources/shaders/Particle.VS.hlsl", L"vs_6_0");

	ComPtr<IDxcBlob> pixelShaderBlob = shaderCompiler->CompileShader(L"resources/shaders/Particle.PS.hlsl", L"ps_6_0");

	D3D12_ROOT_SIGNATURE_DESC descriptionRootSignature{};

	descriptionRootSignature.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	//===========================================//
	// Instancing用のDescriptorRange（VertexShaderのt0）
	//===========================================//

	D3D12_DESCRIPTOR_RANGE descriptorRangeForInstancing[1]{};

	descriptorRangeForInstancing[0].BaseShaderRegister = 0;
	descriptorRangeForInstancing[0].NumDescriptors = 1;
	descriptorRangeForInstancing[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descriptorRangeForInstancing[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	//===========================================//
	// Texture用のDescriptorRange（PixelShaderのt0）
	//===========================================//

	D3D12_DESCRIPTOR_RANGE descriptorRange[1]{};

	descriptorRange[0].BaseShaderRegister = 0;
	descriptorRange[0].NumDescriptors = 1;
	descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER rootParameters[4]{};

	// Material
	rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[0].Descriptor.ShaderRegister = 0;

	// Instancing用のStructuredBuffer
	rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
	rootParameters[1].DescriptorTable.pDescriptorRanges = descriptorRangeForInstancing;
	rootParameters[1].DescriptorTable.NumDescriptorRanges = _countof(descriptorRangeForInstancing);

	// Texture
	rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	rootParameters[2].DescriptorTable.pDescriptorRanges = descriptorRange;
	rootParameters[2].DescriptorTable.NumDescriptorRanges = _countof(descriptorRange);

	rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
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

	rootSignature_ = pipelineManager.CreateRootSignature(device, descriptionRootSignature);

	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = pipelineManager.CreateInputLayout();

	D3D12_RASTERIZER_DESC rasterizerDesc = pipelineManager.CreateRasterizerState();

	D3D12_DEPTH_STENCIL_DESC depthStencilDesc = pipelineManager.CreateDepthStencilState();

	depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;

	// BlendModeの数だけPSOを生成
	for (int blendMode = 0; blendMode < kCountOfBlendMode; ++blendMode) {

		D3D12_BLEND_DESC blendDesc = pipelineManager.CreateBlendState(static_cast<BlendMode>(blendMode));

		pipelineStates_[blendMode] = pipelineManager.CreateGraphicsPipelineState(
			device,
			rootSignature_.Get(),
			inputLayoutDesc,
			blendDesc,
			rasterizerDesc,
			depthStencilDesc,
			vertexShaderBlob.Get(),
			pixelShaderBlob.Get());
	}

	// 全Particle共通の板ポリMesh生成
	mesh_ = std::make_unique<Mesh>();

	mesh_->Initialize(dxCommon_, MeshType::kPlane);
}

//=================================================================================================//
// 終了処理

void ParticleRenderer::Finalize() {
	mesh_.reset();
}

//=================================================================================================//
// 描画前設定

void ParticleRenderer::PreDraw(BlendMode blendMode) {

	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	commandList->SetGraphicsRootSignature(rootSignature_.Get());

	commandList->SetPipelineState(pipelineStates_[blendMode].Get());

	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

}

// GPU版を使用する時だけ追加のシェーダーを読み込む。
void ParticleRenderer::PrepareGPU() {
	if (gpuDraw_) { return; }
	auto device = dxCommon_->GetDevice();
	PipelineManager pipeline;
	D3D12_DESCRIPTOR_RANGE range{ D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, 0 };
	D3D12_ROOT_PARAMETER params[5]{};
	params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	params[0].DescriptorTable = { 1, &range };
	params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; // EmitterSphere
	params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	params[2].Constants = { 1, 0, 2 }; // PerFrame
	params[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
	params[3].Descriptor.ShaderRegister = 1;
	params[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
	params[4].Descriptor.ShaderRegister = 2;
	D3D12_ROOT_SIGNATURE_DESC desc{};
	desc.NumParameters = _countof(params);
	desc.pParameters = params;
	computeRoot_ = pipeline.CreateRootSignature(device, desc);
	auto create = [&](const wchar_t* path) {
		auto shader = compiler_->CompileShader(path, L"cs_6_0");
		return pipeline.CreateComputePipelineState(device, computeRoot_.Get(), shader.Get());
	};
	initialize_ = create(L"resources/shaders/InitializeParticle.CS.hlsl");
	emit_ = create(L"resources/shaders/EmitParticle.CS.hlsl");
	update_ = create(L"resources/shaders/UpdateParticle.CS.hlsl");

	auto vs = compiler_->CompileShader(L"resources/shaders/GPUParticle.VS.hlsl", L"vs_6_0");
	auto ps = compiler_->CompileShader(L"resources/shaders/Particle.PS.hlsl", L"ps_6_0");
	auto layout = pipeline.CreateInputLayout();
	auto blend = pipeline.CreateBlendState(kBlendModeAdd);
	auto raster = pipeline.CreateRasterizerState();
	auto depth = pipeline.CreateDepthStencilState();
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
	gpuDraw_ = pipeline.CreateGraphicsPipelineState(device, rootSignature_.Get(), layout,
		blend, raster, depth, vs.Get(), ps.Get());
}

void ParticleRenderer::BeginGPUCompute(Pass pass) {
	auto cmd = dxCommon_->GetCommandList();
	cmd->SetComputeRootSignature(computeRoot_.Get());
	switch (pass) {
	case Pass::Initialize: cmd->SetPipelineState(initialize_.Get()); break;
	case Pass::Emit: cmd->SetPipelineState(emit_.Get()); break;
	case Pass::Update: cmd->SetPipelineState(update_.Get()); break;
	}
}

void ParticleRenderer::PreDrawGPU() {
	auto cmd = dxCommon_->GetCommandList();
	cmd->SetGraphicsRootSignature(rootSignature_.Get());
	cmd->SetPipelineState(gpuDraw_.Get());
	cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}
