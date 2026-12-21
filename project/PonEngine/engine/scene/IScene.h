#pragma once

// 自作
#include "Input.h"
#include "EngineStructs.h"

class ModelCollection;
class SceneManager;
class TimeManager;
class Object3dPipeline;
class SpritePipeline;
class ParticleRenderer;

//=================================================================================================//
// シーンに渡す共通機能

struct SceneContext {
	Matrix4x4* projectionInverse = nullptr;

	// 遷移要求を渡す先。各シーンは所有しない。
	SceneManager* sceneManager;
	TimeManager* timeManager = nullptr;

	Object3dPipeline* object3dPipeline = nullptr;

	SpritePipeline* spritePipeline = nullptr;

	ParticleRenderer* particleRenderer = nullptr;
};

//=================================================================================================//
// シーン基底クラス

class IScene {
public:

	virtual ~IScene() = default;

	//===========================================//
	// 初期化処理
	//===========================================//

	virtual void Initialize(const SceneContext& context) = 0;

	//===========================================//
	// 更新処理
	//===========================================//

	virtual void Update(Input* input, bool isPlaying, const Matrix4x4* viewProjectionMatrix, const Matrix4x4* cameraMatrix) = 0;

	//===========================================//
	// 描画処理
	//===========================================//

	virtual void Draw() = 0;

	//===========================================//
	// 終了処理
	//===========================================//

	virtual void Finalize() = 0;

	//===========================================//
	// モデル一覧の取得
	//===========================================//

	virtual ModelCollection* GetModelCollection() = 0;
};
