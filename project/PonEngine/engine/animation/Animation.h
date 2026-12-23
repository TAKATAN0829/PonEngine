#pragma once

// 自作
#include "Geometry.h"
#include "Matrix4x4.h"

// C++
#include <map>
#include <string>
#include <vector>

//=================================================================================================//
// 定数

namespace AnimationConstants {
// 読み込み
inline constexpr double kDefaultTicksPerSecond = 25.0;
}

//=================================================================================================//
// キーフレーム

// 読み込み時に時刻を秒へ統一し、再生中はTimeManagerと同じ単位で扱う。
struct KeyframeVector3 {
	Vector3 value;
	float time;
};

struct KeyframeQuaternion {
	Quaternion value;
	float time;
};

//=================================================================================================//
// ノードごとのアニメーション

// 移動・回転・拡縮はキーの個数や時刻が異なるため、別々に保持する。
struct NodeAnimation {
	std::vector<KeyframeVector3> translate;
	std::vector<KeyframeQuaternion> rotate;
	std::vector<KeyframeVector3> scale;
};

struct Animation {
	float duration;	// アニメーション全体の尺
	std::map<std::string, NodeAnimation> nodeAnimations;
};

//=================================================================================================//
// 読み込み・補間計算

// 先頭のアニメーションを読み込む。読み込みに失敗した場合は空のデータを返す。
Animation LoadAnimationFile(const std::string& directoryPath, const std::string& filename);

Vector3 CalculateValue(const std::vector<KeyframeVector3>& keyframes, float time);
Quaternion CalculateValue(const std::vector<KeyframeQuaternion>& keyframes, float time);
