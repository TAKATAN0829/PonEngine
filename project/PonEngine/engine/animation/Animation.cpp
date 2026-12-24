#include "Animation.h"
#include "MathUtility.h"

// Assimp
#include <assimp/Importer.hpp>
#include <assimp/scene.h>

// C++
#include <algorithm>
#include <cassert>
#include <cmath>
#include <filesystem>

//=================================================================================================//
// アニメーションの読み込み

Animation LoadAnimationFile(const std::string& directoryPath, const std::string& filename) {

	//===========================================//
	// 再生時間の取得
	//===========================================//

	Assimp::Importer importer;
	const auto path = std::filesystem::path(directoryPath) / filename;
	const aiScene* scene = importer.ReadFile(path.string(), 0);
	if (!scene || !scene->HasAnimations()) {
		return {};
	}

	const aiAnimation& source = *scene->mAnimations[0];
	// 周波数が未指定のファイルは1秒を25ティックとして扱う。
	double ticks = AnimationConstants::kDefaultTicksPerSecond;
	if (source.mTicksPerSecond > 0.0) {
		ticks = source.mTicksPerSecond;
	}
	Animation animation{};
	animation.duration = static_cast<float>(source.mDuration / ticks);
	if (!std::isfinite(animation.duration) || animation.duration <= 0.0f) {
		return {};
	}

	//===========================================//
	// ノードごとのキーフレーム取得
	//===========================================//

	for (unsigned int i = 0; i < source.mNumChannels; ++i) {
		const aiNodeAnim& channel = *source.mChannels[i];
		NodeAnimation& node = animation.nodeAnimations[channel.mNodeName.C_Str()];

		//==============//
		// 移動

		// モデルの頂点と同じくX軸を反転して左手座標系に揃える。
		node.translate.reserve(channel.mNumPositionKeys);
		for (unsigned int j = 0; j < channel.mNumPositionKeys; ++j) {
			const auto& key = channel.mPositionKeys[j];
			const auto& v = key.mValue;
			node.translate.push_back({ { -v.x, v.y, v.z }, static_cast<float>(key.mTime / ticks) });
		}

		//==============//
		// 回転

		// X軸の反転に合わせてQuaternionのY成分とZ成分を反転する。
		node.rotate.reserve(channel.mNumRotationKeys);
		for (unsigned int j = 0; j < channel.mNumRotationKeys; ++j) {
			const auto& key = channel.mRotationKeys[j];
			const auto& q = key.mValue;
			node.rotate.push_back({ { q.x, -q.y, -q.z, q.w }, static_cast<float>(key.mTime / ticks) });
		}

		//==============//
		// 拡縮

		node.scale.reserve(channel.mNumScalingKeys);
		for (unsigned int j = 0; j < channel.mNumScalingKeys; ++j) {
			const auto& key = channel.mScalingKeys[j];
			const auto& v = key.mValue;
			node.scale.push_back({ { v.x, v.y, v.z }, static_cast<float>(key.mTime / ticks) });
		}
	}
	return animation;
}

//=================================================================================================//
// 指定時刻の補間計算

namespace {

// 指定時刻を超える最初のキーを探す。同時刻のキーは最後の値を採用する。
template<class Key, class Interpolate>
auto Sample(const std::vector<Key>& keys, float time, Interpolate interpolate) {
	assert(!keys.empty());
	const auto next = std::upper_bound(keys.begin(), keys.end(), time,
		[](float t, const Key& key) { return t < key.time; });

	// 先頭・末尾のキーの範囲判定
	if (next == keys.begin()) {
		return keys.front().value;
	}
	if (next == keys.end()) {
		return keys.back().value;
	}

	// 前後のキーから補間値を計算
	const auto& previous = *(next - 1);
	const float t = (time - previous.time) / (next->time - previous.time);
	return interpolate(previous.value, next->value, t);
}

}

Vector3 CalculateValue(const std::vector<KeyframeVector3>& keyframes, float time) {
	return Sample(keyframes, time, MathUtility::Lerp);
}

Quaternion CalculateValue(const std::vector<KeyframeQuaternion>& keyframes, float time) {
	return Sample(keyframes, time, MathUtility::Slerp);
}
