#include "Animator.h"
#include "Skeleton.h"

#include <algorithm>
#include <cmath>
#include <utility>

#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif

//=================================================================================================//
// 再生・停止処理

Animator::Animator() : animation_{}, time_(0.0f), isLooping_(false) {}

void Animator::Play(Animation animation, bool loop) {
	animation_ = std::move(animation);
	time_ = 0.0f;
	isLooping_ = loop;
}

void Animator::Stop() {
	animation_ = {};
	time_ = 0.0f;
}

//=================================================================================================//
// 再生時刻の更新

void Animator::Update(float deltaTime) {
	const float duration = animation_.duration;
	if (duration <= 0.0f) {
		return;
	}

	// ループ時は終端を超えた分を次の周回へ持ち越す。単発再生では最終姿勢を保つ。
	time_ += deltaTime;
	if (isLooping_) {
		time_ = std::fmod(time_, duration);
	} else {
		time_ = std::min(time_, duration);
	}
}

//=================================================================================================//
// 骨格へのアニメーション適用

void Animator::ApplyAnimation(Skeleton& skeleton) const {
	for (Joint& joint : skeleton.joints) {
		// 前のクリップの値を残さず、キーがない成分は初期姿勢に戻す。
		joint.transform = joint.initialTransform;
		const auto it = animation_.nodeAnimations.find(joint.name);
		if (it == animation_.nodeAnimations.end()) {
			continue;
		}

		// 再生時刻に合わせて拡縮・回転・移動を補間
		auto& pose = joint.transform;
		const NodeAnimation& node = it->second;
		if (!node.scale.empty()) {
			pose.scale = CalculateValue(node.scale, time_);
		}
		if (!node.rotate.empty()) {
			pose.rotate = CalculateValue(node.rotate, time_);
		}
		if (!node.translate.empty()) {
			pose.translate = CalculateValue(node.translate, time_);
		}
	}

}

#ifdef USE_IMGUI
//=================================================================================================//
// パラメーターの描画

void Animator::DrawImGui() {
	if (ImGui::TreeNode("Animator")) {
		if (animation_.duration > 0.0f) {
			ImGui::Checkbox("Loop", &isLooping_);
			ImGui::SliderFloat("Time (s)", &time_, 0.0f, animation_.duration);
		} else {
			ImGui::TextUnformatted("No animation");
		}
		ImGui::TreePop();
	}
}
#endif
