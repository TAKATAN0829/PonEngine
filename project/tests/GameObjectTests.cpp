// 描画デバイスを起動せず、フレーム境界での追加・削除と実行順を確認する。
#include "GameObjectManager.h"

#include <cassert>
#include <string>

namespace {
std::string events;

struct Recorder : Component {
	void Initialize() override { events += 'I'; }
	void Start() override { events += 'S'; }
	void Update(float dt) override {
		assert(dt == 0.5f);
		events += 'U';
	}
	void LateUpdate(float) override { events += 'L'; }
	void Draw() override { events += 'D'; }
	void Finalize() override { events += 'F'; }
};

struct Spawner : Component {
	explicit Spawner(GameObjectManager& manager) : manager_(manager) {}

	void Update(float) override {
		manager_.Create("Child")->AddComponent<Recorder>();
		gameObject_->AddComponent<Recorder>();
		gameObject_->RemoveComponent<Spawner>();
		assert(!gameObject_->HasComponent<Spawner>());
	}

	void LateUpdate(float) override { assert(false); }
	void Finalize() override { events += 'X'; }

	GameObjectManager& manager_;
};

struct DestroySelf : Component {
	void Update(float) override { gameObject_->Destroy(); }
	void LateUpdate(float) override { assert(false); }
	void Finalize() override { events += 'Y'; }
};
}

int main() {
	GameObjectManager manager;
	GameObject* player = manager.Create("Player");
	player->AddComponent<Spawner>(manager);
	manager.Update(0.5f);
	manager.Draw();
	assert(events == "IIX");

	// 追加したフレームには描画せず、次のフレームで全員のStartを先に呼ぶ。
	events.clear();
	manager.Update(0.5f);
	manager.Draw();
	assert(events == "SSUULLDD");
	assert(player->AddComponent<Recorder>() == player->GetComponent<Recorder>());

	// 一時停止中は有効なオブジェクトだけ描画する。
	events.clear();
	manager.Find("Child")->SetActive(false);
	manager.Update(0.0f);
	manager.Draw();
	assert(events == "D");

	events.clear();
	GameObject* child = manager.Find("Child");
	child->GetTransform().SetParent(&player->GetTransform());
	player->AddComponent<DestroySelf>();
	manager.Update(0.5f);
	manager.Draw();
	assert(events == "UYF");
	assert(manager.Find("Player") == nullptr);
	assert(child->GetTransform().GetParent() == nullptr);
	manager.Finalize();
	assert(events == "UYFF");
}
