#include "Rigidbody.h"

//=================================================================================================//
// 生成時の物理設定

Rigidbody::Rigidbody() {
	mass_ = 1.0f;
	isGravityEnabled_ = true;
}

//=================================================================================================//
// 質量の設定

void Rigidbody::SetMass(float mass) {
	if (std::isfinite(mass) && mass > 0.0f) {
		mass_ = mass;
	}
}
