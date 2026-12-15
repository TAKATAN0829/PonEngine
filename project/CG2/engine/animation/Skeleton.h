#pragma once

#include "Model.h"

#include <cstdint>
#include <map>
#include <optional>

//=================================================================================================//
// 関節の姿勢と親子関係

struct Joint {
	QuaternionTransform initialTransform;
	QuaternionTransform transform;
	Matrix4x4 localMatrix;
	Matrix4x4 skeletonSpaceMatrix;

	std::string name;
	std::vector<int32_t> children;
	int32_t index;
	std::optional<int32_t> parent;
};

//=================================================================================================//
// モデル空間の骨格

struct Skeleton {
	int32_t root;
	std::map<std::string, int32_t> jointMap;
	std::vector<Joint> joints;
};

Skeleton CreateSkeleton(const Model::Node& rootNode);
void UpdateSkeleton(Skeleton& skeleton);
