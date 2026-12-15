#pragma once

#include <array>
#include <span>
#include <vector>
#include <d3d12.h>
#include <wrl.h>
#include "Skeleton.h"

class SkinCluster {
public:
	void Initialize(ID3D12Device* device, const Skeleton& skeleton, const Model::ModelData& model);
	void Update(const Skeleton& skeleton);
	void Bind(ID3D12GraphicsCommandList* commands, UINT slot) const;

private:
	struct VertexInfluence {
		std::array<float, 4> weights{};
		std::array<int32_t, 4> jointIndices{};
	};

	struct WellForGPU {
		Matrix4x4 skeletonSpaceMatrix;
		Matrix4x4 skeletonSpaceInverseTransposeMatrix;
	};

	std::vector<Matrix4x4> inverseBindPoseMatrices_;
	Microsoft::WRL::ComPtr<ID3D12Resource> influenceResource_;
	D3D12_VERTEX_BUFFER_VIEW influenceView_{};
	Microsoft::WRL::ComPtr<ID3D12Resource> paletteResource_;
	std::span<WellForGPU> palette_;
};
