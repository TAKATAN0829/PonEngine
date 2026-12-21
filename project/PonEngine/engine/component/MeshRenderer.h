#pragma once

#include "Component.h"
#include "ModelCollection.h"

// Object3dはModelCollectionが所有する。配列の再確保に備えてIDで参照する。
class MeshRenderer final : public Component {
public:
	MeshRenderer(ModelCollection& models, std::string modelFile, std::string textureFile = {});

	//===========================================//
	// モデル登録
	//===========================================//

	void Initialize() override;

	//===========================================//
	// 描画処理
	//===========================================//

#ifdef USE_IMGUI
	void DrawImGui() override;
#endif

	void Draw() override;

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize() override;

	//===========================================//
	// モデルIDの取得
	//===========================================//

	ModelId GetModelId() const { return modelId_; }

private:
	// シーンが所有するモデル一覧と登録情報
	ModelCollection& models_;
	std::string modelFile_;
	std::string textureFile_;
	ModelId modelId_ = 0;
};
