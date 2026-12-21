#pragma once

#include <array>
#include <span>
#include <vector>
#include <d3d12.h>
#include <wrl.h>
#include "Skeleton.h"

class SrvManager;

class SkinCluster {
public:
	SkinCluster() = default;
	~SkinCluster();
	SkinCluster(const SkinCluster&) = delete;
	SkinCluster& operator=(const SkinCluster&) = delete;
	void Initialize(ID3D12Device* device, SrvManager* srv, const Skeleton& skeleton, const Model& source);
	void Update(const Skeleton& skeleton);
	void Dispatch(ID3D12GraphicsCommandList* commands);
	const D3D12_VERTEX_BUFFER_VIEW& GetOutputView() const { return outputView_; }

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
	SrvManager* srv_ = nullptr;
	std::vector<uint32_t> descriptors_;
	Microsoft::WRL::ComPtr<ID3D12Resource> output_;
	Microsoft::WRL::ComPtr<ID3D12Resource> info_;
	D3D12_VERTEX_BUFFER_VIEW outputView_{};
	D3D12_RESOURCE_STATES outputState_ = D3D12_RESOURCE_STATE_COMMON;
	UINT vertexCount_ = 0;
	bool dirty_ = false;
	Microsoft::WRL::ComPtr<ID3D12Resource> paletteResource_;
	std::span<WellForGPU> palette_;
};
