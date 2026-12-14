#pragma once

#include <memory>
#include <span>

class GameObject;

// シーン単位の物理空間。Jolt固有の型は実装ファイルだけで扱う。
class PhysicsWorld {
public:
	PhysicsWorld();
	~PhysicsWorld();

	//===========================================//
	// 更新処理
	//===========================================//

	void Update(std::span<const std::unique_ptr<GameObject>> objects, float deltaTime);

	//===========================================//
	// ボディの削除・物理空間の解放
	//===========================================//

	void Remove(GameObject& object);
	void Clear();

private:
	struct Impl;
	// 最初の有効なColliderを登録するときに確保する。
	std::unique_ptr<Impl> impl_;
};
