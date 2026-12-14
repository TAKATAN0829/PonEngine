#pragma once

#include "GameObject.h"

// シーンごとに所有する。Createで返したポインタは破棄予約の反映まで有効。
class GameObjectManager {
public:
	~GameObjectManager();

	GameObject* Create(const std::string& name);
	GameObject* Find(const std::string& name) const;
	void Update(float deltaTime);
	void Draw();
	void Finalize();

private:
	std::vector<std::unique_ptr<GameObject>> objects_;
	bool finalizing_ = false;
};
