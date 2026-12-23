#pragma once

#include <chrono>

class TimeManager {
public:
	using Clock = std::chrono::steady_clock;

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(Clock::time_point now = Clock::now());

	//===========================================//
	// 更新処理
	//===========================================//

	void Update(Clock::time_point now = Clock::now());

	//===========================================//
	// Setter
	//===========================================//

	// 設定は次の更新から経過時間に反映する。
	void SetTimeScale(float timeScale);
	void SetPaused(bool isPaused) { isPaused_ = isPaused; }

	//===========================================//
	// Getter
	//===========================================//

	float GetDeltaTime() const { return deltaTime_; }
	float GetUnscaledDeltaTime() const { return unscaledDeltaTime_; }
	float GetTimeScale() const { return timeScale_; }
	double GetTotalTime() const { return totalTime_; }
	bool IsPaused() const { return isPaused_; }

	//===========================================//
	// パラメーターの描画
	//===========================================//

	void DrawImGui();

private:
	//===========================================//
	// 定数
	//===========================================//

	// 更新時間
	static constexpr float kMaxDeltaTime = 0.1f;

	//===========================================//
	// 時間の状態
	//===========================================//

	Clock::time_point previousTime_;
	float deltaTime_;
	float unscaledDeltaTime_;
	double totalTime_;
	float timeScale_;
	bool isPaused_;
};
