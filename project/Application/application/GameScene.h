#pragma once

#include <memory>

// 自作
#include "IScene.h"
#include "ModelCollection.h"
#include "GameObjectManager.h"
#include "EngineStructs.h"
#include "Camera.h"
#include "Particle.h"
#include "GPUParticle.h"
#include "Object3dPipeline.h"
#include "Sprite.h"
#include "SpritePipeline.h"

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
	// モデル一覧より先にコンポーネントを解放する。
	GameObjectManager gameObjectManager_;

	//===========================================//
	// Camera
	//===========================================//

	std::unique_ptr<Camera> camera_;
	TransformData cameraTransform_;

	//===========================================//
	// Object3dPipeline
	//===========================================//

	TimeManager* timeManager_ = nullptr;
	Matrix4x4* projectionInverse_ = nullptr;
	Object3dPipeline* object3dPipeline_;

	//===========================================//
	// モデル
	//===========================================//

	//==================//
	// メインモデル

	ModelId playerId_;

	//===========================================//
	// Particle
	//===========================================//

	std::unique_ptr<Particle> particle_;
	std::unique_ptr<GPUParticle> gpuParticle_;
	Matrix4x4 particleViewProjection_{}, particleCamera_{};

	//===========================================//
	// Sprite
	//===========================================//
	SpritePipeline* spritePipeline_;
	std::unique_ptr<Sprite> sprite_;

	//===========================================//
	// 平行光源
	//===========================================//

	DirectionalLight directionalLight_{};

	//===========================================//
	// 点光源
	//===========================================//

	PointLight pointLight_;

	//===========================================//
	// スポットライト
	//===========================================//

	SpotLight spotLight_;
};
