#pragma once

#include "Animation.h"
#include "Component.h"

struct Skeleton;

// 同じモデルを使うGameObjectでも再生時刻は個別に管理する。
class Animator final : public Component {
public:

	//===========================================//
	// 再生・更新処理
	//===========================================//

#ifdef USE_IMGUI
	void DrawImGui() override;
#endif

	Animator();
	void Play(Animation animation, bool loop = true);
	void Stop();
	void Update(float deltaTime) override;

	//===========================================//
	// 骨格へのアニメーション適用
	//===========================================//

	void ApplyAnimation(Skeleton& skeleton) const;

private:
	Animation animation_;
	float time_;
	bool isLooping_;
};
