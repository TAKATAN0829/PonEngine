#include "ModelCollection.h"
#include "GameObject.h"

#include <utility>

//=================================================================================================//
// 初期化処理

void ModelCollection::Initialize(Object3dPipeline* object3dPipeline) {
	renderer_.Initialize(object3dPipeline);
	models_.clear();
	nextId_ = 1;
}

//=================================================================================================//
// 終了処理

void ModelCollection::Finalize() {
	models_.clear();
	renderer_.Finalize();
}

//=================================================================================================//
// モデル追加

ModelId ModelCollection::AddModel(const std::string& name, const std::string& modelFile, const std::string& textureFile) {
	//===========================================//
	// モデルデータ
	//===========================================//

	ModelInstance model;
	model.data.id = nextId_;
	model.data.name = name;
	model.data.modelFile = modelFile;
	model.data.textureFile = textureFile;

	// 初期姿勢
	model.data.transform = {
		{1.0f, 1.0f, 1.0f},
		{0.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 0.0f}
	};

	// マテリアルの初期設定
	model.data.color = {1.0f, 1.0f, 1.0f, 1.0f};
	model.data.enableLighting = true;
	model.data.shininess = 40.0f;
	model.data.useRootNodeMatrix = true;

	//===========================================//
	// 一覧への登録
	//===========================================//

	renderer_.CreateObject(model);
	const ModelId id = model.data.id;
	models_.push_back(std::move(model));
	++nextId_;

	return id;
}

//=================================================================================================//
// モデル削除

void ModelCollection::RemoveModel(ModelId id) {
	for (auto model = models_.begin(); model != models_.end(); ++model) {
		if (model->data.id == id) {
			models_.erase(model);
			return;
		}
	}
}

//=================================================================================================//
// モデル検索

ModelInstance* ModelCollection::FindModel(ModelId id) {
	for (ModelInstance& model : models_) {
		if (model.data.id == id) {
			return &model;
		}
	}

	return nullptr;
}

//=================================================================================================//
// モデル一覧の取得

const std::vector<ModelInstance>& ModelCollection::GetModels() const {
	return models_;
}

//=================================================================================================//
// モデル一覧を置き換え

void ModelCollection::ReplaceModels(std::vector<ModelData> models) {
	std::vector<ModelInstance> instances;
	instances.reserve(models.size());
	ModelId nextId = 1;
	for (ModelData& data : models) {
		ModelInstance model;
		model.data = std::move(data);
		renderer_.CreateObject(model);
		if (model.data.id >= nextId) {
			nextId = model.data.id + 1;
		}
		instances.push_back(std::move(model));
	}

	// 全モデルの準備が済んでから、modelsの中身をmodels_に移す。
	models_ = std::move(instances);
	nextId_ = nextId;
}

//=================================================================================================//
// 使用ファイルの変更

void ModelCollection::SetModelFiles(ModelId id, const std::string& modelFile, const std::string& textureFile) {
	ModelInstance* model = FindModel(id);
	if (model == nullptr) {
		return;
	}
	if (model->data.modelFile == modelFile && model->data.textureFile == textureFile) {
		return;
	}
	model->data.modelFile = modelFile;
	model->data.textureFile = textureFile;
	renderer_.CreateObject(*model);
}

//=================================================================================================//
// 更新処理

void ModelCollection::Update(const Matrix4x4& viewProjectionMatrix) {
	// LateUpdateまでの移動結果を描画とシーン保存の両方に反映する。
	for (ModelInstance& model : models_) {
		if (model.owner) {
			Transform& transform = model.owner->GetTransform();
			model.data.transform = transform.GetLocalTransform();
			model.object->SetParent(transform.GetParent());
		}
	}
	renderer_.Update(models_, viewProjectionMatrix);
}

//=================================================================================================//
// 描画処理

void ModelCollection::Draw() {
	renderer_.Draw(models_);
}
