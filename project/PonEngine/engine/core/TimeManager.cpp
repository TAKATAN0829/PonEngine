#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif
#include "TimeManager.h"

#include <algorithm>
#include <cmath>

//=================================================================================================//
// 初期化処理

void TimeManager::Initialize(Clock::time_point now) {
	previousTime_ = now;
	deltaTime_ = 0.0f;
	unscaledDeltaTime_ = 0.0f;
	totalTime_ = 0.0;
	timeScale_ = 1.0f;
	isPaused_ = false;
}

//=================================================================================================//
// 更新処理

void TimeManager::Update(Clock::time_point now) {
	const std::chrono::duration<float> elapsedTime = now - previousTime_;
	previousTime_ = now;
	unscaledDeltaTime_ = elapsedTime.count();

	// デバッグ停止などで長時間経過しても、ゲーム内の移動量を抑える。
	constexpr float kMaxDeltaTime = 0.1f;
	deltaTime_ = isPaused_ ? 0.0f : std::min(unscaledDeltaTime_, kMaxDeltaTime) * timeScale_;
	totalTime_ += deltaTime_;
}

//=================================================================================================//
// 時間倍率の設定

void TimeManager::SetTimeScale(float timeScale) {
	if (std::isfinite(timeScale)) {
		timeScale_ = std::max(0.0f, timeScale);
	}
}

void TimeManager::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("Settings")) {
		ImGui::PushID(this);
		bool isPaused = IsPaused();
		if (ImGui::Checkbox("Pause", &isPaused)) {
			SetPaused(isPaused);
		}

		float timeScale = GetTimeScale();
		if (ImGui::SliderFloat("Time Scale", &timeScale, 0.0f, 2.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp)) {
			SetTimeScale(timeScale);
		}
		ImGui::Text("Game Time: %.2f s", GetTotalTime());
		ImGui::PopID();
	}
	ImGui::End();
#endif
}
