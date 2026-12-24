#pragma once
#ifdef USE_IMGUI
#include "Animator.h"
#include "GameObject.h"
#include "MeshRenderer.h"
#include "imgui/imgui.h"

// このゲーム専用のモデルとアニメーションの組み合わせを扱う。
class PlayerModelInspector final : public Component {
public:
	explicit PlayerModelInspector(ModelCollection& models) : models_(models) {}

	void DrawImGui() override {
		// 所有モデルの確認
		auto* mesh = GetGameObject().GetComponent<MeshRenderer>();
		if (!mesh) {
			return;
		}
		auto* model = models_.FindModel(mesh->GetModelId());
		if (!model || model->owner != gameObject_) {
			return;
		}

		// モデルの選択
		if (ImGui::BeginCombo("Model Asset", model->data.modelFile.c_str())) {
			for (const char* file : { "human/walk.gltf", "human/sneakWalk.gltf", "plane.gltf", "axis.obj" }) {
				if (ImGui::Selectable(file, model->data.modelFile == file)) {
					ChangeModel(mesh->GetModelId(), file);
				}
			}
			ImGui::EndCombo();
		}
	}

private:
	void ChangeModel(ModelId id, const std::string& file) {
		// テクスチャとアニメーションの選択
		std::string textureFile;
		std::string animationFile = file;
		if (file == "plane.gltf") {
			textureFile = "resources/uvChecker.png";
			animationFile = "plane-motion.gltf";
		}
		models_.SetModelFiles(id, file, textureFile);

		// アニメーションの切り替え
		if (auto* animator = GetGameObject().GetComponent<Animator>()) {
			if (file == "axis.obj") {
				animator->Stop();
			} else {
				animator->Play(LoadAnimationFile("resources", animationFile));
			}
		}
	}

	ModelCollection& models_;
};
#endif
