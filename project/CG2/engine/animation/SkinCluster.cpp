#include "SkinCluster.h"
#include <cstring>
#include <stdexcept>
#include <utility>
#include "ResourceManager.h"
#include "MathUtility.h"

//=================================================================================================//
// 骨ごとのウェイトを頂点ごとに並べ替える

void SkinCluster::Initialize(ID3D12Device* device, const Skeleton& skeleton, const Model::ModelData& model) {
	inverseBindPoseMatrices_.assign(skeleton.joints.size(), MathUtility::MakeIdentity4x4());
	std::vector<VertexInfluence> influences(model.vertices.size());
	for (const auto& [name, data] : model.skinClusterData) {
		auto it = skeleton.jointMap.find(name);
		if (it == skeleton.jointMap.end()) { continue; }
		inverseBindPoseMatrices_[it->second] = data.inverseBindPoseMatrix;
		for (const auto& vertex : data.vertexWeights) {
			auto& dst = influences.at(vertex.vertexIndex);
			float weight = vertex.weight;
			int32_t joint = it->second;
			// 影響が大きい順に最大4本を残す。
			for (size_t i = 0; i < dst.weights.size(); ++i) {
				if (weight > dst.weights[i]) {
					std::swap(weight, dst.weights[i]);
					std::swap(joint, dst.jointIndices[i]);
				}
			}
		}
	}
	for (auto& influence : influences) {
		float sum = 0.f;
		for (float w : influence.weights) { sum += w; }
		if (sum > 0.f) {
			for (float& w : influence.weights) { w /= sum; }
		}
	}

	// 固定の頂点情報は一度だけ転送し、行列だけ毎フレーム書き換える。
	const UINT bytes = static_cast<UINT>(sizeof(VertexInfluence) * influences.size());
	influenceResource_ = ResourceManager::CreateBufferResource(device, bytes, "skinInfluences");
	void* mapped = nullptr;
	if (FAILED(influenceResource_->Map(0, nullptr, &mapped))) { throw std::runtime_error("Skin influence map failed"); }
	std::memcpy(mapped, influences.data(), bytes);
	influenceResource_->Unmap(0, nullptr);
	influenceView_ = { influenceResource_->GetGPUVirtualAddress(), bytes, sizeof(VertexInfluence) };

	paletteResource_ = ResourceManager::CreateBufferResource(device, sizeof(WellForGPU) * skeleton.joints.size(), "skinPalette");
	if (FAILED(paletteResource_->Map(0, nullptr, &mapped))) { throw std::runtime_error("Skin palette map failed"); }
	palette_ = { static_cast<WellForGPU*>(mapped), skeleton.joints.size() };
	Update(skeleton);
}

//=================================================================================================//
// 基準姿勢から現在の姿勢への変換と法線用の逆転置行列を更新

void SkinCluster::Update(const Skeleton& skeleton) {
	for (size_t i = 0; i < palette_.size(); ++i) {
		const auto matrix = MathUtility::Multiply(inverseBindPoseMatrices_[i], skeleton.joints[i].skeletonSpaceMatrix);
		palette_[i] = { matrix, MathUtility::Transpose(MathUtility::Inverse(matrix)) };
	}
}

void SkinCluster::Bind(ID3D12GraphicsCommandList* commands, UINT slot) const {
	commands->IASetVertexBuffers(1, 1, &influenceView_);
	commands->SetGraphicsRootShaderResourceView(slot, paletteResource_->GetGPUVirtualAddress());
}
