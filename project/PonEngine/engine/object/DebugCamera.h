#pragma once
#include "MathUtility.h"
#include "EngineStructs.h"
#include "Input.h"

class DebugCamera
{
public:
	//===========================================//
	// 初期化
	//===========================================//
	void Initialize(int32_t clientWidth, int32_t clientHeight);
	
	//===========================================//
	// 更新 
	//===========================================//
	void Update(Input* input);

	//===========================================//
	// Getter
	//===========================================//

	const Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix_; }
	const TransformData& GetTransform() const { return transform_; }
	const Matrix4x4& GetCameraMatrix()const { return cameraMatrix_; }

private:
	//===========================================//
	// 行列更新
	//===========================================//
	void UpdateMatrix();

private:
	Input* input_;

	TransformData transform_;
	Matrix4x4 cameraMatrix_;
	Matrix4x4 viewMatrix_;
	Matrix4x4 projectionMatrix_;
	Matrix4x4 viewProjectionMatrix_;

	int32_t clientWidth_;
	int32_t clientHeight_;

	float moveSpeed_;
	float rotateSpeed_;
};

