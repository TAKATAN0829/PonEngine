#pragma once

class GameObject;

// GameObjectが所有する機能。必要な処理だけ派生クラスで実装する。
class Component {
	friend class GameObject;

public:
	virtual ~Component() = default;

	// 追加時に所有者を設定してから呼ぶ。他の機能に依存する準備はStartで行う。
	virtual void Initialize() {}
	virtual void Start() {}
	virtual void Update(float deltaTime) { (void)deltaTime; }
	virtual void LateUpdate(float deltaTime) { (void)deltaTime; }
	virtual void Draw() {}
	virtual void Finalize() {}

	GameObject& GetGameObject() const { return *gameObject_; }

protected:
	GameObject* gameObject_ = nullptr;

private:
	bool started_ = false;
	bool removed_ = false;
};
