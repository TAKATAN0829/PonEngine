#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <array>
#include "MathUtility.h"

class ShaderCompiler;

enum class PostEffectType { None, Grayscale, Vignette, BoxFilter, GaussianFilter, LuminanceOutline, DepthOutline, RadialBlur, Dissolve, Random, Count };

struct PostEffectSettings {
	PostEffectType type = PostEffectType::None;
	float vignetteScale = 16.0f;
	float vignettePower = 0.8f;
	float luminanceStrength = 6.0f;
	float depthStrength = 1.0f;
	bool edgesOnly = false;
	// b0 に送る順序は各シェーダーの cbuffer と揃える。
	struct RadialData {
		float center[2] = { 0.5f, 0.5f };
		float width = 0.01f;
		int samples = 10;
	} radial;
	struct DissolveData {
		float threshold = 0.5f;
		float edgeWidth = 0.03f;
		float padding[2]{};
		float edgeColor[3] = { 1.0f, 0.4f, 0.3f };
	} dissolve;
	struct NoiseData {
		float time = 1.0f;
		float amount = 1.0f;
	} noise;
	bool animateNoise = true;
	bool animateDissolve = false;
	int maskIndex = 0;
	std::array<D3D12_GPU_DESCRIPTOR_HANDLE, 2> maskSrv{};
	Matrix4x4 projectionInverse = MathUtility::MakeIdentity4x4();
	int filterRadius = 1;
	float gaussianSigma = 2.0f;
	std::array<float, 3> tintColor{ 1.0f, 1.0f, 1.0f };
};

// 全画面描画のエフェクトを切り替える。
class PostEffectPipeline {
public:
	void Initialize(ID3D12Device* device, ShaderCompiler* compiler);
	void Bind(ID3D12GraphicsCommandList* commands, D3D12_GPU_DESCRIPTOR_HANDLE source, D3D12_GPU_DESCRIPTOR_HANDLE depthSource, const PostEffectSettings& settings) const;

private:
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	std::array<Microsoft::WRL::ComPtr<ID3D12PipelineState>, static_cast<size_t>(PostEffectType::Count)> pipelineStates_;
	Microsoft::WRL::ComPtr<ID3D12Resource> parameterBuffer_;
	void* mappedParameters_ = nullptr;
};
