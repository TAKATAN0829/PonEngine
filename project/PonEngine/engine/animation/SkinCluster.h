#pragma once

#include <array>
#include <span>
#include <vector>
#include <d3d12.h>
#include <wrl.h>

#include "Skeleton.h"

using Microsoft::WRL::ComPtr;

class SrvManager;

class SkinCluster {
public:
	SkinCluster();
	~SkinCluster();
	SkinCluster(const SkinCluster&) = delete;
	SkinCluster& operator=(const SkinCluster&) = delete;

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(ID3D12Device* device, SrvManager* srv, const Skeleton& skeleton, const Model& source);

	//===========================================//
	// 更新・計算処理
	//===========================================//

	void Update(const Skeleton& skeleton);
	void Dispatch(ID3D12GraphicsCommandList* commands);

	//===========================================//
	// Getter
	//===========================================//

	const D3D12_VERTEX_BUFFER_VIEW& GetOutputView() const { return outputView_; }

private:
	//===========================================//
	// 定数
	//===========================================//

	// ComputeShaderの実行単位
	static constexpr UINT kThreadGroupSize = 1024;
	static constexpr UINT kMaxDispatchGroups = 65535;

	// ディスクリプター
	static constexpr UINT kDescriptorCount = 4;

	//===========================================//
	// GPUへ渡すデータ
	//===========================================//

	struct VertexInfluence {
		std::array<float, 4> weights;
		std::array<int32_t, 4> jointIndices;
	};

	struct WellForGPU {
		Matrix4x4 skeletonSpaceMatrix;
		Matrix4x4 skeletonSpaceInverseTransposeMatrix;
	};

	//===========================================//
	// スキニングのリソース
	//===========================================//

	std::vector<Matrix4x4> inverseBindPoseMatrices_;
	ComPtr<ID3D12Resource> influenceResource_;
	SrvManager* srv_;
	std::vector<uint32_t> descriptors_;
	ComPtr<ID3D12Resource> output_;
	ComPtr<ID3D12Resource> info_;
	D3D12_VERTEX_BUFFER_VIEW outputView_;
	D3D12_RESOURCE_STATES outputState_;
	UINT vertexCount_;
	bool isDirty_;
	ComPtr<ID3D12Resource> paletteResource_;
	std::span<WellForGPU> palette_;
};
