#pragma once
#include "IScene.h"

class TitleScene : public IScene {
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

	// タイトルは編集対象のモデルを持たない。
	ModelCollection* GetModelCollection() override { return nullptr; }

private:
	SceneManager* sceneManager_;
};
