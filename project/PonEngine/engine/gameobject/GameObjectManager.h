#pragma once

#include "GameObject.h"
#include "PhysicsWorld.h"

// シーンごとに所有する。Createで返したポインタは破棄予約の反映まで有効。
class GameObjectManager {
public:
	GameObjectManager();
	~GameObjectManager();

	//===========================================//
	// 生成・名前検索
	//===========================================//

	GameObject* Create(const std::string& name);
	GameObject* Find(const std::string& name) const;

	//===========================================//
	// 更新・描画・終了処理
	//===========================================//

	void Update(float deltaTime);
	void Draw();
	void DrawImGui();
	void Finalize();

private:
	// シーン内のオブジェクトと物理空間
	std::vector<std::unique_ptr<GameObject>> objects_;
	PhysicsWorld physics_;
	bool isFinalizing_;
};
