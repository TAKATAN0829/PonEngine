#pragma once

#include "Component.h"
#include "ModelCollection.h"

// Object3dはModelCollectionが所有する。配列の再確保に備えてIDで参照する。
class MeshRenderer final : public Component {
public:
	MeshRenderer(ModelCollection& models, std::string modelFile, std::string textureFile = {});

	void Initialize() override;
	void Draw() override;
	void Finalize() override;
	ModelId GetModelId() const { return modelId_; }

private:
	ModelCollection& models_;
	std::string modelFile_;
	std::string textureFile_;
	ModelId modelId_ = 0;
};
