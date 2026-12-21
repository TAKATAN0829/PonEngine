#pragma once

#include "Component.h"

#include <cmath>

// Colliderだけなら固定物。Rigidbodyを追加すると重力や衝突で動く。
class Rigidbody final : public Component {
public:

	//===========================================//
	// 質量の設定・取得
	//===========================================//

	// 単位はkg
#ifdef USE_IMGUI
	void DrawImGui() override;
#endif

	void SetMass(float mass) {
		if (std::isfinite(mass) && mass > 0.0f) {
			mass_ = mass;
		}
	}

	float GetMass() const { return mass_; }

	//===========================================//
	// 重力の設定・取得
	//===========================================//

	void SetUseGravity(bool enabled) { useGravity_ = enabled; }
	bool GetUseGravity() const { return useGravity_; }

private:
	// 物理ボディの設定
	float mass_ = 1.0f;
	bool useGravity_ = true;
};
