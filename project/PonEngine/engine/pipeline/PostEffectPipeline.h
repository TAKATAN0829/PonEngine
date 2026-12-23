#pragma once

// 自作
#include "MathUtility.h"

// DirectX
#include <d3d12.h>
#include <wrl.h>

// C++
#include <array>

using Microsoft::WRL::ComPtr;

class ShaderCompiler;

enum class PostEffectType {
	None,
	Grayscale,
	Vignette,
	BoxFilter,
	GaussianFilter,
	LuminanceOutline,
	DepthOutline,
	RadialBlur,
	Dissolve,
	Random,
	Count
};

struct PostEffectSettings {
	PostEffectSettings();

	//===========================================//
	// エフェクトの選択と調整値
	//===========================================//

	PostEffectType type;
	float vignetteScale;
	float vignettePower;
	float luminanceStrength;
	float depthStrength;
	bool isEdgesOnly;

	//===========================================//
	// GPUへ渡すデータ
	//===========================================//

	// b0 に送る順序は各シェーダーの cbuffer と揃える。
	struct RadialData {
		RadialData();
		float center[2];
		float width;
		int samples;
	};
	RadialData radial;
	
	struct DissolveData {
		DissolveData();
		float threshold;
		float edgeWidth;
		float padding[2];
		float edgeColor[3];
	};
	DissolveData dissolve;

	struct NoiseData {
		NoiseData();
		float time;
		float amount;
	};
	NoiseData noise;

	//===========================================//
	// 時間変化と入力画像
	//===========================================//

	bool isNoiseAnimated;
	bool isDissolveAnimated;
	int maskIndex;
	std::array<D3D12_GPU_DESCRIPTOR_HANDLE, 2> maskSrv;
	Matrix4x4 projectionInverse;

	//===========================================//
	// フィルターと色
	//===========================================//

	int filterRadius;
	float gaussianSigma;
	std::array<float, 3> tintColor;
};

// 全画面描画のエフェクトを切り替える。
class PostEffectPipeline {
public:
	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(ID3D12Device* device, ShaderCompiler* compiler);

	//===========================================//
	// 描画設定
	//===========================================//

	void Bind(ID3D12GraphicsCommandList* commands, D3D12_GPU_DESCRIPTOR_HANDLE source, D3D12_GPU_DESCRIPTOR_HANDLE depthSource, const PostEffectSettings& settings) const;

private:
	//===========================================//
	// パイプラインと調整用バッファ
	//===========================================//

	ComPtr<ID3D12RootSignature> rootSignature_;
	std::array<ComPtr<ID3D12PipelineState>, static_cast<size_t>(PostEffectType::Count)> pipelineStates_;
	ComPtr<ID3D12Resource> parameterBuffer_;
	void* mappedParameters_;
};
