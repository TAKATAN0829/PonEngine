#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "EngineStructs.h"
#include "Object3d.h"
#include "ModelRenderer.h"

// ModelIdはuint64_t型として扱う
using ModelId = uint64_t;

// モデル1個の設定データを持つ。
struct ModelData {
	// 保存する名前
	ModelId id;
	std::string name;
	// 使用するファイル
	std::string modelFile;
	std::string textureFile;
	// パラメーター
	TransformData transform;
	Vector4 color;
	bool enableLighting;
	float shininess;
	bool useRootNodeMatrix;
};

// 配置したモデル1個。設定データと描画用オブジェクトを一緒に所有する。
struct ModelInstance {
	// MeshRendererの登録中だけ参照する。保存データには含めない。
	class GameObject* owner = nullptr;
	ModelData data;
	std::unique_ptr<Object3d> object;
};

/// <summary>
/// シーンに存在するModel一覧
/// </summary>
class ModelCollection {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(Object3dPipeline* object3dPipeline);

	//===========================================//
	// 更新・描画処理
	//===========================================//

	void Update(const Matrix4x4& viewProjectionMatrix);
	void Draw();

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize();

	//===========================================//
	// モデル追加
	//===========================================//

	ModelId AddModel(const std::string& name, const std::string& modelFile, const std::string& textureFile);

	//===========================================//
	// モデルを削除
	//===========================================//

	void RemoveModel(ModelId id);

	//===========================================//
	// モデル検索
	//===========================================//

	ModelInstance* FindModel(ModelId id);

	//===========================================//
	// モデル一覧の取得
	//===========================================//

	const std::vector<ModelInstance>& GetModels() const;

	//===========================================//
	// モデル一覧の置き換え
	//===========================================//

	void ReplaceModels(std::vector<ModelData> models);

	// 使用ファイルの変更をデータと描画へ反映する。
	void SetModelFiles(ModelId id, const std::string& modelFile, const std::string& textureFile);
private:

	//===========================================//
	// モデル一覧
	//===========================================//

	ModelRenderer renderer_;
	std::vector<ModelInstance> models_;
	ModelId nextId_;
};
