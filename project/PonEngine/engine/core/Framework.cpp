#include "Framework.h"
#include <cmath>

#ifdef USE_IMGUI
#include "imgui/imgui.h"

namespace {

//=================================================================================================//
// ポストエフェクトの設定画面

void DrawPostEffectSettings(PostEffectSettings& settings) {
	if (ImGui::Begin("Post Effect")) {
		//==============//
		// 通常表示と色調

		if (ImGui::Button("Normal")) {
			settings.type = PostEffectType::None;
		}
		ImGui::SameLine();
		if (ImGui::Button("Grayscale")) {
			settings.type = PostEffectType::Grayscale;
			settings.tintColor = { 1.0f, 1.0f, 1.0f };
		}
		ImGui::SameLine();
		if (ImGui::Button("Sepia")) {
			settings.type = PostEffectType::Grayscale;
			settings.tintColor = { 1.0f, 74.0f / 107.0f, 43.0f / 107.0f };
		}
		if (ImGui::ColorEdit3("Tint", settings.tintColor.data())) {
			settings.type = PostEffectType::Grayscale;
		}

		//==============//
		// 周辺減光と平滑化

		if (ImGui::Button("Vignette")) {
			settings.type = PostEffectType::Vignette;
		}
		ImGui::SameLine();
		if (ImGui::Button("Box Filter")) {
			settings.type = PostEffectType::BoxFilter;
		}
		if (ImGui::Button("Gaussian Filter")) {
			settings.type = PostEffectType::GaussianFilter;
		}

		//==============//
		// 輪郭検出

		if (ImGui::Button("Luminance Outline")) {
			settings.type = PostEffectType::LuminanceOutline;
		}
		ImGui::SameLine();
		if (ImGui::Button("Depth Outline")) {
			settings.type = PostEffectType::DepthOutline;
		}

		//==============//
		// 放射ぼかし・ディゾルブ・ノイズ

		if (ImGui::Button("Radial Blur")) {
			settings.type = PostEffectType::RadialBlur;
		}
		ImGui::SameLine();
		if (ImGui::Button("Dissolve")) {
			settings.type = PostEffectType::Dissolve;
		}
		ImGui::SameLine();
		if (ImGui::Button("Random")) {
			settings.type = PostEffectType::Random;
		}

		//=======================================//
		// エフェクト別の調整
		//=======================================//

		if (settings.type == PostEffectType::RadialBlur) {
			ImGui::SliderFloat2("Center", settings.radial.center, 0, 1);
			ImGui::SliderFloat("Blur width", &settings.radial.width, 0, 0.05f);
			ImGui::SliderInt("Samples", &settings.radial.samples, 1, 32);
		} else if (settings.type == PostEffectType::Dissolve) {
			// マスク画像の選択
			ImGui::RadioButton("noise0 (Cloud)", &settings.maskIndex, 0);
			ImGui::SameLine();
			ImGui::RadioButton("noise1 (Checker)", &settings.maskIndex, 1);

			// しきい値と境界色の設定
			ImGui::Checkbox("Animate threshold", &settings.isDissolveAnimated);
			if (ImGui::SliderFloat("Threshold", &settings.dissolve.threshold, 0, 1)) {
				settings.isDissolveAnimated = false;
			}
			ImGui::SliderFloat("Edge width", &settings.dissolve.edgeWidth, 0.001f, 0.2f);
			ImGui::ColorEdit3("Edge color", settings.dissolve.edgeColor);
		} else if (settings.type == PostEffectType::Random) {
			ImGui::Checkbox("Animate noise", &settings.isNoiseAnimated);
			ImGui::SliderFloat("Noise amount", &settings.noise.amount, 0, 1);
		} else if (settings.type == PostEffectType::LuminanceOutline || settings.type == PostEffectType::DepthOutline) {
			// 輪郭の表示方法と強さ
			ImGui::Checkbox("Edges only", &settings.isEdgesOnly);
			if (settings.type == PostEffectType::DepthOutline) {
				ImGui::SliderFloat("Strength", &settings.depthStrength, 0.0f, 5.0f);
			} else {
				ImGui::SliderFloat("Strength", &settings.luminanceStrength, 0.0f, 20.0f);
			}
		}
		if (settings.type == PostEffectType::Vignette) {
			ImGui::SliderFloat("Scale", &settings.vignetteScale, 0.0f, 64.0f);
			ImGui::SliderFloat("Power", &settings.vignettePower, 0.01f, 4.0f);
		} else if (settings.type == PostEffectType::BoxFilter || settings.type == PostEffectType::GaussianFilter) {
			if (settings.type == PostEffectType::GaussianFilter) {
				ImGui::SliderFloat("Sigma", &settings.gaussianSigma, 0.1f, 5.0f);
			}

			// フィルターの参照範囲
			ImGui::RadioButton("3x3", &settings.filterRadius, 1);
			ImGui::SameLine();
			ImGui::RadioButton("5x5", &settings.filterRadius, 2);
			ImGui::SameLine();
			ImGui::RadioButton("7x7", &settings.filterRadius, 3);
		}
	}
	ImGui::End();
}
}
#endif

//=================================================================================================//
// 実行処理

void Framework::Run() {

	Initialize();
	timeManager_.Initialize();

	while (true) {
		Update();

		if (IsEndRequest()) {
			break;
		}

		Draw();
	}

	Finalize();
}

//=================================================================================================//
// 初期化処理

void Framework::Initialize() {
	sceneFactory_ = nullptr;
	//===========================================//
	// Engine初期化
	//===========================================//

	engine_.Initialize();

	//===========================================//
	// SceneManager初期化
	//===========================================//

	SceneContext context = engine_.GetSceneContext();
	context.timeManager = &timeManager_;
	sceneManager_.Initialize(context);

	//===========================================//
	// ImGuiSystem初期化
	//===========================================//

	imGuiSystem_.Initialize(engine_.GetWindow(), engine_.GetDirectXCommon(), engine_.GetSrvManager());


}

//=================================================================================================//
// 更新処理

void Framework::Update() {
	//===========================================//
	// Engine更新
	//===========================================//

	engine_.Update();
	timeManager_.Update();
	auto& effect = engine_.GetPostEffectSettings();
	if (effect.type == PostEffectType::Random && effect.isNoiseAnimated) {
		effect.noise.time += timeManager_.GetDeltaTime();
	}
	if (effect.type == PostEffectType::Dissolve && effect.isDissolveAnimated) {
		effect.dissolve.threshold = 0.5f + 0.5f * std::sin(static_cast<float>(timeManager_.GetTotalTime()));
	}
	if (IsEndRequest()) {
		return;
	}

	//===========================================//
	// ImGui開始
	//===========================================//

	imGuiSystem_.Begin();
#ifdef USE_IMGUI
	DrawPostEffectSettings(engine_.GetPostEffectSettings());
#endif

	//===========================================//
	// シーン更新
	//===========================================//

	sceneManager_.Update(engine_.GetInput(), true, nullptr, nullptr);
}

//=================================================================================================//
// 描画処理

void Framework::Draw() {
	//===========================================//
	// ImGui受付終了
	//===========================================//

	imGuiSystem_.End();
	engine_.PreDraw();

	//===========================================//
	// シーン描画
	//===========================================//

	sceneManager_.Draw();
	engine_.CopySceneToBackBuffer();

	//===========================================//
	// ImGui描画
	//===========================================//

	imGuiSystem_.Draw();
	engine_.PostDraw();
}

//=================================================================================================//
// 終了処理

void Framework::Finalize() {
	//===========================================//
	// SceneManager終了
	//===========================================//

	sceneManager_.Finalize();

	//===========================================//
	// シーンファクトリー解放
	//===========================================//

	sceneFactory_.reset();


	//===========================================//
	// ImGuiSystem終了
	//===========================================//

	imGuiSystem_.Finalize();

	//===========================================//
	// Engine終了
	//===========================================//

	engine_.Finalize();
}
