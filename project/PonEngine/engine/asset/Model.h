#pragma once

// C++
#include <map>
#include <string>
#include <vector>
#include <memory>

// 自作
#include "EngineStructs.h"
#include "Mesh.h"

class ModelCommon;
class Material;
struct aiNode;

class Model {
public:

	//===========================================//
	// ノード
	//===========================================//

	struct Node {
		QuaternionTransform transform{ { 1.f, 1.f, 1.f }, { 0.f, 0.f, 0.f, 1.f }, {} };
		Matrix4x4 localMatrix = MathUtility::MakeIdentity4x4();
		std::string name;
		std::vector<Node> children;
	};

	//===========================================//
	// モデルデータ
	//===========================================//

	struct VertexWeightData {
		float weight;
		uint32_t vertexIndex;
	};

	struct JointWeightData {
		Matrix4x4 inverseBindPoseMatrix;
		std::vector<VertexWeightData> vertexWeights;
	};

	struct ModelData {
		std::vector<Mesh::VertexData> vertices;
		std::vector<uint32_t> indices;
		std::map<std::string, JointWeightData> skinClusterData;
		MaterialData material;
		Node rootNode;
	};

public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize (ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename);

	//===========================================//
	// 描画処理
	//===========================================//

	ID3D12Resource* GetVertexResource() const { return mesh_->GetVertexResource(); }
	void Draw(Material& material, const D3D12_VERTEX_BUFFER_VIEW* vertices = nullptr);

	//===========================================//
	// Getter
	//===========================================//

	uint32_t GetTextureIndex() const;
	bool HasBones() const { return !modelData_.skinClusterData.empty(); }
	const ModelData& GetModelData() const { return modelData_; }

	const Node& GetRootNode () const { return modelData_.rootNode; }

private:

	//===========================================//
	// モデルファイル読み込み
	//===========================================//

	static ModelData LoadModelFile (const std::string& directoryPath, const std::string& filename);

	//===========================================//
	// Node読み込み
	//===========================================//

	static Node ReadNode (aiNode* node);

private:

	//===========================================//
	// ModelCommon
	//===========================================//

	ModelCommon* modelCommon_ = nullptr;

	//===========================================//
	// モデルデータ
	//===========================================//

	ModelData modelData_;

	//===========================================//
	// Mesh
	//===========================================//

	std::unique_ptr<Mesh> mesh_;
};
