#include "Collider.h"

//=================================================================================================//
// 生成時の形状・寸法設定

Collider::Collider(Shape shape) {
	shape_ = shape;
	size_ = { 1.0f, 1.0f, 1.0f };
}

BoxCollider::BoxCollider() : Collider(Shape::Box) {}

SphereCollider::SphereCollider() : Collider(Shape::Sphere) {}

//=================================================================================================//
// 寸法の検証

bool Collider::IsValid(float value) {
	return std::isfinite(value) && value > 0.0f;
}

//=================================================================================================//
// 箱の寸法設定

void BoxCollider::SetSize(const Vector3& size) {
	if (IsValid(size.x) && IsValid(size.y) && IsValid(size.z)) {
		size_ = size;
	}
}

//=================================================================================================//
// 球の半径設定

void SphereCollider::SetRadius(float radius) {
	if (IsValid(radius) && std::isfinite(radius * 2.0f)) {
		// 箱と同じ寸法データで扱えるように、各軸に直径を保存する。
		const float diameter = radius * 2.0f;
		size_ = { diameter, diameter, diameter };
	}
}
