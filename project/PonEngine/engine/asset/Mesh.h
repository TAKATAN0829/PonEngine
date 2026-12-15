#pragma once

// DirectX
#include <d3d12.h>

// WRL
#include <wrl.h>

using Microsoft::WRL::ComPtr;

// C++
#include <cstdint>
#include <string>
#include <vector>
#include <numbers>

// 自作
#include "EngineStructs.h"
#include "ResourceManager.h"

class DirectXCommon;

enum class MeshType {
	kSphere,
	kPlane,
	kSprite,
	kTriangle,
	kRing,
	kCylinder,
};

class Mesh {
public:

	//===========================================//
	// 頂点データ
	//===========================================//

	struct VertexData {
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};

public:
	//===========================================//
	// 初期化
	//===========================================//

	void Initialize(DirectXCommon* dxCommon, MeshType meshType);

	//===========================================//
	// 初期化(頂点データ)
	//===========================================//

	void Initialize(DirectXCommon* dxCommon, const std::vector<VertexData>& vertices, const std::vector<uint32_t>& indices);

	//===========================================//
	// 描画処理
	//===========================================//

	ID3D12Resource* GetVertexResource() const { return vertexResource_.Get(); }
	void Draw(uint32_t instanceCount = 1, const D3D12_VERTEX_BUFFER_VIEW* vertices = nullptr);

private:

	//===========================================//
	// Sphere
	//===========================================//

	// 初期化
	void InitializeSphere();
	// 生成
	void CreateSphere();

	//===========================================//
	// Plane
	//===========================================//

	// 初期化
	void InitializePlane();
	// 生成
	void CreatePlane();

	//===========================================//
	// Sprite
	//===========================================//

	// 初期化
	void InitializeSprite();
	// 生成
	void CreateSprite();

	//===========================================//
	// Triangle
	//===========================================//

	// 初期化
	void InitializeTriangle();
	// 生成
	void CreateTriangle();

	//===========================================//
	// Ring
	//===========================================//

	// 初期化
	void InitializeRing();
	// 生成
	void CreateRing();

	//===========================================//
	// Cylinder
	//===========================================//

	// 初期化
	void InitializeCylinder();
	// 生成
	void CreateCylinder();

	//===========================================//
	// 頂点Resource生成
	//===========================================//

	void CreateVertexResource();

	//===========================================//
	// IndexResource生成
	//===========================================//

	void CreateIndexResource();

private:

	//===========================================//
	// Sphere設定
	//===========================================//

	// 分割数
	static const uint32_t kSphereDivide = 16;

	//===========================================//
	// Ring設定
	//===========================================//

	// 分割数
	static const uint32_t kRingDivide = 32;
	// 外円の半径
	const float kOuterRadius = 1.f;
	// 内円の半径
	const float kInnerRadius = 0.2f;
	// radian/分割数
	const float kRingRadianPerDivide = 2.f * std::numbers::pi_v<float> / float(kRingDivide);

	//===========================================//
	// Cylinder設定
	//===========================================//

	// 分割数
	static const uint32_t kCylinderDivide = 32;
	// 上の円の半径
	const float kTopRadius = 1.f;
	// 下の円の半径
	const float kBottomRadius = 1.f;
	// 高さ
	const float kHeight = 3.f;
	// radian/分割数
	const float kCylinderRadianPerDivide = 2.f * std::numbers::pi_v<float> / float(kCylinderDivide);

	//===========================================//
	// DirectXCommon
	//===========================================//

	DirectXCommon* dxCommon_ = nullptr;

	//===========================================//
	// Vertex数
	//===========================================//

	uint32_t vertexCount_ = 0;

	//===========================================//
	// Index数
	//===========================================//

	uint32_t indexCount_ = 0;

	//===========================================//
	// VertexResource
	//===========================================//

	ComPtr<ID3D12Resource> vertexResource_ = nullptr;

	//===========================================//
	// VertexBufferView
	//===========================================//

	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	//===========================================//
	// VertexData
	//===========================================//

	VertexData* vertexData_ = nullptr;

	//===========================================//
	// IndexResource
	//===========================================//

	ComPtr<ID3D12Resource> indexResource_ = nullptr;

	//===========================================//
	// IndexBufferView
	//===========================================//

	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	//===========================================//
	// IndexData
	//===========================================//

	uint32_t* indexData_ = nullptr;

};
