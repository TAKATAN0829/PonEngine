#include "Object3d.h"
#include "Animator.h"

// C++
#include <cassert>
#include <cmath>
#include <numbers>

// 自作
#include "Object3dPipeline.h"
#include "DirectXCommon.h"
#include "ResourceManager.h"
#include "TextureManager.h"


//=================================================================================================//
// 初期化処理

void Object3d::Initialize (Object3dPipeline* object3dPipeline) {

	assert (object3dPipeline);

	object3dPipeline_ = object3dPipeline;

	//===========================================//
	// 個体ごとのマテリアル初期化
	//===========================================//

	material_.Initialize(object3dPipeline_->GetDxCommon(), object3dPipeline_->GetSrvManager());

	CreateTransformationMatrixData ();

	CreateDirectionalLightData ();

	CreatePointLightData ();

	CreateSpotLightData ();
}


//=================================================================================================//
// 座標変換行列データ作成

void Object3d::CreateTransformationMatrixData () {

	wvpResource_ = ResourceManager::CreateBufferResource (object3dPipeline_->GetDxCommon ()->GetDevice (), sizeof (TransformationMatrix), "wvpResource");

	wvpResource_->Map (0, nullptr, reinterpret_cast<void**> (&wvpData_));

	wvpData_->WVP = MathUtility::MakeIdentity4x4 ();

	wvpData_->World = MathUtility::MakeIdentity4x4 ();

	wvpData_->WorldInverseTranspose = MathUtility::MakeIdentity4x4 ();
}


//=================================================================================================//
// 平行光源データ作成

void Object3d::CreateDirectionalLightData () {

	directionalLightResource_ = ResourceManager::CreateBufferResource (object3dPipeline_->GetDxCommon ()->GetDevice (), sizeof (DirectionalLight), "directionalLightResource");

	directionalLightResource_->Map (0, nullptr, reinterpret_cast<void**> (&directionalLightData_));

	directionalLightData_->color = { 1.0f,1.0f,1.0f,1.0f };

	directionalLightData_->direction = { 0.0f,-1.0f,0.0f };

	directionalLightData_->intensity = 1.0f;
}


//=================================================================================================//
// 点光源データ作成

void Object3d::CreatePointLightData () {

	pointLightResource_ = ResourceManager::CreateBufferResource (object3dPipeline_->GetDxCommon ()->GetDevice (), sizeof (PointLight), "pointLightResource");

	pointLightResource_->Map (0, nullptr, reinterpret_cast<void**> (&pointLightData_));

	pointLightData_->color = { 1.0f,1.0f,1.0f,1.0f };

	pointLightData_->position = { 0.0f,2.0f,0.0f };

	pointLightData_->intensity = 1.0f;

	pointLightData_->radius = 10.0f;

	pointLightData_->decay = 1.0f;
}


//=================================================================================================//
// スポットライトデータ作成

void Object3d::CreateSpotLightData () {

	spotLightResource_ = ResourceManager::CreateBufferResource (object3dPipeline_->GetDxCommon ()->GetDevice (), sizeof (SpotLight), "spotLightResource");

	spotLightResource_->Map (0, nullptr, reinterpret_cast<void**> (&spotLightData_));

	spotLightData_->color = { 1.0f,1.0f,1.0f,1.0f };

	spotLightData_->position = { 2.0f,1.25f,0.0f };

	spotLightData_->distance = 7.0f;

	spotLightData_->direction = MathUtility::Normalize(Vector3{ -1.0f,-1.0f,0.0f });

	spotLightData_->intensity = 4.0f;

	spotLightData_->decay = 2.0f;

	spotLightData_->cosAngle = std::cos (std::numbers::pi_v<float> / 3.0f);

	spotLightData_->cosFalloffStart = 1.0f;
}


//=================================================================================================//
// 更新処理

void Object3d::Update (const Matrix4x4& viewProjectionMatrix, const Animator* animator) {

	transform_.UpdateMatrix ();

	Matrix4x4 worldMatrix = transform_.GetWorldMatrix ();

	//===========================================//
	// 骨格の更新
	//===========================================//

	if (animator) {
		animator->ApplyAnimation(skeleton_);
	} else {
		for (Joint& joint : skeleton_.joints) {
			joint.transform = joint.initialTransform;
		}
	}
	UpdateSkeleton(skeleton_);
	if (model_->HasBones()) { skinCluster_->Update(skeleton_); }

	// 通常モデルだけルート姿勢を合成する。ボーン付きモデルでは二重適用を避ける。
	if (useRootNodeMatrix_ && !model_->HasBones()) {
		const Joint& root = skeleton_.joints[skeleton_.root];
		worldMatrix = MathUtility::Multiply(root.skeletonSpaceMatrix, worldMatrix);
	}

	// 座標変換行列の転送
	Matrix4x4 worldViewProjectionMatrix = MathUtility::Multiply (worldMatrix, viewProjectionMatrix);

	wvpData_->WVP = worldViewProjectionMatrix;

	wvpData_->World = worldMatrix;

	wvpData_->WorldInverseTranspose = MathUtility::Transpose (MathUtility::Inverse (worldMatrix));
}


//=================================================================================================//
// 描画処理

void Object3d::Draw () {

	//===========================================//
	// スキニング結果の取得
	//===========================================//

	const D3D12_VERTEX_BUFFER_VIEW* vertices = nullptr;
	if (skinCluster_) {
		object3dPipeline_->BindSkinningCompute();
		skinCluster_->Dispatch(object3dPipeline_->GetDxCommon()->GetCommandList());
		vertices = &skinCluster_->GetOutputView();
	}

	// BlendMode設定
	object3dPipeline_->SetBlendMode(blendMode_);

	ID3D12GraphicsCommandList* commandList = object3dPipeline_->GetDxCommon ()->GetCommandList ();

	//===========================================//
	// WVP設定
	//===========================================//

	commandList->SetGraphicsRootConstantBufferView (1, wvpResource_->GetGPUVirtualAddress ());

	//===========================================//
	// ライト設定
	//===========================================//

	commandList->SetGraphicsRootConstantBufferView (3, directionalLightResource_->GetGPUVirtualAddress ());

	commandList->SetGraphicsRootConstantBufferView (5, pointLightResource_->GetGPUVirtualAddress ());

	commandList->SetGraphicsRootConstantBufferView (6, spotLightResource_->GetGPUVirtualAddress ());

	//===========================================//
	// Model描画
	//===========================================//

	model_->Draw(material_, vertices);
}


//=================================================================================================//
// Model設定

void Object3d::SetModel(Model* model) {
	assert(model != nullptr);
	model_ = model;
	skeleton_ = CreateSkeleton(model_->GetRootNode());
	skinCluster_.reset();
	if (model_->HasBones()) {
		skinCluster_ = std::make_unique<SkinCluster>();
		skinCluster_->Initialize(object3dPipeline_->GetDxCommon()->GetDevice(), object3dPipeline_->GetSrvManager(), skeleton_, *model_);
	}

	// ファイル由来のテクスチャ番号を、個体のマテリアルへ設定する。
	material_.SetTextureIndex(model_->GetTextureIndex());
}

//=================================================================================================//
// マテリアル取得

const Material& Object3d::GetMaterial() const {
	return material_;
}

//=================================================================================================//
// 光沢度設定

void Object3d::SetShininess(float shininess) {
	material_.SetShininess(shininess);
}

//=================================================================================================//
// Transform設定

void Object3d::SetTransform (const TransformData& transform) {

	transform_.local_ = transform;
}


//=================================================================================================//
// Transform取得

TransformData Object3d::GetTransform () {

	return transform_.local_;
}


//=================================================================================================//
// 色設定

void Object3d::SetColor (const Vector4& color) {

	material_.SetColor (color);
}


//=================================================================================================//
// Lighting設定

void Object3d::SetEnableLighting (bool enableLighting) {

	material_.SetEnableLighting (enableLighting);
}


//=================================================================================================//
// UVTransform設定

void Object3d::SetUVTransform (const Matrix4x4& uvTransform) {

	material_.SetUVTransform (uvTransform);
}


//=================================================================================================//
// DirectionalLight設定

void Object3d::SetDirectionalLight (const Vector4& color, const Vector3& direction, float intensity) {

	directionalLightData_->color = color;

	directionalLightData_->direction = MathUtility::Normalize (direction);

	directionalLightData_->intensity = intensity;
}


//=================================================================================================//
// Texture番号設定

void Object3d::SetTextureIndex (uint32_t textureIndex) {

	material_.SetTextureIndex (textureIndex);
}


//=================================================================================================//
// Transformアドレス取得

Transform* Object3d::GetTransformAddress () {

	return &transform_;
}


//=================================================================================================//
// 親設定

void Object3d::SetParent (Transform* parent) {

	transform_.SetParent (parent);
}


//=================================================================================================//
// Texture設定

void Object3d::SetTexture (const std::string& filePath) {

	uint32_t textureIndex = TextureManager::GetInstance ()->Load (filePath);

	SetTextureIndex (textureIndex);
}


//=================================================================================================//
// BlendMode設定

void Object3d::SetBlendMode (BlendMode blendMode) {

	blendMode_ = blendMode;
}


//=================================================================================================//
// BlendMode取得

BlendMode Object3d::GetBlendMode () const {

	return blendMode_;
}
