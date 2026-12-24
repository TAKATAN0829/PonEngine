#include "MathUtility.h"

#include <algorithm>
#include <limits>

//=================================================================================================//
// 衝突判定内で共有する計算

namespace {

bool IntersectsBox(const AABB& box, const Vector3& origin, const Vector3& diff, float nearTime, float farTime) {
	const float starts[] = {origin.x, origin.y, origin.z};
	const float directions[] = {diff.x, diff.y, diff.z};
	const float minimum[] = {box.min.x, box.min.y, box.min.z};
	const float maximum[] = {box.max.x, box.max.y, box.max.z};
	for (int axis = 0; axis < 3; ++axis) {
		// 平行な場合は除算せず、その軸で箱の内側にあるかを調べる。
		if (directions[axis] == 0.0f) {
			if (starts[axis] < minimum[axis] || starts[axis] > maximum[axis]) {
				return false;
			}
			continue;
		}

		// 各軸の進入時刻と退出時刻
		float first = (minimum[axis] - starts[axis]) / directions[axis];
		float last = (maximum[axis] - starts[axis]) / directions[axis];
		if (first > last) {
			std::swap(first, last);
		}

		// 全軸の共通区間
		nearTime = std::max(nearTime, first);
		farTime = std::min(farTime, last);
		if (nearTime > farTime) {
			return false;
		}
	}
	return true;
}

bool PointInTriangle(const Vector3& point, const Triangle& triangle, const Vector3& normal) {
	for (int index = 0; index < 3; ++index) {
		Vector3 edge = MathUtility::Subtract(triangle.vertices[(index + 1) % 3], triangle.vertices[index]);
		Vector3 offset = MathUtility::Subtract(point, triangle.vertices[index]);
		if (MathUtility::Dot(MathUtility::Cross(edge, offset), normal) < -1.0e-6f) {
			return false;
		}
	}
	return true;
}

}

//=================================================================================================//
// Vector2

Vector2 MathUtility::Normalize(const Vector2& v) {
	float length = std::hypot(v.x, v.y);
	if (length == 0.0f) {
		return v;
	}
	return { v.x / length, v.y / length };
}

//=================================================================================================//
// Vector3

Vector3 MathUtility::Cross(const Vector3& v1, const Vector3& v2) {
	Vector3 result{};

	result.x = v1.y * v2.z - v1.z * v2.y;
	result.y = v1.z * v2.x - v1.x * v2.z;
	result.z = v1.x * v2.y - v1.y * v2.x;

	return result;
}

Vector3 MathUtility::Project(const Vector3& v1, const Vector3& v2) {
	float lengthSquared = Dot(v2, v2);
	if (lengthSquared == 0.0f) {
		return {0.0f, 0.0f, 0.0f};
	}
	return Multiply(Dot(v1, v2) / lengthSquared, v2);
}

Vector3 MathUtility::Reflect(const Vector3& input, const Vector3& normal) {
	return Subtract(input, Multiply(2.0f * Dot(input, normal), normal));
}

Vector3 MathUtility::ClosestPoint(const Vector3& point, const Segment& segment) {
	float lengthSquared = Dot(segment.diff, segment.diff);
	if (lengthSquared == 0.0f) {
		return segment.origin;
	}
	float t = Dot(Subtract(point, segment.origin), segment.diff) / lengthSquared;
	return Add(segment.origin, Multiply(std::clamp(t, 0.0f, 1.0f), segment.diff));
}

Vector3 MathUtility::Perpendicular(const Vector3& vector) {

	if (vector.x != 0.0f || vector.y != 0.0f) {
		return { -vector.y, vector.x, 0.0f };
	}

	return { 0.0f, -vector.z, vector.y };
}

Vector3 MathUtility::Lerp(const Vector3& v1, const Vector3& v2, float t) {
	Vector3 result{};
	result.x = v1.x + (v2.x - v1.x) * t;
	result.y = v1.y + (v2.y - v1.y) * t;
	result.z = v1.z + (v2.z - v1.z) * t;
	return result;
}

Vector3 MathUtility::ToCartesian(const Spherical& s) {
	float rho = s.radius * std::cos(s.theta);
	return {
		rho * std::cos(s.phi),
		s.radius * std::sin(s.theta),
		rho * std::sin(s.phi)
	};
}

//=================================================================================================//
// 衝突判定

bool MathUtility::IsCollision(const Sphere& sphere, const Plane& plane) {
	float normalLength = Length(plane.normal);
	if (normalLength == 0.0f) {
		return false;
	}
	float distance = std::abs(Dot(plane.normal, sphere.center) - plane.distance);
	return distance <= sphere.radius * normalLength;
}

bool MathUtility::IsCollision(const Sphere& sphere1, const Sphere& sphere2) {

	float distance = Length(Subtract(sphere1.center, sphere2.center));

	if (distance <= sphere1.radius + sphere2.radius) {
		return true;
	}

	return false;
}

bool MathUtility::IsCollision(const Segment& segment, const Plane& plane) {

	float start = Dot(segment.origin, plane.normal) - plane.distance;

	Vector3 endPoint = Add(segment.origin, segment.diff);

	float end = Dot(endPoint, plane.normal) - plane.distance;

	if (start * end <= 0.0f) {
		return true;
	}

	return false;
}

bool MathUtility::IsCollision(const Triangle& triangle, const Segment& segment) {
	// 平面との交点を三角形の内側か判定する。同一平面上では辺との交差も調べる。
	Vector3 normal = Cross(Subtract(triangle.vertices[1], triangle.vertices[0]), Subtract(triangle.vertices[2], triangle.vertices[0]));
	if (Length(normal) == 0.0f) {
		return false;
	}
	normal = Normalize(normal);
	float start = Dot(Subtract(segment.origin, triangle.vertices[0]), normal);
	float direction = Dot(segment.diff, normal);
	if (std::abs(direction) > 1.0e-6f) {
		float t = -start / direction;
		if (t < 0.0f || t > 1.0f) {
			return false;
		}
		return PointInTriangle(Add(segment.origin, Multiply(t, segment.diff)), triangle, normal);
	}
	if (std::abs(start) > 1.0e-6f) {
		return false;
	}
	// 三角形の各辺の内側に線分の区間が残るか調べる。
	float nearTime = 0.0f;
	float farTime = 1.0f;
	for (int index = 0; index < 3; ++index) {
		Vector3 edge = Subtract(triangle.vertices[(index + 1) % 3], triangle.vertices[index]);
		float side = Dot(Cross(edge, Subtract(segment.origin, triangle.vertices[index])), normal);
		float change = Dot(Cross(edge, segment.diff), normal);
		if (std::abs(change) <= 1.0e-6f) {
			if (side < -1.0e-6f) {
				return false;
			}
			continue;
		}

		// 辺との交点で区間を更新
		float t = -side / change;
		if (change > 0.0f) {
			nearTime = std::max(nearTime, t);
		} else {
			farTime = std::min(farTime, t);
		}
		if (nearTime > farTime) {
			return false;
		}
	}
	return true;
}

//=================================================================================================//
// AABBの衝突判定

bool MathUtility::IsCollision(const AABB& aabb1, const AABB& aabb2) {
	if ((aabb1.min.x <= aabb2.max.x && aabb1.max.x >= aabb2.min.x) &&
		(aabb1.min.y <= aabb2.max.y && aabb1.max.y >= aabb2.min.y) &&
		(aabb1.min.z <= aabb2.max.z && aabb1.max.z >= aabb2.min.z)) {
		return true;
	}

	return false;
}

bool MathUtility::IsCollision(const AABB& aabb, const Sphere& sphere) {
	Vector3 closestpoint{
		std::clamp(sphere.center.x,aabb.min.x,aabb.max.x),
		std::clamp(sphere.center.y,aabb.min.y,aabb.max.y),
		std::clamp(sphere.center.z,aabb.min.z,aabb.max.z)
	};
	float distance = Length(Vector3{ (closestpoint.x - sphere.center.x), (closestpoint.y - sphere.center.y), (closestpoint.z - sphere.center.z) });

	if (distance <= sphere.radius) {
		return true;
	}

	return false;
}

bool MathUtility::IsCollision(const AABB& aabb, const Segment& segment) {
	return IntersectsBox(aabb, segment.origin, segment.diff, 0.0f, 1.0f);
}

bool MathUtility::IsCollision(const AABB& aabb, const Ray& ray) {
	return IntersectsBox(aabb, ray.origin, ray.diff, 0.0f, std::numeric_limits<float>::infinity());
}

bool MathUtility::IsCollision(const AABB& aabb, const Line& line) {
	return IntersectsBox(aabb, line.origin, line.diff, -std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity());
}

//=================================================================================================//
// OBBの座標変換

Matrix4x4 MathUtility::MakeOBBWorldMatrix(const OBB& obb) {

	Matrix4x4 result = MakeIdentity4x4();

	// OBBの基底軸
	result.m[0][0] = obb.orientations[0].x;
	result.m[0][1] = obb.orientations[0].y;
	result.m[0][2] = obb.orientations[0].z;

	result.m[1][0] = obb.orientations[1].x;
	result.m[1][1] = obb.orientations[1].y;
	result.m[1][2] = obb.orientations[1].z;

	result.m[2][0] = obb.orientations[2].x;
	result.m[2][1] = obb.orientations[2].y;
	result.m[2][2] = obb.orientations[2].z;

	// 中心座標
	result.m[3][0] = obb.center.x;
	result.m[3][1] = obb.center.y;
	result.m[3][2] = obb.center.z;

	return result;
}

//=================================================================================================//
// OBBのローカル空間での衝突判定

bool MathUtility::IsCollision(const OBB& obb, const Sphere& sphere) {

	Matrix4x4 inverseMatrix = Inverse(MakeOBBWorldMatrix(obb));

	Sphere localSphere{};
	localSphere.center = Transform(sphere.center, inverseMatrix);
	localSphere.radius = sphere.radius;

	AABB localAABB{};
	localAABB.min = { -obb.size.x, -obb.size.y, -obb.size.z };
	localAABB.max = { obb.size.x, obb.size.y, obb.size.z };

	return IsCollision(localAABB, localSphere);
}

bool MathUtility::IsCollision(const Segment& segment, const OBB& obb) {

	Matrix4x4 inverseMatrix = Inverse(MakeOBBWorldMatrix(obb));

	Segment localSegment{};
	localSegment.origin = Transform(segment.origin, inverseMatrix);

	Vector3 end = Add(segment.origin, segment.diff);
	Vector3 localEnd = Transform(end, inverseMatrix);

	localSegment.diff = Subtract(localEnd, localSegment.origin);

	AABB localAABB{};
	localAABB.min = { -obb.size.x, -obb.size.y, -obb.size.z };
	localAABB.max = { obb.size.x, obb.size.y, obb.size.z };

	return IsCollision(localAABB, localSegment);
}

bool MathUtility::IsCollision(const Ray& ray, const OBB& obb) {

	Matrix4x4 inverseMatrix = Inverse(MakeOBBWorldMatrix(obb));

	Ray localRay{};
	localRay.origin = Transform(ray.origin, inverseMatrix);

	Vector3 end = Add(ray.origin, ray.diff);
	Vector3 localEnd = Transform(end, inverseMatrix);

	localRay.diff = Subtract(localEnd, localRay.origin);

	AABB localAABB{};
	localAABB.min = { -obb.size.x, -obb.size.y, -obb.size.z };
	localAABB.max = { obb.size.x, obb.size.y, obb.size.z };

	return IsCollision(localAABB, localRay);
}

bool MathUtility::IsCollision(const Line& line, const OBB& obb) {

	Matrix4x4 inverseMatrix = Inverse(MakeOBBWorldMatrix(obb));

	Line localLine{};
	localLine.origin = Transform(line.origin, inverseMatrix);

	Vector3 end = Add(line.origin, line.diff);
	Vector3 localEnd = Transform(end, inverseMatrix);

	localLine.diff = Subtract(localEnd, localLine.origin);

	AABB localAABB{};
	localAABB.min = { -obb.size.x, -obb.size.y, -obb.size.z };
	localAABB.max = { obb.size.x, obb.size.y, obb.size.z };

	return IsCollision(localAABB, localLine);
}

//=================================================================================================//
// OBB同士の衝突判定

bool MathUtility::IsCollision(const OBB& obb1, const OBB& obb2) {

	//===========================================//
	// 分離軸の候補
	//===========================================//

	Vector3 axes[15];

	axes[0] = obb1.orientations[0];
	axes[1] = obb1.orientations[1];
	axes[2] = obb1.orientations[2];

	axes[3] = obb2.orientations[0];
	axes[4] = obb2.orientations[1];
	axes[5] = obb2.orientations[2];

	// 辺の外積から9軸を追加
	int index = 6;

	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			axes[index++] = Cross(obb1.orientations[i], obb2.orientations[j]);
		}
	}

	//===========================================//
	// 各軸への投影
	//===========================================//

	for (int i = 0; i < 15; i++) {

		if (Length(axes[i]) <= 0.0001f) {
			continue;
		}

		Vector3 axis = Normalize(axes[i]);

		float distance = std::abs(Dot(Subtract(obb2.center, obb1.center), axis));

		// 両方のOBBの投影半径
		float radius1 = 0.0f;

		radius1 += std::abs(Dot(Multiply(obb1.size.x, obb1.orientations[0]), axis));
		radius1 += std::abs(Dot(Multiply(obb1.size.y, obb1.orientations[1]), axis));
		radius1 += std::abs(Dot(Multiply(obb1.size.z, obb1.orientations[2]), axis));

		float radius2 = 0.0f;

		radius2 += std::abs(Dot(Multiply(obb2.size.x, obb2.orientations[0]), axis));
		radius2 += std::abs(Dot(Multiply(obb2.size.y, obb2.orientations[1]), axis));
		radius2 += std::abs(Dot(Multiply(obb2.size.z, obb2.orientations[2]), axis));

		// 投影区間の分離判定
		if (distance > radius1 + radius2) {
			return false;
		}
	}

	return true;
}

//=================================================================================================//
// Quaternion

Quaternion MathUtility::Multiply(const Quaternion& lhs, const Quaternion& rhs) {
	Quaternion result{
		lhs.w * rhs.x + lhs.x * rhs.w + lhs.y * rhs.z - lhs.z * rhs.y, // x
		lhs.w * rhs.y - lhs.x * rhs.z + lhs.y * rhs.w + lhs.z * rhs.x, // y
		lhs.w * rhs.z + lhs.x * rhs.y - lhs.y * rhs.x + lhs.z * rhs.w, // z
		lhs.w * rhs.w - lhs.x * rhs.x - lhs.y * rhs.y - lhs.z * rhs.z, // w
	};
	return result;
}

Quaternion MathUtility::IdentityQuaternion() {
	return{ 0,0,0,1 };
}

Quaternion MathUtility::Conjugate(const Quaternion& quaternion) {
	return { -quaternion.x,-quaternion.y,-quaternion.z,quaternion.w };
}

float MathUtility::Norm(const Quaternion& quaternion) {
	return sqrtf(quaternion.w * quaternion.w + quaternion.x * quaternion.x + quaternion.y * quaternion.y + quaternion.z * quaternion.z);
}

Quaternion MathUtility::Normalize(const Quaternion& quaternion) {
	float norm = Norm(quaternion);
	if (norm == 0.0f) {
		return IdentityQuaternion();
	}
	return { quaternion.x / norm,quaternion.y / norm,quaternion.z / norm,quaternion.w / norm, };
}

Quaternion MathUtility::Inverse(const Quaternion& quaternion) {
	float norm = Norm(quaternion);
	float normSq = norm * norm; // ||q||^2
	if (normSq == 0.0f) {
		return IdentityQuaternion();
	}
	Quaternion conj = Conjugate(quaternion);
	return {
		conj.x / normSq,
		conj.y / normSq,
		conj.z / normSq,
		conj.w / normSq,
	};
}

Quaternion MathUtility::MakeRotateAxisAngleQuaternion(const Vector3& axis, float angle) {
	if (Length(axis) == 0.0f) {
		return IdentityQuaternion();
	}
	Vector3 unitAxis = Normalize(axis);
	float sine = std::sin(angle * 0.5f);
	return {unitAxis.x * sine, unitAxis.y * sine, unitAxis.z * sine, std::cos(angle * 0.5f)};
}

Vector3 MathUtility::RotateVector(const Vector3& vector, const Quaternion& quaternion) {
	Quaternion r{ vector.x, vector.y, vector.z, 0.0f };
	Quaternion result = Multiply(Multiply(quaternion, r), Inverse(quaternion));
	return { result.x, result.y, result.z };
}

Matrix4x4 MathUtility::MakeRotateMatrix(const Quaternion& quaternion) {
	const Quaternion unit = Normalize(quaternion);

	Matrix4x4 result;

	// 四元数の各成分の二乗
	float quaternionWSq = unit.w * unit.w;
	float quaternionXSq = unit.x * unit.x;
	float quaternionYSq = unit.y * unit.y;
	float quaternionZSq = unit.z * unit.z;

	float quaternionWX = unit.w * unit.x;
	float quaternionWY = unit.w * unit.y;
	float quaternionWZ = unit.w * unit.z;
	float quaternionXY = unit.x * unit.y;
	float quaternionXZ = unit.x * unit.z;
	float quaternionYZ = unit.y * unit.z;

	// 回転行列の組み立て
	result = { {
		{(quaternionWSq + quaternionXSq - quaternionYSq - quaternionZSq),(2 * (quaternionXY + quaternionWZ)),(2 * (quaternionXZ - quaternionWY)),0 },
		{(2 * (quaternionXY - quaternionWZ)),(quaternionWSq - quaternionXSq + quaternionYSq - quaternionZSq),(2 * (quaternionYZ + quaternionWX)),0},
		{(2 * (quaternionXZ + quaternionWY)),(2 * (quaternionYZ - quaternionWX)),(quaternionWSq - quaternionXSq - quaternionYSq + quaternionZSq),0},
		{0,0,0,1}
	} };

	return result;
}

Quaternion MathUtility::DirectionToDirection(const Vector3& from, const Vector3& to) {
	if (Length(from) == 0.0f || Length(to) == 0.0f) {
		return IdentityQuaternion();
	}
	Vector3 unitFrom = Normalize(from);
	Vector3 unitTo = Normalize(to);
	float dot = std::clamp(Dot(unitFrom, unitTo), -1.0f, 1.0f);

	// 逆向きの場合の回転軸
	if (dot <= -1.0f + kQuaternionTolerance) {
		Vector3 axis;
		if (std::abs(unitFrom.x) > std::abs(unitFrom.z)) {
			axis = Normalize(Vector3{ unitFrom.y, -unitFrom.x, 0.0f });
		} else {
			axis = Normalize(Vector3{ 0.0f, unitFrom.z, -unitFrom.y });
		}
		return Quaternion{ axis.x, axis.y, axis.z, 0.0f };
	}

	Vector3 cross = Cross(unitFrom, unitTo);
	return Normalize(Quaternion{ cross.x, cross.y, cross.z, 1.0f + dot });
}

Quaternion MathUtility::Slerp(const Quaternion& q0, const Quaternion& q1, float t) {

	Quaternion start = Normalize(q0);
	Quaternion end = Normalize(q1);
	float dot = start.x * end.x + start.y * end.y + start.z * end.z + start.w * end.w;

	// 最短経路に合わせて符号を調整
	if (dot < 0.0f) {
		start = { -start.x, -start.y, -start.z, -start.w };
		dot = -dot;
	}

	dot = std::clamp(dot, 0.0f, 1.0f);

	// 補間係数の計算
	float scale0 = 1.0f - t;
	float scale1 = t;
	if (dot < 1.0f - kQuaternionTolerance) {
		float theta = std::acos(dot);
		float sinTheta = std::sin(theta);
		scale0 = std::sin((1.0f - t) * theta) / sinTheta;
		scale1 = std::sin(t * theta) / sinTheta;
	}

	return Normalize(Quaternion{
		scale0 * start.x + scale1 * end.x,
		scale0 * start.y + scale1 * end.y,
		scale0 * start.z + scale1 * end.z,
		scale0 * start.w + scale1 * end.w,
	});
}

//=================================================================================================//
// Vector2

Vector2 MathUtility::Bezier(const Vector2& p0, const Vector2& p1, const Vector2& p2, float t) {
	float u = 1.0f - t;
	return {u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x, u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y};
}

Vector2 MathUtility::BezierDerivative(const Vector2& p0, const Vector2& p1, const Vector2& p2, float t) {
	return {2.0f * ((1.0f - t) * (p1.x - p0.x) + t * (p2.x - p1.x)), 2.0f * ((1.0f - t) * (p1.y - p0.y) + t * (p2.y - p1.y))};
}
