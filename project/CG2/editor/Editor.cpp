#include "Editor.h"
#include "panels/HierarchyPanel.h"
#include "panels/InspectorPanel.h"
#include "ModelCollection.h"
#include "SceneFile.h"

#include <cstring>
#include <WinApp.h>

#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif

//=================================================================================================//
// 初期化処理

void Editor::Initialize() {
	modelCollection_ = nullptr;
	selection_.Clear();
	fileStatus_.clear();
	strcpy_s(fileName_, sizeof(fileName_), "scene.txt");

	//===========================================//
	// Editor用編集カメラ初期化
	//===========================================//

	debugCamera_.Initialize(WinApp::kClientWidth, WinApp::kClientHeight);

	//===========================================//
	// 再生状態初期化
	//===========================================//

	isPlaying_ = false;
}

//=================================================================================================//
// 更新処理

void Editor::Update(Input* input) {

	if (!isPlaying_) {

		//===========================================//
		// Editor用カメラ更新
		//===========================================//

		debugCamera_.Update(input);
	}
}


//=================================================================================================//
// 描画処理

void Editor::Draw(ModelCollection* models) {

	//===========================================//
	// 対象の変更確認
	//===========================================//

	if (modelCollection_ != models) {
		selection_.Clear();
		fileStatus_.clear();
		modelCollection_ = models;
	}

#ifdef USE_IMGUI

	//===========================================//
	// 再生・停止
	//===========================================//

	if (ImGui::Begin("Playback")) {
		if (isPlaying_) {
			if (ImGui::Button("Stop")) {
				isPlaying_ = false;
			}
		} else {
			if (ImGui::Button("Play")) {
				isPlaying_ = true;
			}
		}
	}

	ImGui::End();

	//===========================================//
	// 保存・読み込み
	//===========================================//

	if (ImGui::Begin("Scene")) {
		ImGui::InputText("File Name", fileName_, sizeof(fileName_));

		// ModelCollectionがないときだけ保存を無効にする
		ImGui::BeginDisabled(models == nullptr);

		// シーンを保存する処理
		if (ImGui::Button("Save Scene")) {
			if (models != nullptr) {
				SceneFile sceneFile;
				std::string error;
				sceneFile.Save(fileName_, "GameScene", *models, error);

				if (error.empty()) {
					fileStatus_ = "Saved.";
				} else {
					fileStatus_ = error;
				}
			}
		}

		ImGui::EndDisabled();

		// ModelCollectionがないときは読み込みを無効にする
		ImGui::BeginDisabled(models == nullptr);

		// シーンを読み込む処理
		if (ImGui::Button("Load Scene")) {
			if (models != nullptr) {
				SceneFile sceneFile;
				std::string error;
				sceneFile.Load(fileName_, "GameScene", *models, error);

				if (error.empty()) {
					fileStatus_ = "Loaded.";
				} else {
					fileStatus_ = error;
				}
			}
		}

		ImGui::EndDisabled();

		// 保存・読み込みの結果を画面に表示
		ImGui::TextWrapped("%s", fileStatus_.c_str());
	}
	ImGui::End();

#endif

	//===========================================//
	// モデル一覧
	//===========================================//

	HierarchyPanel::Draw(models, selection_);

	//===========================================//
	// 選択モデルの編集
	//===========================================//

	// 選択対象の取得
	ModelInstance* selected = nullptr;
	if (models != nullptr) {
		selected = models->FindModel(selection_.Get());
	}

	if (selected == nullptr) {
		selection_.Clear();
	}

	// 選択したモデルを編集
	InspectorPanel::Draw(selected);
}
