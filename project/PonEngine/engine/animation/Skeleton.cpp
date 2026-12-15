#include "Skeleton.h"

//=================================================================================================//
// ノード階層から関節を生成

namespace {

int32_t CreateJoint(const Model::Node& node, std::optional<int32_t> parent, Skeleton& skeleton) {
	// 親を先に登録し、行列更新時に配列の先頭から順に処理できるようにする。
	const int32_t index = static_cast<int32_t>(skeleton.joints.size());
	Joint& joint = skeleton.joints.emplace_back();
	joint.index = index;
	joint.parent = parent;
	joint.name = node.name;
	joint.initialTransform = node.transform;
	joint.transform = node.transform;
	joint.children.reserve(node.children.size());
	skeleton.jointMap.emplace(node.name, index);

	for (const auto& child : node.children) {
		const int32_t childIndex = CreateJoint(child, index, skeleton);
		// 再帰中に配列が再確保されるため、登録後は番号から親を引き直す。
		skeleton.joints[index].children.push_back(childIndex);
	}
	return index;
}

}

Skeleton CreateSkeleton(const Model::Node& rootNode) {
	Skeleton skeleton{};
	skeleton.root = CreateJoint(rootNode, std::nullopt, skeleton);
	UpdateSkeleton(skeleton);
	return skeleton;
}

//=================================================================================================//
// 骨格の行列更新

void UpdateSkeleton(Skeleton& skeleton) {
	for (Joint& joint : skeleton.joints) {
		const auto& pose = joint.transform;
		joint.localMatrix = MathUtility::MakeAffineMatrix(pose.scale, pose.rotate, pose.translate);

		// 親の変換を継承する。オブジェクトのワールド行列はまだ含めない。
		if (joint.parent) {
			const Joint& parent = skeleton.joints[*joint.parent];
			joint.skeletonSpaceMatrix = MathUtility::Multiply(joint.localMatrix, parent.skeletonSpaceMatrix);
		} else {
			joint.skeletonSpaceMatrix = joint.localMatrix;
		}
	}
}
