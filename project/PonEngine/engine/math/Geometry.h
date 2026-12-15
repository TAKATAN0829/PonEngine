#pragma once

#include "Vector3.h"

//=================================================================================================//
// 直線・半直線・線分（diffは終点ではなく方向と長さ）

struct Line {
	Vector3 origin;
	Vector3 diff;
};

struct Ray {
	Vector3 origin;
	Vector3 diff;
};

struct Segment {
	Vector3 origin;
	Vector3 diff;
};

//=================================================================================================//
// 衝突判定に使う形状

struct Triangle {
	Vector3 vertices[3];
};

struct Plane {
	Vector3 normal;
	float distance;
};

struct Sphere {
	Vector3 center;
	float radius;
};

struct OBB {
	Vector3 center;
	Vector3 orientations[3]; // 互いに直交する単位ベクトル
	Vector3 size; // 中心から各面までの距離（半サイズ）
};

//=================================================================================================//
// 球面座標と回転

struct Spherical {
	float radius;
	float theta;
	float phi;
};

struct Quaternion {
	float x;
	float y;
	float z;
	float w;
};
