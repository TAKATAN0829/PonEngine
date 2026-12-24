#include "Model.h"

// C++
#include <cassert>
#include <filesystem>

// assimp
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// 自作
#include "ModelCommon.h"
#include "Material.h"
#include "TextureManager.h"

//=================================================================================================//
// 初期化処理

void Model::Initialize(ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename) {

	assert(modelCommon);

	modelCommon_ = modelCommon;

	//===========================================//
	// モデル読み込み
	//===========================================//

	modelData_ = LoadModelFile(directoryPath, filename);

	//===========================================//
	// 頂点データの初期化
	//===========================================//

	mesh_ = std::make_unique<Mesh>();

	mesh_->Initialize(modelCommon_->GetDxCommon(), modelData_.vertices, modelData_.indices);

	//===========================================//
	// テクスチャ読み込み
	//===========================================//

	if (!modelData_.material.textureFilePath.empty()) {

		modelData_.material.textureIndex = TextureManager::GetInstance()->Load(modelData_.material.textureFilePath);
	}

}

//=================================================================================================//
// 描画処理

void Model::Draw(Material& material, const D3D12_VERTEX_BUFFER_VIEW* vertices) {

	//===========================================//
	// Material・Texture設定
	//===========================================//

	material.Bind();

	//===========================================//
	// VBV設定・DrawCall
	//===========================================//

	mesh_->Draw(1, vertices);
}

//=================================================================================================//
// テクスチャ番号取得

uint32_t Model::GetTextureIndex() const {
	return modelData_.material.textureIndex;
}

//=================================================================================================//
// モデルファイル読み込み

Model::ModelData Model::LoadModelFile(const std::string& directoryPath, const std::string& filename) {

	ModelData modelData;

	Assimp::Importer importer;

	std::string filePath = directoryPath + "/" + filename;

	const aiScene* scene = importer.ReadFile(filePath.c_str(),
		aiProcess_Triangulate | aiProcess_FlipWindingOrder | aiProcess_FlipUVs);

	assert(scene);
	assert(scene->HasMeshes());

	//===========================================//
	// Mesh解析
	//===========================================//

	for (uint32_t meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {

		aiMesh* mesh = scene->mMeshes[meshIndex];

		assert(mesh->HasNormals());
		assert(mesh->HasTextureCoords(0));


		//==============//
		// 頂点の取得

		// メッシュごとに頂点番号が0から始まるので、連結前の頂点数を覚えておく。
		const auto baseVertex = static_cast<uint32_t>(modelData.vertices.size());
		modelData.vertices.resize(modelData.vertices.size() + mesh->mNumVertices);
		for (uint32_t i = 0; i < mesh->mNumVertices; ++i) {
			const auto& position = mesh->mVertices[i];
			const auto& normal = mesh->mNormals[i];
			const auto& texcoord = mesh->mTextureCoords[0][i];
			auto& vertex = modelData.vertices[baseVertex + i];
			vertex.position = { -position.x, position.y, position.z, 1.0f };
			vertex.normal = { -normal.x, normal.y, normal.z };
			vertex.texcoord = { texcoord.x, texcoord.y };
		}

		//==============//
		// 三角形の頂点番号

		for (uint32_t i = 0; i < mesh->mNumFaces; ++i) {
			const aiFace& face = mesh->mFaces[i];
			if (face.mNumIndices != 3) {
				continue;
			}
			for (uint32_t element = 0; element < 3; ++element) {
				modelData.indices.push_back(baseVertex + face.mIndices[element]);
			}
		}

		// Assimpの列ベクトル用行列を転置し、入力・出力の両方でX軸を反転する。
		for (uint32_t b = 0; b < mesh->mNumBones; ++b) {
			const aiBone& bone = *mesh->mBones[b];
			auto& joint = modelData.skinClusterData[bone.mName.C_Str()];
			for (unsigned row = 0; row < 4; ++row) {
				for (unsigned col = 0; col < 4; ++col) {
					float sign = 1.f;
					if ((row == 0) != (col == 0)) {
						sign = -1.f;
					}
					joint.inverseBindPoseMatrix.m[row][col] = sign * bone.mOffsetMatrix[col][row];
				}
			}

			// 頂点番号とウェイトの登録
			for (uint32_t w = 0; w < bone.mNumWeights; ++w) {
				const auto& weight = bone.mWeights[w];
				if (weight.mVertexId < mesh->mNumVertices && weight.mWeight > 0.f) {
					joint.vertexWeights.push_back({ weight.mWeight, baseVertex + weight.mVertexId });
				}
			}
		}
	}

	//===========================================//
	// Material解析
	//===========================================//

	for (uint32_t materialIndex = 0; materialIndex < scene->mNumMaterials; ++materialIndex) {

		aiMaterial* material = scene->mMaterials[materialIndex];

		if (material->GetTextureCount(aiTextureType_DIFFUSE) != 0) {

			aiString textureFilePath;

			material->GetTexture(aiTextureType_DIFFUSE, 0, &textureFilePath);

			// 外部テクスチャはモデルファイルのあるフォルダを基準に解決する。
			modelData.material.textureFilePath =
				(std::filesystem::path(filePath).parent_path() / textureFilePath.C_Str()).generic_string();
		}
	}

	//===========================================//
	// Node解析
	//===========================================//

	modelData.rootNode = ReadNode(scene->mRootNode);

	return modelData;
}

//=================================================================================================//
// Node読み込み

Model::Node Model::ReadNode(aiNode* node) {

	Node result;

	//===========================================//
	// 初期姿勢の取得
	//===========================================//

	aiVector3D scale, translate;
	aiQuaternion rotate;
	node->mTransformation.Decompose(scale, rotate, translate);

	// 頂点とキーフレームに合わせ、X軸を反転して左手座標系に揃える。
	result.transform.scale = { scale.x, scale.y, scale.z };
	result.transform.rotate = { rotate.x, -rotate.y, -rotate.z, rotate.w };
	result.transform.translate = { -translate.x, translate.y, translate.z };
	result.localMatrix = MathUtility::MakeAffineMatrix(
		result.transform.scale, result.transform.rotate, result.transform.translate);

	result.name = node->mName.C_Str();

	//===========================================//
	// 子ノードの読み込み
	//===========================================//

	result.children.resize(node->mNumChildren);

	for (uint32_t childIndex = 0; childIndex < node->mNumChildren; ++childIndex) {

		result.children[childIndex] = ReadNode(node->mChildren[childIndex]);
	}

	return result;
}
