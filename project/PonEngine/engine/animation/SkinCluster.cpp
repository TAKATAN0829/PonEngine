#include "SkinCluster.h"
#include <cstring>
#include <stdexcept>
#include <utility>
#include "ResourceManager.h"
#include "SrvManager.h"
#include "MathUtility.h"

//=================================================================================================//
// 生成時の状態設定

SkinCluster::SkinCluster() {
	srv_ = nullptr;
	outputView_ = {};
	outputState_ = D3D12_RESOURCE_STATE_COMMON;
	vertexCount_ = 0;
	isDirty_ = false;
}

//=================================================================================================//
// 初期化処理

void SkinCluster::Initialize(ID3D12Device* device, SrvManager* srv, const Skeleton& skeleton, const Model& source) {
	//===========================================//
	// 骨ごとのウェイトを頂点ごとに並べ替える
	//===========================================//

	const auto& model = source.GetModelData();
	static_assert(sizeof(Mesh::VertexData) == 36 && sizeof(VertexInfluence) == 32 && sizeof(WellForGPU) == 128);
	if (model.vertices.empty() || model.vertices.size() > kMaxDispatchGroups * kThreadGroupSize) {
		throw std::runtime_error("Invalid skinning dispatch size");
	}
	vertexCount_ = static_cast<UINT>(model.vertices.size());
	inverseBindPoseMatrices_.assign(skeleton.joints.size(), MathUtility::MakeIdentity4x4());
	std::vector<VertexInfluence> influences(model.vertices.size());

	// ジョイント名と逆バインド行列の対応付け
	for (const auto& [name, data] : model.skinClusterData) {
		auto it = skeleton.jointMap.find(name);
		if (it == skeleton.jointMap.end()) {
			continue;
		}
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

	// ウェイトの正規化
	for (auto& influence : influences) {
		float sum = 0.f;
		for (float weight : influence.weights) {
			sum += weight;
		}
		if (sum > 0.f) {
			for (float& weight : influence.weights) {
				weight /= sum;
			}
		}
	}

	// 固定の頂点情報は一度だけ転送し、行列だけ毎フレーム書き換える。
	const UINT bytes = static_cast<UINT>(sizeof(VertexInfluence) * influences.size());
	influenceResource_ = ResourceManager::CreateBufferResource(device, bytes, "skinInfluences");
	void* mapped = nullptr;
	if (FAILED(influenceResource_->Map(0, nullptr, &mapped))) {
		throw std::runtime_error("Skin influence map failed");
	}
	std::memcpy(mapped, influences.data(), bytes);
	influenceResource_->Unmap(0, nullptr);

	// 行列パレットの確保
	paletteResource_ = ResourceManager::CreateBufferResource(device, sizeof(WellForGPU) * skeleton.joints.size(), "skinPalette");
	if (FAILED(paletteResource_->Map(0, nullptr, &mapped))) {
		throw std::runtime_error("Skin palette map failed");
	}
	palette_ = { static_cast<WellForGPU*>(mapped), skeleton.joints.size() };
	// GPUが直接書き込める出力バッファを作り、描画時は同じ領域をVBVとして読む。
	D3D12_HEAP_PROPERTIES heap{};
	heap.Type = D3D12_HEAP_TYPE_DEFAULT;
	D3D12_RESOURCE_DESC desc{};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = sizeof(Mesh::VertexData) * vertexCount_;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
	if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&output_)))) {
		throw std::runtime_error("Skinning output allocation failed");
	}
	outputView_ = { output_->GetGPUVirtualAddress(), static_cast<UINT>(desc.Width), sizeof(Mesh::VertexData) };

	// 頂点数の定数バッファ
	info_ = ResourceManager::CreateBufferResource(device, 256, "skinInfo");
	if (FAILED(info_->Map(0, nullptr, &mapped))) {
		throw std::runtime_error("Skin info map failed");
	}
	std::memcpy(mapped, &vertexCount_, sizeof(vertexCount_));
	info_->Unmap(0, nullptr);

	// ディスクリプタの確保
	srv_ = srv;
	descriptors_.reserve(kDescriptorCount);
	for (UINT i = 0; i < kDescriptorCount; ++i) {
		if (srv_->IsFull()) {
			throw std::runtime_error("Skinning descriptor heap full");
		}
		descriptors_.push_back(srv_->Allocate());
	}

	// 入力バッファのSRV
	srv_->CreateSRVforStructuredBuffer(descriptors_[0], paletteResource_.Get(), static_cast<UINT>(palette_.size()), sizeof(WellForGPU));
	srv_->CreateSRVforStructuredBuffer(descriptors_[1], source.GetVertexResource(), vertexCount_, sizeof(Mesh::VertexData));
	srv_->CreateSRVforStructuredBuffer(descriptors_[2], influenceResource_.Get(), vertexCount_, sizeof(VertexInfluence));

	// 変形後の頂点を書き込むUAV
	D3D12_UNORDERED_ACCESS_VIEW_DESC uav{};
	uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
	uav.Buffer.NumElements = vertexCount_;
	uav.Buffer.StructureByteStride = sizeof(Mesh::VertexData);
	device->CreateUnorderedAccessView(output_.Get(), nullptr, &uav, srv_->GetCPUDescriptorHandle(descriptors_[3]));
	Update(skeleton);
}

//=================================================================================================//
// 基準姿勢から現在の姿勢への変換と法線用の逆転置行列を更新

void SkinCluster::Update(const Skeleton& skeleton) {
	isDirty_ = true;
	for (size_t i = 0; i < palette_.size(); ++i) {
		const auto matrix = MathUtility::Multiply(inverseBindPoseMatrices_[i], skeleton.joints[i].skeletonSpaceMatrix);
		palette_[i] = { matrix, MathUtility::Transpose(MathUtility::Inverse(matrix)) };
	}
}

//=================================================================================================//
// 終了処理

SkinCluster::~SkinCluster() {
	for (uint32_t index : descriptors_) {
		srv_->Free(index);
	}
}

//=================================================================================================//
// GPUでのスキニング計算

// 同じ姿勢を複数回描画する場合は計算結果を再利用する。
void SkinCluster::Dispatch(ID3D12GraphicsCommandList* commands) {
	if (!isDirty_) {
		return;
	}

	// 出力バッファをUAVに切り替え
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = output_.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = outputState_;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
	commands->ResourceBarrier(1, &barrier);

	// 計算用バッファのバインド
	for (UINT i = 0; i < kDescriptorCount; ++i) {
		commands->SetComputeRootDescriptorTable(i, srv_->GetGPUDescriptorHandle(descriptors_[i]));
	}
	commands->SetComputeRootConstantBufferView(4, info_->GetGPUVirtualAddress());
	// Skinning.CS.hlslの1グループは1024頂点。端数は切り上げる。
	commands->Dispatch((vertexCount_ + kThreadGroupSize - 1) / kThreadGroupSize, 1, 1);
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
	outputState_ = barrier.Transition.StateAfter;
	commands->ResourceBarrier(1, &barrier);
	isDirty_ = false;
}
