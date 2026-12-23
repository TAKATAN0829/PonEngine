#include "Transform.h"

//=================================================================================================//
// 生成時の状態設定

Transform::Transform() {
	local_ = {
		{1.0f, 1.0f, 1.0f},
		{0.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 0.0f}
	};
	worldMatrix_ = MathUtility::MakeIdentity4x4();
	parent_ = nullptr;
}

//=================================================================================================//
// 更新処理

void Transform::UpdateMatrix() {

	Matrix4x4 localMatrix = MathUtility::MakeAffineMatrix(local_.scale, local_.rotate, local_.translate);

	if (parent_) {
		worldMatrix_ = MathUtility::Multiply(localMatrix, parent_->worldMatrix_);
	} else {
		worldMatrix_ = localMatrix;
	}
}