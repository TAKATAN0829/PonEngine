#pragma once

#include "Component.h"
#include "Vector3.h"

#include <cmath>

//=================================================================================================//
// 当たり判定の共通設定

// 1つのGameObjectに1形状。寸法はワールド単位で指定し、描画用の拡縮は掛けない。
class Collider : public Component {
public:
	enum class Shape { Box, Sphere };

	//===========================================//
	// 形状と寸法の取得
	//===========================================//

	Shape GetShape() const { return shape_; }
	const Vector3& GetSize() const { return size_; }

protected:
	explicit Collider(Shape shape);

	static bool IsValid(float value);
	Vector3 size_;

private:
	Shape shape_;
};

//=================================================================================================//
// 箱の当たり判定

class BoxCollider final : public Collider {
public:
#ifdef USE_IMGUI
	void DrawImGui() override;
#endif

	BoxCollider();

	//===========================================//
	// 寸法の設定
	//===========================================//

	// 箱の幅・高さ・奥行き。Joltが使う半幅への変換は物理側で行う。
	void SetSize(const Vector3& size);
};

//=================================================================================================//
// 球の当たり判定

class SphereCollider final : public Collider {
public:
#ifdef USE_IMGUI
	void DrawImGui() override;
#endif

	SphereCollider();

	//===========================================//
	// 半径の設定・取得
	//===========================================//

	void SetRadius(float radius);

	float GetRadius() const { return size_.x * 0.5f; }
};
