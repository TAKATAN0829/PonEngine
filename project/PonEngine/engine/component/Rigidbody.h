#pragma once

#include "Component.h"

#include <cmath>

// Colliderだけなら固定物。Rigidbodyを追加すると重力や衝突で動く。
class Rigidbody final : public Component {
public:
	Rigidbody();

	//===========================================//
	// 質量の設定・取得
	//===========================================//

	// 単位はkg
#ifdef USE_IMGUI
	void DrawImGui() override;
#endif

	void SetMass(float mass);

	float GetMass() const { return mass_; }

	//===========================================//
	// 重力の設定・取得
	//===========================================//

	void SetUseGravity(bool enabled) { isGravityEnabled_ = enabled; }
	bool GetUseGravity() const { return isGravityEnabled_; }

private:
	// 物理ボディの設定
	float mass_;
	bool isGravityEnabled_;
};
