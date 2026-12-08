#include "ModelManager.h"

// 自作
#include "ModelCommon.h"

//=================================================================================================//
// インスタンス取得

ModelManager* ModelManager::GetInstance() {

	static ModelManager instance;

	return &instance;
}

//=================================================================================================//
// 初期化処理

void ModelManager::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager) {

	modelCommon_ = std::make_unique<ModelCommon>();

	modelCommon_->Initialize(dxCommon, srvManager);
}

//=================================================================================================//
// 終了処理

void ModelManager::Finalize() {

	models_.clear();

	modelCommon_.reset();
}

//=================================================================================================//
// モデルファイル読み込み

void ModelManager::LoadModel(const std::string& filePath) {

	if (models_.contains(filePath)) {

		return;
	}

	std::unique_ptr<Model> model = std::make_unique<Model>();

	model->Initialize(modelCommon_.get(), kDirectoryPath, filePath);

	models_.insert(std::make_pair(filePath, std::move(model)));
}

//=================================================================================================//
// モデル検索

Model* ModelManager::FindModel(const std::string& filePath) {

	if (models_.contains(filePath)) {

		return models_.at(filePath).get();
	}

	return nullptr;
}
