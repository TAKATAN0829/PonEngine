#include "Component.h"

//=================================================================================================//
// 生成時の状態設定

Component::Component() {
	// 派生クラスのInitializeより前から、所有者と開始・削除状態を参照できるようにする。
	gameObject_ = nullptr;
	isStarted_ = false;
	isRemoved_ = false;
}

//=================================================================================================//
// 初期化処理

void Component::Initialize() {}

void Component::Start() {}

//=================================================================================================//
// 更新処理

void Component::Update(float deltaTime) {
	(void)deltaTime;
}

void Component::LateUpdate(float deltaTime) {
	(void)deltaTime;
}

//=================================================================================================//
// 描画処理

void Component::Draw() {}

void Component::DrawImGui() {}

//=================================================================================================//
// 終了処理

void Component::Finalize() {}
