#pragma once

// 自作
#include "IScene.h"
#include "ModelCollection.h"
#include "ModelRenderer.h"
#include "EngineStructs.h"
#include "Camera.h"
#include "Particle.h"
#include "Object3dPipeline.h"
#include "Sprite.h"
#include "SpriteCommon.h"

class GameScene : public IScene {

public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(const SceneContext& context) override;

	//===========================================//
	// 更新処理
	//===========================================//

	void Update(Input* input, bool isPlaying, const Matrix4x4* viewProjectionMatrix, const Matrix4x4* cameraMatrix) override;

	//===========================================//
	// 描画処理
	//===========================================//

	void Draw() override;

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize() override;

	//===========================================//
	// Camera更新
	//===========================================//

	void UpdateCamera();

	//===========================================//
	// Object更新
	//===========================================//

	void UpdateObject(const Matrix4x4& viewProjectionMatrix, const Matrix4x4& cameraMatrix);

	//===========================================//
	// モデル一覧の取得
	//===========================================//

	ModelCollection* GetModelCollection()override { return &modelCollection_; }

private:

	//===========================================//
	// モデル一覧
	//===========================================//

	ModelCollection modelCollection_;

	//===========================================//
	// モデル描画
	//===========================================//

	ModelRenderer modelRenderer_;

	//===========================================//
	// Camera
	//===========================================//

	Camera* camera_;
	TransformData cameraTransform_;

	//===========================================//
	// Object3dPipeline
	//===========================================//

	Object3dPipeline* object3dPipeline_;

	//===========================================//
	// モデル
	//===========================================//

	//==================//
	// メインモデル

	ModelId playerId_;
	int modelIndex_; // モデルを切り替えるための番号

	//==================//
	// サブモデル

	ModelId subModelId_;

	//===========================================//
	// Particle
	//===========================================//

	Particle* particle_;
	Vector4 color_;
	BlendMode particleBlendMode_;
	bool useBillboard_;
	bool useAccelerationField_;

	//===========================================//
	// Sprite
	//===========================================//

	SpriteCommon* spriteCommon_;
	Sprite* sprite_;
	Vector2 spritePosition_;
	float spriteRotation_;
	Vector2 spriteSize_;

	//===========================================//
	// 平行光源
	//===========================================//

	Vector4 lightColor_;
	Vector3 lightDirection_;
	float lightIntensity_;

	//===========================================//
	// 点光源
	//===========================================//

	PointLight pointLight_;

	//===========================================//
	// スポットライト
	//===========================================//

	SpotLight spotLight_;
};
