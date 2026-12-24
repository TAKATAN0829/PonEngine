#include "PostEffectPipeline.h"
#include "PipelineFactory.h"
#include "ShaderCompiler.h"
#include "ResourceManager.h"
#include <cstring>
#include <stdexcept>

//=================================================================================================//
// エフェクト設定の初期値

PostEffectSettings::RadialData::RadialData() {
	center[0] = 0.5f;
	center[1] = 0.5f;
	width = 0.01f;
	samples = 10;
}

PostEffectSettings::DissolveData::DissolveData() {
	threshold = 0.5f;
	edgeWidth = 0.03f;
	padding[0] = 0.0f;
	padding[1] = 0.0f;
	edgeColor[0] = 1.0f;
	edgeColor[1] = 0.4f;
	edgeColor[2] = 0.3f;
}

PostEffectSettings::NoiseData::NoiseData() {
	time = 1.0f;
	amount = 1.0f;
}

PostEffectSettings::PostEffectSettings() {
	//===========================================//
	// エフェクトの選択と色
	//===========================================//

	type = PostEffectType::None;
	tintColor = { 1.0f, 1.0f, 1.0f };

	//===========================================//
	// 周辺減光と輪郭
	//===========================================//

	vignetteScale = 16.0f;
	vignettePower = 0.8f;
	luminanceStrength = 6.0f;
	depthStrength = 1.0f;
	isEdgesOnly = false;
	projectionInverse = MathUtility::MakeIdentity4x4();

	//===========================================//
	// フィルター
	//===========================================//

	filterRadius = 1;
	gaussianSigma = 2.0f;

	//===========================================//
	// ノイズとディゾルブ
	//===========================================//

	isNoiseAnimated = true;
	isDissolveAnimated = false;
	maskIndex = 0;
	maskSrv = {};
}

//=================================================================================================//
// 初期化処理

void PostEffectPipeline::Initialize(ID3D12Device* device, ShaderCompiler* compiler) {
	// FullScreen.PS.hlsl の t0 にシーンの画像、s0 にサンプラーを割り当てる。
	D3D12_DESCRIPTOR_RANGE range{ D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0 };
	D3D12_ROOT_PARAMETER parameters[3]{};
	auto& texture = parameters[0];
	auto& constants = parameters[1];
	constants.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	constants.Descriptor.ShaderRegister = 0;
	constants.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	texture.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	texture.DescriptorTable = { 1, &range };
	texture.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	// [0] 色 t0、[1] 調整値 b0、[2] 深度 t1。色と深度のSRVは別々に確保している。
	D3D12_DESCRIPTOR_RANGE depthRange{ D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, 0, 0 };
	parameters[2] = texture;
	parameters[2].DescriptorTable.pDescriptorRanges = &depthRange;

	D3D12_STATIC_SAMPLER_DESC samplers[2]{};
	auto& sampler = samplers[0];
	sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
	sampler.MaxLOD = D3D12_FLOAT32_MAX;
	sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	D3D12_ROOT_SIGNATURE_DESC desc{};
	// 深度は手前と奥の値を補間しないよう、s1 で最寄りの値を読む。
	samplers[1] = sampler;
	samplers[1].ShaderRegister = 1;
	samplers[1].Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;

	// ルートシグネチャの生成
	desc.NumParameters = 3;
	desc.pParameters = parameters;
	desc.NumStaticSamplers = 2;
	desc.pStaticSamplers = samplers;
	PipelineFactory factory;
	rootSignature_ = factory.CreateRootSignature(device, desc);

	// SV_VertexID から三角形を作るので頂点バッファは不要。
	D3D12_INPUT_LAYOUT_DESC layout{};
	auto blend = factory.CreateBlendState(kBlendModeNone);
	auto raster = factory.CreateRasterizerState();
	raster.CullMode = D3D12_CULL_MODE_NONE;
	auto depth = factory.CreateDepthStencilState();
	depth.DepthEnable = false;
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;

	// 共通シェーダーとPSOの生成
	auto vs = compiler->CompileShader(L"resources/shaders/FullScreen.VS.hlsl", L"vs_6_0");
	auto createPipeline = [&](PostEffectType type, const wchar_t* path) {
		auto ps = compiler->CompileShader(path, L"ps_6_0");
		pipelineStates_[static_cast<size_t>(type)] = factory.CreateGraphicsPipelineState(
			device, rootSignature_.Get(), layout, blend, raster, depth, vs.Get(), ps.Get());
	};

	// エフェクトごとの登録
	createPipeline(PostEffectType::None, L"resources/shaders/FullScreen.PS.hlsl");
	createPipeline(PostEffectType::Grayscale, L"resources/shaders/Grayscale.PS.hlsl");
	createPipeline(PostEffectType::Vignette, L"resources/shaders/Vignette.PS.hlsl");
	createPipeline(PostEffectType::BoxFilter, L"resources/shaders/BoxFilter.PS.hlsl");

	createPipeline(PostEffectType::GaussianFilter, L"resources/shaders/GaussianFilter.PS.hlsl");

	createPipeline(PostEffectType::LuminanceOutline, L"resources/shaders/LuminanceBasedOutline.PS.hlsl");
	createPipeline(PostEffectType::RadialBlur, L"resources/shaders/RadialBlur.PS.hlsl");
	createPipeline(PostEffectType::Dissolve, L"resources/shaders/Dissolve.PS.hlsl");
	createPipeline(PostEffectType::Random, L"resources/shaders/Random.PS.hlsl");
	createPipeline(PostEffectType::DepthOutline, L"resources/shaders/DepthBasedOutline.PS.hlsl");

	// パラメータ用バッファの確保
	parameterBuffer_ = ResourceManager::CreateBufferResource(device, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT, "PostEffectParameters");
	D3D12_RANGE noRead{ 0, 0 };
	if (FAILED(parameterBuffer_->Map(0, &noRead, &mappedParameters_))) {
		throw std::runtime_error("Failed to map PostEffectParameters");
	}
}

//=================================================================================================//
// 描画設定

void PostEffectPipeline::Bind(ID3D12GraphicsCommandList* commands, D3D12_GPU_DESCRIPTOR_HANDLE source, D3D12_GPU_DESCRIPTOR_HANDLE depthSource, const PostEffectSettings& settings) const {
	commands->SetGraphicsRootSignature(rootSignature_.Get());
	commands->SetPipelineState(pipelineStates_.at(static_cast<size_t>(settings.type)).Get());

	// 1フレームに1回、選択中のシェーダーの b0 に合わせて書き込む。
	if (settings.type == PostEffectType::RadialBlur) {
		std::memcpy(mappedParameters_, &settings.radial, sizeof(settings.radial));
	} else if (settings.type == PostEffectType::Dissolve) {
		// t1 は深度の代わりに、消える順番を決めるマスクを読む。
		commands->SetGraphicsRootDescriptorTable(2, settings.maskSrv.at(settings.maskIndex));
		std::memcpy(mappedParameters_, &settings.dissolve, sizeof(settings.dissolve));
	} else if (settings.type == PostEffectType::Random) {
		std::memcpy(mappedParameters_, &settings.noise, sizeof(settings.noise));
	} else if (settings.type == PostEffectType::LuminanceOutline || settings.type == PostEffectType::DepthOutline) {
		// 輪郭検出の設定
		struct OutlineData {
			Matrix4x4 projectionInverse;
			float strength;
			unsigned int isEdgesOnly;
		};
		OutlineData data{ settings.projectionInverse, settings.luminanceStrength, settings.isEdgesOnly };
		if (settings.type == PostEffectType::DepthOutline) {
			data.strength = settings.depthStrength;
			commands->SetGraphicsRootDescriptorTable(2, depthSource);
		}
		std::memcpy(mappedParameters_, &data, sizeof(data));
	} else if (settings.type == PostEffectType::Grayscale) {
		std::memcpy(mappedParameters_, settings.tintColor.data(), 3 * sizeof(float));
	} else if (settings.type == PostEffectType::Vignette) {
		const float vignette[] = { settings.vignetteScale, settings.vignettePower };
		std::memcpy(mappedParameters_, vignette, sizeof(vignette));
	} else if (settings.type == PostEffectType::BoxFilter || settings.type == PostEffectType::GaussianFilter) {
		// フィルターの半径と標準偏差
		struct FilterData {
			int radius;
			float sigma;
		};
		const FilterData filter{ settings.filterRadius, settings.gaussianSigma };
		std::memcpy(mappedParameters_, &filter, sizeof(filter));
	}

	// 入力画像と定数バッファのバインド
	commands->SetGraphicsRootConstantBufferView(1, parameterBuffer_->GetGPUVirtualAddress());
	commands->SetGraphicsRootDescriptorTable(0, source);
	commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}
