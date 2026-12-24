#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif
#include "Sprite.h"

// C++
#include <cassert>

// 自作
#include "SpritePipeline.h"
#include "Mesh.h"
#include "DirectXCommon.h"
#include "ResourceManager.h"
#include "TextureManager.h"
#include "WinApp.h"

//=================================================================================================//
// 初期化処理

void Sprite::Initialize (SpritePipeline* spritePipeline, const std::string& textureFilePath) {

	assert (spritePipeline);

	spritePipeline_ = spritePipeline;

	DirectXCommon* dxCommon = spritePipeline_->GetDxCommon ();

	//===========================================//
	// Material生成
	//===========================================//

	material_ = std::make_unique<Material>();

	material_->Initialize (dxCommon, spritePipeline_->GetSrvManager ());

	material_->SetEnableLighting (false);

	//===========================================//
	// 座標変換行列データ作成
	//===========================================//

	CreateTransformationMatrixData ();

	//===========================================//
	// Texture読み込み
	//===========================================//

	SetTexture (textureFilePath);
}

//=================================================================================================//
// 更新処理

void Sprite::Update () {

	//===========================================//
	// UVTransform反映
	//===========================================//

	material_->SetUVTransform (MakeUVTransform ());

	//===========================================//
	// ProjectionMatrix作成
	//===========================================//

	Matrix4x4 projectionMatrix = MathUtility::MakeOrthographicMatrix (
		0.f,
		0.f,
		static_cast<float>(WinApp::kClientWidth),
		static_cast<float>(WinApp::kClientHeight),
		0.f,
		100.f);

	//===========================================//
	// WVP作成
	//===========================================//

	Matrix4x4 worldMatrix = MakeWorldMatrix ();

	transformationMatrixData_->WVP = MathUtility::Multiply (worldMatrix, projectionMatrix);

	transformationMatrixData_->World = worldMatrix;
}

//=================================================================================================//
// 描画処理

void Sprite::Draw () {

	ID3D12GraphicsCommandList* commandList = spritePipeline_->GetDxCommon ()->GetCommandList ();

	//===========================================//
	// Material設定
	//===========================================//

	material_->Bind ();

	//===========================================//
	// 座標変換行列設定
	//===========================================//

	commandList->SetGraphicsRootConstantBufferView (1, transformationMatrixResource_->GetGPUVirtualAddress ());

	//===========================================//
	// Mesh描画
	//===========================================//

	spritePipeline_->GetMesh ()->Draw ();
}

//=================================================================================================//
// 終了処理

void Sprite::Finalize () {

	material_.reset();
}

//=================================================================================================//
// Texture設定

void Sprite::SetTexture (const std::string& filePath) {

	textureFilePath_ = filePath;

	material_->SetTextureIndex (TextureManager::GetInstance ()->Load (textureFilePath_));

	AdjustTextureSize ();
}

//=================================================================================================//
// テクスチャサイズをイメージに合わせる

void Sprite::AdjustTextureSize () {

	const DirectX::TexMetadata& metadata = TextureManager::GetInstance ()->GetMetaData (textureFilePath_);

	textureImageSize_.x = static_cast<float>(metadata.width);
	textureImageSize_.y = static_cast<float>(metadata.height);

	textureLeftTop_ = { 0.f,0.f };

	textureSize_ = textureImageSize_;

	size_ = textureImageSize_;
}

//=================================================================================================//
// WorldMatrix作成

Matrix4x4 Sprite::MakeWorldMatrix () const {

	Matrix4x4 anchorMatrix = MathUtility::MakeTranslateMatrix ({ -anchorPoint_.x,-anchorPoint_.y,0.f });

	Matrix4x4 affineMatrix = MathUtility::MakeAffineMatrix (
		{ size_.x,size_.y,1.f },
		Vector3{ 0.f,0.f,rotation_ },
		{ position_.x,position_.y,0.f });

	return MathUtility::Multiply (anchorMatrix, affineMatrix);
}

//=================================================================================================//
// UVTransform作成

Matrix4x4 Sprite::MakeUVTransform () const {

	// 切り出し範囲の正規化
	Vector3 scale = {
		textureSize_.x / textureImageSize_.x,
		textureSize_.y / textureImageSize_.y,
		1.f };

	Vector3 translate = {
		textureLeftTop_.x / textureImageSize_.x,
		textureLeftTop_.y / textureImageSize_.y,
		0.f };

	// UVの左右・上下反転
	if (isFlipX_) {

		translate.x += scale.x;
		scale.x = -scale.x;
	}

	if (isFlipY_) {

		translate.y += scale.y;
		scale.y = -scale.y;
	}

	return MathUtility::Multiply (MathUtility::MakeScaleMatrix (scale), MathUtility::MakeTranslateMatrix (translate));
}

//=================================================================================================//
// 座標変換行列データ作成

void Sprite::CreateTransformationMatrixData () {

	transformationMatrixResource_ = ResourceManager::CreateBufferResource (spritePipeline_->GetDxCommon ()->GetDevice (), sizeof (TransformationMatrix), "spriteTransformationMatrixResource");

	transformationMatrixResource_->Map (0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));

	transformationMatrixData_->WVP = MathUtility::MakeIdentity4x4 ();

	transformationMatrixData_->World = MathUtility::MakeIdentity4x4 ();
}

//=================================================================================================//
// スプライトの表示設定

void Sprite::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("Sprite")) {
		ImGui::PushID(this);
		ImGui::SliderFloat2("Position", &position_.x, 0.f, static_cast<float>(WinApp::kClientWidth));
		ImGui::SliderAngle("Rotation", &rotation_);
		ImGui::SliderFloat2("Size", &size_.x, 0.f, 512.f);
		ImGui::PopID();
	}
	ImGui::End();
#endif
}
