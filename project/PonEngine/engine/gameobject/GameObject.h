#pragma once

#include "Component.h"
#include "Transform.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

// 座標は全オブジェクトが持ち、描画や操作などの機能だけを追加する。
class GameObject {
	friend class GameObjectManager;

public:
	explicit GameObject(std::string name);
	~GameObject();

	const std::string& GetName() const { return name_; }
	Transform& GetTransform() { return transform_; }
	void SetActive(bool active) { isActive_ = active; }
	bool IsActive() const { return isActive_ && !isDead_; }
	void Destroy() { isDead_ = true; }
	bool IsDead() const { return isDead_; }

	//===========================================//
	// コンポーネントの追加・検索・削除
	//===========================================//

	// 同じ型の二重登録を防ぐ。返したポインタは削除後に保持しない。
	template<class T, class... Args>
	T* AddComponent(Args&&... args) {
		if (isDead_) {
			return nullptr;
		}
		if (T* existing = GetComponent<T>()) {
			return existing;
		}

		auto component = std::make_unique<T>(std::forward<Args>(args)...);
		T* result = component.get();
		component->gameObject_ = this;
		components_.push_back(std::move(component));
		// Initialize内からも自分を検索できるよう、先に登録する。
		static_cast<Component*>(result)->Initialize();
		return result;
	}

	template<class T>
	T* GetComponent() const {
		for (const auto& component : components_) {
			if (!component->isRemoved_) {
				if (auto* result = dynamic_cast<T*>(component.get())) {
					return result;
				}
			}
		}
		return nullptr;
	}

	template<class T>
	bool HasComponent() const { return GetComponent<T>() != nullptr; }

	template<class T>
	void RemoveComponent() {
		if (Component* component = GetComponent<T>()) {
			// 自分のUpdate中でも安全に削除できるよう、解放は更新後に行う。
			component->isRemoved_ = true;
		}
	}

private:
	void Start();
	void Update(float deltaTime);
	void LateUpdate(float deltaTime);
	void Draw();
	void DrawImGui();
	void RemoveDeletedComponents();

	//===========================================//
	// オブジェクトの状態
	//===========================================//

	std::string name_;
	Transform transform_;
	bool isActive_;
	bool isDead_;

	//===========================================//
	// コンポーネント
	//===========================================//

	std::vector<std::unique_ptr<Component>> components_;
	// フレーム開始後に追加した機能は次のフレームから動かす。
	size_t frameCount_;
};
