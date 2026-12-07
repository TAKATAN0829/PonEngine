#pragma once

#include "EditorSelection.h"
#include <string>
#include "DebugCamera.h"

class ModelCollection;

class Editor {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize();

	//===========================================//
	// 更新処理
	//===========================================//

	void Update(Input* input);

	//===========================================//
	// 描画処理
	//===========================================//

	void Draw(ModelCollection* models);

	//===========================================//
	// 射影行列取得
	//===========================================//

	const Matrix4x4& GetViewProjectionMatrix()const { return debugCamera_.GetViewProjectionMatrix(); }

	//===========================================//
	// カメラ行列取得
	//===========================================//

	const Matrix4x4& GetCameraMatrix()const { return debugCamera_.GetCameraMatrix(); }

	//===========================================//
	// 再生状態取得
	//===========================================//

	bool IsPlaying()const { return isPlaying_; }

private:

	//===========================================//
	// 編集対象
	//===========================================//

	ModelCollection* modelCollection_;
	EditorSelection selection_;

	//===========================================//
	// 保存・読み込み
	//===========================================//

	std::string fileStatus_;
	char fileName_[128];

	//===========================================//
	// Editor用編集カメラ
	//===========================================//

	DebugCamera debugCamera_;

	//===========================================//
	// 再生状態（true = 再生中/false = 停止）
	//===========================================//

	bool isPlaying_;
};
