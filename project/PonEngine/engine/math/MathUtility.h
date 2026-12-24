#pragma once

#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Matrix4x4.h"
#include "AABB.h"
#include "Geometry.h"

#include <cmath>

class MathUtility {
public:
	//===========================================//
	// 定数
	//===========================================//

	// Quaternionの方向・補間計算
	static constexpr float kQuaternionTolerance = 1.0e-6f;


	// Vector3

	static inline Vector3 Add(const Vector3& v1, const Vector3& v2) {
		Vector3 result{};

		result.x = v1.x + v2.x;
		result.y = v1.y + v2.y;
		result.z = v1.z + v2.z;

		return result;
	}

	static inline Vector3 Subtract(const Vector3& v1, const Vector3& v2) {
		Vector3 result{};

		result.x = v1.x - v2.x;
		result.y = v1.y - v2.y;
		result.z = v1.z - v2.z;

		return result;
	}

	static inline Vector3 Multiply(float scalar, const Vector3& v) {
		Vector3 result{};

		result.x = scalar * v.x;
		result.y = scalar * v.y;
		result.z = scalar * v.z;

		return result;
	}

	static inline float Dot(const Vector3& v1, const Vector3& v2) {
		return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
	}

	static inline float Length(const Vector3& v) {
		return std::sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
	}

	static inline Vector3 Normalize(const Vector3& v) {
		Vector3 result{};

		float length = Length(v);

		if (length == 0.0f) {
			return result;
		}

		result.x = v.x / length;
		result.y = v.y / length;
		result.z = v.z / length;

		return result;
	}

	// 座標と方向の変換
	static inline Vector3 Transform(const Vector3& vector, const Matrix4x4& matrix) {
		Vector3 result{};

		result.x = vector.x * matrix.m[0][0] + vector.y * matrix.m[1][0] + vector.z * matrix.m[2][0] + matrix.m[3][0];
		result.y = vector.x * matrix.m[0][1] + vector.y * matrix.m[1][1] + vector.z * matrix.m[2][1] + matrix.m[3][1];
		result.z = vector.x * matrix.m[0][2] + vector.y * matrix.m[1][2] + vector.z * matrix.m[2][2] + matrix.m[3][2];

		float w = vector.x * matrix.m[0][3] + vector.y * matrix.m[1][3] + vector.z * matrix.m[2][3] + matrix.m[3][3];

		if (w != 0.0f) {
			result.x /= w;
			result.y /= w;
			result.z /= w;
		}

		return result;
	}

	static inline Vector3 TransformNormal(const Vector3& vector, const Matrix4x4& matrix) {

		Vector3 result{};

		result.x =
			vector.x * matrix.m[0][0] +
			vector.y * matrix.m[1][0] +
			vector.z * matrix.m[2][0];

		result.y =
			vector.x * matrix.m[0][1] +
			vector.y * matrix.m[1][1] +
			vector.z * matrix.m[2][1];

		result.z =
			vector.x * matrix.m[0][2] +
			vector.y * matrix.m[1][2] +
			vector.z * matrix.m[2][2];

		return result;
	}

	// Matrix4x4

	static inline Matrix4x4 Add(const Matrix4x4& m1, const Matrix4x4& m2) {
		Matrix4x4 result{};

		for (int row = 0; row < 4; ++row) {
			for (int col = 0; col < 4; ++col) {
				result.m[row][col] = m1.m[row][col] + m2.m[row][col];
			}
		}

		return result;
	}

	static inline Matrix4x4 Subtract(const Matrix4x4& m1, const Matrix4x4& m2) {
		Matrix4x4 result{};

		for (int row = 0; row < 4; ++row) {
			for (int col = 0; col < 4; ++col) {
				result.m[row][col] = m1.m[row][col] - m2.m[row][col];
			}
		}

		return result;
	}

	static inline Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2) {
		Matrix4x4 result{};

		for (int row = 0; row < 4; ++row) {
			for (int col = 0; col < 4; ++col) {
				result.m[row][col] = 0.0f;

				for (int k = 0; k < 4; ++k) {
					result.m[row][col] += m1.m[row][k] * m2.m[k][col];
				}
			}
		}

		return result;
	}

	static inline Matrix4x4 Inverse(const Matrix4x4& m) {
		// 行列式の計算
		float a =
			m.m[0][0] * m.m[1][1] * m.m[2][2] * m.m[3][3]
			- m.m[0][0] * m.m[1][1] * m.m[2][3] * m.m[3][2]
			- m.m[0][0] * m.m[1][2] * m.m[2][1] * m.m[3][3]
			+ m.m[0][0] * m.m[1][2] * m.m[2][3] * m.m[3][1]
			+ m.m[0][0] * m.m[1][3] * m.m[2][1] * m.m[3][2]
			- m.m[0][0] * m.m[1][3] * m.m[2][2] * m.m[3][1]
			- m.m[0][1] * m.m[1][0] * m.m[2][2] * m.m[3][3]
			+ m.m[0][1] * m.m[1][0] * m.m[2][3] * m.m[3][2]
			+ m.m[0][1] * m.m[1][2] * m.m[2][0] * m.m[3][3]
			- m.m[0][1] * m.m[1][2] * m.m[2][3] * m.m[3][0]
			- m.m[0][1] * m.m[1][3] * m.m[2][0] * m.m[3][2]
			+ m.m[0][1] * m.m[1][3] * m.m[2][2] * m.m[3][0]
			+ m.m[0][2] * m.m[1][0] * m.m[2][1] * m.m[3][3]
			- m.m[0][2] * m.m[1][0] * m.m[2][3] * m.m[3][1]
			- m.m[0][2] * m.m[1][1] * m.m[2][0] * m.m[3][3]
			+ m.m[0][2] * m.m[1][1] * m.m[2][3] * m.m[3][0]
			+ m.m[0][2] * m.m[1][3] * m.m[2][0] * m.m[3][1]
			- m.m[0][2] * m.m[1][3] * m.m[2][1] * m.m[3][0]
			- m.m[0][3] * m.m[1][0] * m.m[2][1] * m.m[3][2]
			+ m.m[0][3] * m.m[1][0] * m.m[2][2] * m.m[3][1]
			+ m.m[0][3] * m.m[1][1] * m.m[2][0] * m.m[3][2]
			- m.m[0][3] * m.m[1][1] * m.m[2][2] * m.m[3][0]
			- m.m[0][3] * m.m[1][2] * m.m[2][0] * m.m[3][1]
			+ m.m[0][3] * m.m[1][2] * m.m[2][1] * m.m[3][0];

		// 余因子から逆行列を計算
		Matrix4x4 result{};

		result.m[0][0] = (+m.m[1][1] * m.m[2][2] * m.m[3][3] - m.m[1][1] * m.m[2][3] * m.m[3][2] - m.m[1][2] * m.m[2][1] * m.m[3][3] + m.m[1][2] * m.m[2][3] * m.m[3][1] + m.m[1][3] * m.m[2][1] * m.m[3][2] - m.m[1][3] * m.m[2][2] * m.m[3][1]) / a;
		result.m[0][1] = (-m.m[0][1] * m.m[2][2] * m.m[3][3] + m.m[0][1] * m.m[2][3] * m.m[3][2] + m.m[0][2] * m.m[2][1] * m.m[3][3] - m.m[0][2] * m.m[2][3] * m.m[3][1] - m.m[0][3] * m.m[2][1] * m.m[3][2] + m.m[0][3] * m.m[2][2] * m.m[3][1]) / a;
		result.m[0][2] = (+m.m[0][1] * m.m[1][2] * m.m[3][3] - m.m[0][1] * m.m[1][3] * m.m[3][2] - m.m[0][2] * m.m[1][1] * m.m[3][3] + m.m[0][2] * m.m[1][3] * m.m[3][1] + m.m[0][3] * m.m[1][1] * m.m[3][2] - m.m[0][3] * m.m[1][2] * m.m[3][1]) / a;
		result.m[0][3] = (-m.m[0][1] * m.m[1][2] * m.m[2][3] + m.m[0][1] * m.m[1][3] * m.m[2][2] + m.m[0][2] * m.m[1][1] * m.m[2][3] - m.m[0][2] * m.m[1][3] * m.m[2][1] - m.m[0][3] * m.m[1][1] * m.m[2][2] + m.m[0][3] * m.m[1][2] * m.m[2][1]) / a;

		result.m[1][0] = (-m.m[1][0] * m.m[2][2] * m.m[3][3] + m.m[1][0] * m.m[2][3] * m.m[3][2] + m.m[1][2] * m.m[2][0] * m.m[3][3] - m.m[1][2] * m.m[2][3] * m.m[3][0] - m.m[1][3] * m.m[2][0] * m.m[3][2] + m.m[1][3] * m.m[2][2] * m.m[3][0]) / a;
		result.m[1][1] = (+m.m[0][0] * m.m[2][2] * m.m[3][3] - m.m[0][0] * m.m[2][3] * m.m[3][2] - m.m[0][2] * m.m[2][0] * m.m[3][3] + m.m[0][2] * m.m[2][3] * m.m[3][0] + m.m[0][3] * m.m[2][0] * m.m[3][2] - m.m[0][3] * m.m[2][2] * m.m[3][0]) / a;
		result.m[1][2] = (-m.m[0][0] * m.m[1][2] * m.m[3][3] + m.m[0][0] * m.m[1][3] * m.m[3][2] + m.m[0][2] * m.m[1][0] * m.m[3][3] - m.m[0][2] * m.m[1][3] * m.m[3][0] - m.m[0][3] * m.m[1][0] * m.m[3][2] + m.m[0][3] * m.m[1][2] * m.m[3][0]) / a;
		result.m[1][3] = (+m.m[0][0] * m.m[1][2] * m.m[2][3] - m.m[0][0] * m.m[1][3] * m.m[2][2] - m.m[0][2] * m.m[1][0] * m.m[2][3] + m.m[0][2] * m.m[1][3] * m.m[2][0] + m.m[0][3] * m.m[1][0] * m.m[2][2] - m.m[0][3] * m.m[1][2] * m.m[2][0]) / a;

		result.m[2][0] = (+m.m[1][0] * m.m[2][1] * m.m[3][3] - m.m[1][0] * m.m[2][3] * m.m[3][1] - m.m[1][1] * m.m[2][0] * m.m[3][3] + m.m[1][1] * m.m[2][3] * m.m[3][0] + m.m[1][3] * m.m[2][0] * m.m[3][1] - m.m[1][3] * m.m[2][1] * m.m[3][0]) / a;
		result.m[2][1] = (-m.m[0][0] * m.m[2][1] * m.m[3][3] + m.m[0][0] * m.m[2][3] * m.m[3][1] + m.m[0][1] * m.m[2][0] * m.m[3][3] - m.m[0][1] * m.m[2][3] * m.m[3][0] - m.m[0][3] * m.m[2][0] * m.m[3][1] + m.m[0][3] * m.m[2][1] * m.m[3][0]) / a;
		result.m[2][2] = (+m.m[0][0] * m.m[1][1] * m.m[3][3] - m.m[0][0] * m.m[1][3] * m.m[3][1] - m.m[0][1] * m.m[1][0] * m.m[3][3] + m.m[0][1] * m.m[1][3] * m.m[3][0] + m.m[0][3] * m.m[1][0] * m.m[3][1] - m.m[0][3] * m.m[1][1] * m.m[3][0]) / a;
		result.m[2][3] = (-m.m[0][0] * m.m[1][1] * m.m[2][3] + m.m[0][0] * m.m[1][3] * m.m[2][1] + m.m[0][1] * m.m[1][0] * m.m[2][3] - m.m[0][1] * m.m[1][3] * m.m[2][0] - m.m[0][3] * m.m[1][0] * m.m[2][1] + m.m[0][3] * m.m[1][1] * m.m[2][0]) / a;

		result.m[3][0] = (-m.m[1][0] * m.m[2][1] * m.m[3][2] + m.m[1][0] * m.m[2][2] * m.m[3][1] + m.m[1][1] * m.m[2][0] * m.m[3][2] - m.m[1][1] * m.m[2][2] * m.m[3][0] - m.m[1][2] * m.m[2][0] * m.m[3][1] + m.m[1][2] * m.m[2][1] * m.m[3][0]) / a;
		result.m[3][1] = (+m.m[0][0] * m.m[2][1] * m.m[3][2] - m.m[0][0] * m.m[2][2] * m.m[3][1] - m.m[0][1] * m.m[2][0] * m.m[3][2] + m.m[0][1] * m.m[2][2] * m.m[3][0] + m.m[0][2] * m.m[2][0] * m.m[3][1] - m.m[0][2] * m.m[2][1] * m.m[3][0]) / a;
		result.m[3][2] = (-m.m[0][0] * m.m[1][1] * m.m[3][2] + m.m[0][0] * m.m[1][2] * m.m[3][1] + m.m[0][1] * m.m[1][0] * m.m[3][2] - m.m[0][1] * m.m[1][2] * m.m[3][0] - m.m[0][2] * m.m[1][0] * m.m[3][1] + m.m[0][2] * m.m[1][1] * m.m[3][0]) / a;
		result.m[3][3] = (+m.m[0][0] * m.m[1][1] * m.m[2][2] - m.m[0][0] * m.m[1][2] * m.m[2][1] - m.m[0][1] * m.m[1][0] * m.m[2][2] + m.m[0][1] * m.m[1][2] * m.m[2][0] + m.m[0][2] * m.m[1][0] * m.m[2][1] - m.m[0][2] * m.m[1][1] * m.m[2][0]) / a;

		return result;
	}

	static inline Matrix4x4 Transpose(const Matrix4x4& m) {
		Matrix4x4 result{};

		for (int row = 0; row < 4; ++row) {
			for (int col = 0; col < 4; ++col) {
				result.m[row][col] = m.m[col][row];
			}
		}

		return result;
	}

	// 単位行列
	static inline Matrix4x4 MakeIdentity4x4() {
		Matrix4x4 result{};

		for (int i = 0; i < 4; ++i) {
			result.m[i][i] = 1.0f;
		}

		return result;
	}

	static inline Matrix4x4 MakeTranslateMatrix(const Vector3& translate) {
		Matrix4x4 result = MakeIdentity4x4();

		result.m[3][0] = translate.x;
		result.m[3][1] = translate.y;
		result.m[3][2] = translate.z;

		return result;
	}

	static inline Matrix4x4 MakeScaleMatrix(const Vector3& scale) {
		Matrix4x4 result{};

		result.m[0][0] = scale.x;
		result.m[1][1] = scale.y;
		result.m[2][2] = scale.z;
		result.m[3][3] = 1.0f;

		return result;
	}

	// 各軸の回転行列
	static inline Matrix4x4 MakeRotateXMatrix(float radian) {
		Matrix4x4 result = MakeIdentity4x4();

		result.m[1][1] = std::cos(radian);
		result.m[1][2] = std::sin(radian);
		result.m[2][1] = -std::sin(radian);
		result.m[2][2] = std::cos(radian);

		return result;
	}

	static inline Matrix4x4 MakeRotateYMatrix(float radian) {
		Matrix4x4 result = MakeIdentity4x4();

		result.m[0][0] = std::cos(radian);
		result.m[0][2] = -std::sin(radian);
		result.m[2][0] = std::sin(radian);
		result.m[2][2] = std::cos(radian);

		return result;
	}

	static inline Matrix4x4 MakeRotateZMatrix(float radian) {
		Matrix4x4 result = MakeIdentity4x4();

		result.m[0][0] = std::cos(radian);
		result.m[0][1] = std::sin(radian);
		result.m[1][0] = -std::sin(radian);
		result.m[1][1] = std::cos(radian);

		return result;
	}

	static inline Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate) {
		Matrix4x4 scaleMatrix = MakeScaleMatrix(scale);

		Matrix4x4 rotateXMatrix = MakeRotateXMatrix(rotate.x);
		Matrix4x4 rotateYMatrix = MakeRotateYMatrix(rotate.y);
		Matrix4x4 rotateZMatrix = MakeRotateZMatrix(rotate.z);

		Matrix4x4 translateMatrix = MakeTranslateMatrix(translate);

		// 拡縮・回転・平行移動の合成
		Matrix4x4 rotateMatrix = Multiply(Multiply(rotateXMatrix, rotateYMatrix), rotateZMatrix);
		Matrix4x4 srMatrix = Multiply(scaleMatrix, rotateMatrix);
		Matrix4x4 srtMatrix = Multiply(srMatrix, translateMatrix);

		return srtMatrix;
	}

	// ノードの初期姿勢と再生姿勢を同じ順序で合成する。
	static inline Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Quaternion& rotate, const Vector3& translate) {
		const Matrix4x4 sr = Multiply(MakeScaleMatrix(scale), MakeRotateMatrix(rotate));
		return Multiply(sr, MakeTranslateMatrix(translate));
	}

	// 透視投影
	static inline Matrix4x4 MakePerspectiveFovMatrix(
		float fovY,
		float aspectRatio,
		float nearClip,
		float farClip) {
		Matrix4x4 result{};

		float f = 1.0f / std::tanf(fovY / 2.0f);

		result.m[0][0] = f / aspectRatio;
		result.m[1][1] = f;
		result.m[2][2] = farClip / (farClip - nearClip);
		result.m[2][3] = 1.0f;
		result.m[3][2] = (-nearClip * farClip) / (farClip - nearClip);

		return result;
	}

	// 正射影
	static inline Matrix4x4 MakeOrthographicMatrix(
		float left,
		float top,
		float right,
		float bottom,
		float nearClip,
		float farClip) {
		Matrix4x4 result{};

		result.m[0][0] = 2.0f / (right - left);
		result.m[1][1] = 2.0f / (top - bottom);
		result.m[2][2] = 1.0f / (farClip - nearClip);
		result.m[3][0] = (left + right) / (left - right);
		result.m[3][1] = (top + bottom) / (bottom - top);
		result.m[3][2] = nearClip / (nearClip - farClip);
		result.m[3][3] = 1.0f;

		return result;
	}

	// ビューポート変換
	static inline Matrix4x4 MakeViewportMatrix(
		float left,
		float top,
		float width,
		float height,
		float minDepth,
		float maxDepth) {
		Matrix4x4 result{};

		result.m[0][0] = width / 2.0f;
		result.m[1][1] = -height / 2.0f;
		result.m[2][2] = maxDepth - minDepth;
		result.m[3][0] = left + (width / 2.0f);
		result.m[3][1] = top + (height / 2.0f);
		result.m[3][2] = minDepth;
		result.m[3][3] = 1.0f;

		return result;
	}
	
	static inline bool IsCollision(const AABB& aabb, const Vector3& point) {

		return aabb.min.x <= point.x && point.x <= aabb.max.x &&
			   aabb.min.y <= point.y && point.y <= aabb.max.y &&
			   aabb.min.z <= point.z && point.z <= aabb.max.z;
	}

	//===========================================//
	// MT4から追加した計算処理
	//===========================================//

	static Vector2 Normalize(const Vector2& v);
	static Vector3 Cross(const Vector3& v1, const Vector3& v2);
	static Vector3 Project(const Vector3& v1, const Vector3& v2);
	static Vector3 Reflect(const Vector3& input, const Vector3& normal);
	static Vector3 ClosestPoint(const Vector3& point, const Segment& segment);
	static Vector3 Perpendicular(const Vector3& vector);
	static Vector3 Lerp(const Vector3& v1, const Vector3& v2, float t);
	static Vector3 ToCartesian(const Spherical& s);
	static bool IsCollision(const Sphere& sphere, const Plane& plane);
	static bool IsCollision(const Sphere& sphere1, const Sphere& sphere2);
	static bool IsCollision(const Segment& segment, const Plane& plane);
	static bool IsCollision(const Triangle& triangle, const Segment& segment);
	static bool IsCollision(const AABB& aabb1, const AABB& aabb2);
	static bool IsCollision(const AABB& aabb, const Sphere& sphere);
	static bool IsCollision(const AABB& aabb, const Segment& segment);
	static bool IsCollision(const AABB& aabb, const Ray& ray);
	static bool IsCollision(const AABB& aabb, const Line& line);
	static Matrix4x4 MakeOBBWorldMatrix(const OBB& obb);
	static bool IsCollision(const OBB& obb, const Sphere& sphere);
	static bool IsCollision(const Segment& segment, const OBB& obb);
	static bool IsCollision(const Ray& ray, const OBB& obb);
	static bool IsCollision(const Line& line, const OBB& obb);
	static bool IsCollision(const OBB& obb1, const OBB& obb2);
	static Quaternion Multiply(const Quaternion& lhs, const Quaternion& rhs);
	static Quaternion IdentityQuaternion();
	static Quaternion Conjugate(const Quaternion& quaternion);
	static float Norm(const Quaternion& quaternion);
	static Quaternion Normalize(const Quaternion& quaternion);
	static Quaternion Inverse(const Quaternion& quaternion);
	static Quaternion MakeRotateAxisAngleQuaternion(const Vector3& axis, float angle);
	static Vector3 RotateVector(const Vector3& vector, const Quaternion& quaternion);
	static Matrix4x4 MakeRotateMatrix(const Quaternion& quaternion);
	static Quaternion DirectionToDirection(const Vector3& from, const Vector3& to);
	static Quaternion Slerp(const Quaternion& q0, const Quaternion& q1, float t);
	static Vector2 Bezier(const Vector2& p0, const Vector2& p1, const Vector2& p2, float t);
	static Vector2 BezierDerivative(const Vector2& p0, const Vector2& p1, const Vector2& p2, float t);
};
