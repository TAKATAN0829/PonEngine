#include "TitleScene.h"
#include "SceneManager.h"
#include <cassert>
#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif

//=================================================================================================//
// 初期化処理

void TitleScene::Initialize(const SceneContext& context) {
	sceneManager_ = context.sceneManager;
	assert(sceneManager_ != nullptr);
}

//=================================================================================================//
// 更新処理

void TitleScene::Update(Input* input, bool isPlaying,
	const Matrix4x4* viewProjectionMatrix, const Matrix4x4* cameraMatrix) {

	// Editorの停止中はゲームの遷移操作も停止する。
	if (isPlaying && input != nullptr && input->IsTriggerKey(DIK_RETURN)) {
		sceneManager_->ChangeScene("GAMEPLAY");
	}

#ifdef USE_IMGUI
	if (ImGui::Begin("Title")) {
		ImGui::TextUnformatted("PonEngine");
		ImGui::TextUnformatted("Press Enter to start.");
		if (!isPlaying) {
			ImGui::TextUnformatted("Press Play in Playback first.");
		}

		// 開始ボタン
		ImGui::BeginDisabled(!isPlaying);
		if (ImGui::Button("Start")) {
			sceneManager_->ChangeScene("GAMEPLAY");
		}
		ImGui::EndDisabled();
	}
	ImGui::End();
#endif
}

//=================================================================================================//
// 描画処理

void TitleScene::Draw() {
	// タイトルの表示はImGuiへ登録済み。モデルの描画は行わない。
}

//=================================================================================================//
// 終了処理

void TitleScene::Finalize() {
	sceneManager_ = nullptr;
}
