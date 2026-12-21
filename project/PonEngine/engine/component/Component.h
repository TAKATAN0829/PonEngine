#pragma once

class GameObject;

// GameObjectが所有する機能。必要な処理だけ派生クラスで実装する。
class Component {
	friend class GameObject;

public:
	virtual ~Component() = default;

	//===========================================//
	// 初期化処理
	//===========================================//

	// 追加時に所有者を設定してから呼ぶ。他の機能に依存する準備はStartで行う。
	virtual void Initialize() {}
	virtual void Start() {}

	//===========================================//
	// 更新処理
	//===========================================//

	virtual void Update(float deltaTime) { (void)deltaTime; }

	// 全オブジェクトの更新と物理計算を終えてから呼ぶ。
	virtual void LateUpdate(float deltaTime) { (void)deltaTime; }

	//===========================================//
	// 描画処理
	//===========================================//

	virtual void Draw() {}

	// オブジェクトの項目を開いている間だけ呼ぶ。固有の設定がある場合に上書きする。
	virtual void DrawImGui() {}

	//===========================================//
	// 終了処理
	//===========================================//

	virtual void Finalize() {}

	//===========================================//
	// 状態と所有者の取得
	//===========================================//

	bool IsStarted() const { return started_; }
	GameObject& GetGameObject() const { return *gameObject_; }

protected:
	// 所有者はGameObject側で設定する。コンポーネントからは解放しない。
	GameObject* gameObject_ = nullptr;

private:
	// 開始済みかどうかと削除予約はGameObjectが管理する。
	bool started_ = false;
	bool removed_ = false;
};
