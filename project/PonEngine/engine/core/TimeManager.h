#pragma once

#include <chrono>

class TimeManager {
public:
	void DrawImGui();

	using Clock = std::chrono::steady_clock;

	void Initialize(Clock::time_point now = Clock::now());
	void Update(Clock::time_point now = Clock::now());

	// 設定は次の更新から経過時間に反映する。
	void SetTimeScale(float timeScale);
	void SetPaused(bool isPaused) { isPaused_ = isPaused; }

	float GetDeltaTime() const { return deltaTime_; }
	float GetUnscaledDeltaTime() const { return unscaledDeltaTime_; }
	float GetTimeScale() const { return timeScale_; }
	double GetTotalTime() const { return totalTime_; }
	bool IsPaused() const { return isPaused_; }

private:
	Clock::time_point previousTime_{};
	float deltaTime_ = 0.0f;
	float unscaledDeltaTime_ = 0.0f;
	double totalTime_ = 0.0;
	float timeScale_ = 1.0f;
	bool isPaused_ = false;
};
