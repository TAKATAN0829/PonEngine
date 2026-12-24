#include "Mesh.h"

// C++
#include <numbers>
#include <cmath>
#include <cstring>
#include <cassert>

// 自作
#include "DirectXCommon.h"

//=================================================================================================//
// 初期化処理

void Mesh::Initialize(DirectXCommon* dxCommon, MeshType meshType) {

	assert(dxCommon);

	dxCommon_ = dxCommon;

	// 形状ごとのメッシュ生成
	switch (meshType) {
	case MeshType::kSphere:

		InitializeSphere();

		break;

	case MeshType::kPlane:

		InitializePlane();

		break;

	case MeshType::kSprite:

		InitializeSprite();

		break;

	case MeshType::kTriangle:

		InitializeTriangle();

		break;

	case MeshType::kRing:

		InitializeRing();

		break;

	case MeshType::kCylinder:

		InitializeCylinder();

		break;
	}
}

//=================================================================================================//
// 初期化処理(頂点データ)

void Mesh::Initialize(DirectXCommon* dxCommon, const std::vector<VertexData>& vertices, const std::vector<uint32_t>& indices) {

	assert(dxCommon);

	dxCommon_ = dxCommon;

	vertexCount_ = static_cast<uint32_t>(vertices.size());

	indexCount_ = static_cast<uint32_t>(indices.size());

	CreateVertexResource();

	CreateIndexResource();

	std::memcpy(vertexData_, vertices.data(), sizeof(VertexData) * vertexCount_);

	// 同じ頂点を共有する三角形は、面ごとの頂点番号だけを転送する。
	std::memcpy(indexData_, indices.data(), sizeof(uint32_t) * indexCount_);
}
//=================================================================================================//
// 描画処理

void Mesh::Draw(uint32_t instanceCount, const D3D12_VERTEX_BUFFER_VIEW* vertices) {

	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	//===========================================//
	// VBV設定
	//===========================================//

	if (!vertices) { vertices = &vertexBufferView_; }
	commandList->IASetVertexBuffers(0, 1, vertices);

	//===========================================//
	// IBV設定
	//===========================================//

	commandList->IASetIndexBuffer(&indexBufferView_);

	//===========================================//
	// 描画
	//===========================================//

	commandList->DrawIndexedInstanced(indexCount_, instanceCount, 0, 0, 0);
}

//=================================================================================================//
// Sphere初期化

void Mesh::InitializeSphere() {

	//===========================================//
	// Vertex数設定
	//===========================================//

	vertexCount_ = (kSphereDivide + 1) * (kSphereDivide + 1);

	//===========================================//
	// Index数設定
	//===========================================//

	indexCount_ = kSphereDivide * kSphereDivide * 6;

	//===========================================//
	// VertexResource生成
	//===========================================//

	CreateVertexResource();

	//===========================================//
	// IndexResource生成
	//===========================================//

	CreateIndexResource();

	//===========================================//
	// Sphere生成
	//===========================================//

	CreateSphere();
}

//=================================================================================================//
// Plane初期化

void Mesh::InitializePlane() {

	//===========================================//
	// Vertex数設定
	//===========================================//

	vertexCount_ = 4;

	//===========================================//
	// Index数設定
	//===========================================//

	indexCount_ = 6;

	//===========================================//
	// VertexResource生成
	//===========================================//

	CreateVertexResource();

	//===========================================//
	// IndexResource生成
	//===========================================//

	CreateIndexResource();

	//===========================================//
	// Plane生成
	//===========================================//

	CreatePlane();
}

//=================================================================================================//
// Sprite初期化

void Mesh::InitializeSprite() {

	//===========================================//
	// Vertex数設定
	//===========================================//

	vertexCount_ = 4;

	//===========================================//
	// Index数設定
	//===========================================//

	indexCount_ = 6;

	//===========================================//
	// VertexResource生成
	//===========================================//

	CreateVertexResource();

	//===========================================//
	// IndexResource生成
	//===========================================//

	CreateIndexResource();

	//===========================================//
	// Sprite生成
	//===========================================//

	CreateSprite();
}

//=================================================================================================//
// Triangle初期化

void Mesh::InitializeTriangle() {

	//===========================================//
	// Vertex数設定
	//===========================================//

	vertexCount_ = 3;

	//===========================================//
	// Index数設定
	//===========================================//

	indexCount_ = 6;

	//===========================================//
	// VertexResource生成
	//===========================================//

	CreateVertexResource();

	//===========================================//
	// IndexResource生成
	//===========================================//

	CreateIndexResource();

	//===========================================//
	// Triangle生成
	//===========================================//

	CreateTriangle();
}

//=================================================================================================//
// Ring初期化

void Mesh::InitializeRing() {

	//===========================================//
	// Vertex数設定
	//===========================================//

	vertexCount_ = kRingDivide * 4;

	//===========================================//
	// Index数設定
	//===========================================//

	indexCount_ = kRingDivide * 6;

	//===========================================//
	// VertexResource生成
	//===========================================//

	CreateVertexResource();

	//===========================================//
	// IndexResource生成
	//===========================================//

	CreateIndexResource();

	//===========================================//
	// Ring生成
	//===========================================//

	CreateRing();
}

//=================================================================================================//
// Cylinder初期化

void Mesh::InitializeCylinder() {

	//===========================================//
	// Vertex数設定
	//===========================================//

	vertexCount_ = kCylinderDivide * 4;

	//===========================================//
	// Index数設定
	//===========================================//

	indexCount_ = kCylinderDivide * 6;

	//===========================================//
	// VertexResource生成
	//===========================================//

	CreateVertexResource();

	//===========================================//
	// IndexResource生成
	//===========================================//

	CreateIndexResource();

	//===========================================//
	// Cylinder生成
	//===========================================//

	CreateCylinder();
}

//=================================================================================================//
// 頂点Resource生成

void Mesh::CreateVertexResource() {

	//===========================================//
	// VertexResource生成
	//===========================================//

	vertexResource_ = ResourceManager::CreateBufferResource(dxCommon_->GetDevice(), sizeof(VertexData) * vertexCount_, "vertexResource");

	//===========================================//
	// VertexBufferView作成
	//===========================================//

	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();

	vertexBufferView_.SizeInBytes = sizeof(VertexData) * vertexCount_;

	vertexBufferView_.StrideInBytes = sizeof(VertexData);

	//===========================================//
	// VertexDataを書き込む
	//===========================================//

	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
}

//=================================================================================================//
// IndexResource生成

void Mesh::CreateIndexResource() {

	//===========================================//
	// IndexResource生成
	//===========================================//

	indexResource_ = ResourceManager::CreateBufferResource(dxCommon_->GetDevice(), sizeof(uint32_t) * indexCount_, "indexResource");

	//===========================================//
	// IndexBufferView作成
	//===========================================//

	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();

	indexBufferView_.SizeInBytes = sizeof(uint32_t) * indexCount_;

	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	//===========================================//
	// IndexDataを書き込む
	//===========================================//

	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
}

//=================================================================================================//
// Sphere生成

void Mesh::CreateSphere() {

	//===========================================//
	// 経度分割1つ分の角度
	//===========================================//

	const float kLonEvery = std::numbers::pi_v<float> *2.0f / float(kSphereDivide);

	//===========================================//
	// 緯度分割1つ分の角度
	//===========================================//

	const float kLatEvery = std::numbers::pi_v<float> / float(kSphereDivide);

	//===========================================//
	// 頂点生成
	//===========================================//

	for (uint32_t latIndex = 0; latIndex <= kSphereDivide; ++latIndex) {

		float lat = -std::numbers::pi_v<float> / 2.0f + kLatEvery * latIndex;

		for (uint32_t lonIndex = 0; lonIndex <= kSphereDivide; ++lonIndex) {

			uint32_t index = latIndex * (kSphereDivide + 1) + lonIndex;

			float lon = lonIndex * kLonEvery;

			// 球面上の頂点位置
			vertexData_[index].position.x = std::cos(lat) * std::cos(lon);

			vertexData_[index].position.y = std::sin(lat);

			vertexData_[index].position.z = std::cos(lat) * std::sin(lon);

			vertexData_[index].position.w = 1.0f;

			// 緯度・経度に対応するUV
			vertexData_[index].texcoord = {
				float(lonIndex) / float(kSphereDivide),
				1.0f - float(latIndex) / float(kSphereDivide)
			};

			// 球の中心から外向きの法線
			vertexData_[index].normal.x = vertexData_[index].position.x;

			vertexData_[index].normal.y = vertexData_[index].position.y;

			vertexData_[index].normal.z = vertexData_[index].position.z;
		}
	}

	//===========================================//
	// Index生成
	//===========================================//

	for (uint32_t latIndex = 0; latIndex < kSphereDivide; ++latIndex) {

		for (uint32_t lonIndex = 0; lonIndex < kSphereDivide; ++lonIndex) {

			uint32_t start = latIndex * (kSphereDivide + 1) + lonIndex;

			uint32_t index = (latIndex * kSphereDivide + lonIndex) * 6;

			indexData_[index + 0] = start;
			indexData_[index + 1] = start + kSphereDivide + 1;
			indexData_[index + 2] = start + 1;
			indexData_[index + 3] = start + 1;
			indexData_[index + 4] = start + kSphereDivide + 1;
			indexData_[index + 5] = start + kSphereDivide + 2;
		}
	}
}

//=================================================================================================//
// Plane生成

void Mesh::CreatePlane() {

	//===========================================//
	// 左上
	//===========================================//

	vertexData_[0].position = { -1.0f,1.0f,0.0f,1.0f };
	vertexData_[0].texcoord = { 0.0f,0.0f };
	vertexData_[0].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 右上
	//===========================================//

	vertexData_[1].position = { 1.0f,1.0f,0.0f,1.0f };
	vertexData_[1].texcoord = { 1.0f,0.0f };
	vertexData_[1].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 左下
	//===========================================//

	vertexData_[2].position = { -1.0f,-1.0f,0.0f,1.0f };
	vertexData_[2].texcoord = { 0.0f,1.0f };
	vertexData_[2].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 右下
	//===========================================//

	vertexData_[3].position = { 1.0f,-1.0f,0.0f,1.0f };
	vertexData_[3].texcoord = { 1.0f,1.0f };
	vertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// Index
	//===========================================//

	indexData_[0] = 0;
	indexData_[1] = 1;
	indexData_[2] = 2;

	indexData_[3] = 1;
	indexData_[4] = 3;
	indexData_[5] = 2;
}

//=================================================================================================//
// Sprite生成

void Mesh::CreateSprite() {

	//===========================================//
	// 左上
	//===========================================//

	vertexData_[0].position = { 0.0f,0.0f,0.0f,1.0f };
	vertexData_[0].texcoord = { 0.0f,0.0f };
	vertexData_[0].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 右上
	//===========================================//

	vertexData_[1].position = { 1.0f,0.0f,0.0f,1.0f };
	vertexData_[1].texcoord = { 1.0f,0.0f };
	vertexData_[1].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 左下
	//===========================================//

	vertexData_[2].position = { 0.0f,1.0f,0.0f,1.0f };
	vertexData_[2].texcoord = { 0.0f,1.0f };
	vertexData_[2].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 右下
	//===========================================//

	vertexData_[3].position = { 1.0f,1.0f,0.0f,1.0f };
	vertexData_[3].texcoord = { 1.0f,1.0f };
	vertexData_[3].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// Index
	//===========================================//

	indexData_[0] = 0;
	indexData_[1] = 1;
	indexData_[2] = 2;

	indexData_[3] = 1;
	indexData_[4] = 3;
	indexData_[5] = 2;
}

//=================================================================================================//
// Triangle生成

void Mesh::CreateTriangle() {

	//===========================================//
	// 上
	//===========================================//

	vertexData_[0].position = { 0.0f,1.0f,0.0f,1.0f };
	vertexData_[0].texcoord = { 0.5f,0.0f };
	vertexData_[0].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 左下
	//===========================================//

	vertexData_[1].position = { -1.0f,-1.0f,0.0f,1.0f };
	vertexData_[1].texcoord = { 0.0f,1.0f };
	vertexData_[1].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// 右下
	//===========================================//

	vertexData_[2].position = { 1.0f,-1.0f,0.0f,1.0f };
	vertexData_[2].texcoord = { 1.0f,1.0f };
	vertexData_[2].normal = { 0.0f,0.0f,-1.0f };

	//===========================================//
	// Index
	//===========================================//

	// 表面
	indexData_[0] = 0;
	indexData_[1] = 1;
	indexData_[2] = 2;

	// 裏面
	indexData_[3] = 0;
	indexData_[4] = 2;
	indexData_[5] = 1;
}

//=================================================================================================//
// Ring生成

void Mesh::CreateRing() {

	//===========================================//
	// 頂点・インデックス生成
	//===========================================//

	for (uint32_t index = 0; index < kRingDivide; ++index) {

		//==============//
		// 区間の計算

		// 角度とUV
		const float sin = std::sin(index * kRingRadianPerDivide);
		const float cos = std::cos(index * kRingRadianPerDivide);
		const float sinNext = std::sin((index + 1) * kRingRadianPerDivide);
		const float cosNext = std::cos((index + 1) * kRingRadianPerDivide);
		const float u = float(index) / float(kRingDivide);
		const float uNext = float(index + 1) / float(kRingDivide);

		// 書き込み位置
		const uint32_t vertexStart = index * 4;
		const uint32_t indexStart = index * 6;

		//==============//
		// 頂点生成

		// 外側
		vertexData_[vertexStart + 0] = {
			{-sin * kOuterRadius, cos * kOuterRadius, 0.0f, 1.0f},
			{u, 0.0f},
			{0.0f, 0.0f, -1.0f}
		};
		vertexData_[vertexStart + 1] = {
			{-sinNext * kOuterRadius, cosNext * kOuterRadius, 0.0f, 1.0f},
			{uNext, 0.0f},
			{0.0f, 0.0f, -1.0f}
		};

		// 内側
		vertexData_[vertexStart + 2] = {
			{-sin * kInnerRadius, cos * kInnerRadius, 0.0f, 1.0f},
			{u, 1.0f},
			{0.0f, 0.0f, -1.0f}
		};
		vertexData_[vertexStart + 3] = {
			{-sinNext * kInnerRadius, cosNext * kInnerRadius, 0.0f, 1.0f},
			{uNext, 1.0f},
			{0.0f, 0.0f, -1.0f}
		};

		//==============//
		// インデックス生成

		// 法線と同じ-Z側を向く三角形2枚
		indexData_[indexStart + 0] = vertexStart + 0;
		indexData_[indexStart + 1] = vertexStart + 2;
		indexData_[indexStart + 2] = vertexStart + 1;
		indexData_[indexStart + 3] = vertexStart + 1;
		indexData_[indexStart + 4] = vertexStart + 2;
		indexData_[indexStart + 5] = vertexStart + 3;
	}
}

//=================================================================================================//
// Cylinder生成

void Mesh::CreateCylinder() {

	//===========================================//
	// 頂点・インデックス生成
	//===========================================//

	for (uint32_t index = 0; index < kCylinderDivide; ++index) {

		//==============//
		// 区間の計算

		// 角度とUV
		const float sin = std::sin(index * kCylinderRadianPerDivide);
		const float cos = std::cos(index * kCylinderRadianPerDivide);
		const float sinNext = std::sin((index + 1) * kCylinderRadianPerDivide);
		const float cosNext = std::cos((index + 1) * kCylinderRadianPerDivide);
		const float u = float(index) / float(kCylinderDivide);
		const float uNext = float(index + 1) / float(kCylinderDivide);

		// 書き込み位置
		const uint32_t vertexStart = index * 4;
		const uint32_t indexStart = index * 6;

		//==============//
		// 頂点生成

		// 上側
		vertexData_[vertexStart + 0] = {
			{-sin * kTopRadius, kHeight, cos * kTopRadius, 1.0f},
			{u, 0.0f},
			{-sin, 0.0f, cos}
		};
		vertexData_[vertexStart + 1] = {
			{-sinNext * kTopRadius, kHeight, cosNext * kTopRadius, 1.0f},
			{uNext, 0.0f},
			{-sinNext, 0.0f, cosNext}
		};

		// 下側
		vertexData_[vertexStart + 2] = {
			{-sin * kBottomRadius, 0.0f, cos * kBottomRadius, 1.0f},
			{u, 1.0f},
			{-sin, 0.0f, cos}
		};
		vertexData_[vertexStart + 3] = {
			{-sinNext * kBottomRadius, 0.0f, cosNext * kBottomRadius, 1.0f},
			{uNext, 1.0f},
			{-sinNext, 0.0f, cosNext}
		};

		//==============//
		// インデックス生成

		// 円柱の外側を向く三角形2枚
		indexData_[indexStart + 0] = vertexStart + 0;
		indexData_[indexStart + 1] = vertexStart + 1;
		indexData_[indexStart + 2] = vertexStart + 2;
		indexData_[indexStart + 3] = vertexStart + 1;
		indexData_[indexStart + 4] = vertexStart + 3;
		indexData_[indexStart + 5] = vertexStart + 2;
	}
}
