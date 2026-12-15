# Joltで箱と球を動かす

`project/Application/application/GameScene.cpp` の先頭に次のヘッダーを追加する。

```cpp
#include "Collider.h"
#include "Rigidbody.h"
```

`GameScene::Initialize` の中で、床と球を生成する。

```cpp
GameObject* floor = gameObjectManager_.Create("Floor");
floor->GetTransform().SetTranslate({ 0.0f, -0.5f, 0.0f });
floor->AddComponent<BoxCollider>()->SetSize({ 10.0f, 1.0f, 10.0f });

GameObject* ball = gameObjectManager_.Create("Ball");
ball->GetTransform().SetTranslate({ 0.0f, 3.0f, 0.0f });
ball->AddComponent<SphereCollider>()->SetRadius(0.5f);
ball->AddComponent<Rigidbody>()->SetMass(2.0f);
```

床の上面は高さ0で、球の中心は高さ約0.5で静止する。Colliderには描画機能がないため、画面に表示する場合は同じGameObjectにMeshRendererを追加する。

## 寸法と動き

- 親を持たないGameObjectに、箱か球のどちらか1つを付ける。複数ある場合は最初のColliderだけを使う。
- 位置は形状の中心。箱は全幅・高さ・奥行き、球は半径をワールド単位で指定する。描画用の拡縮を変えても判定サイズは変わらない。
- Colliderのみの場合は固定物になる。Rigidbodyの初期値は質量1kg、重力あり。`SetUseGravity(false)`で重力を切っても、それまでの速度は残る。
- 形状の寸法や質量を変えるとボディを作り直す。無効化した物体は物理空間から取り除く。いずれも以前の速度は引き継がない。

## 更新順

GameObjectManagerが全員のUpdateを呼んだ後でPhysicsWorldを更新する。物理演算は1/60秒刻み。1フレームで進める時間は最大0.2秒で、ポーズ中は進めない。計算結果をTransformに反映してからLateUpdateを呼ぶ。シーン側で物理更新を追加する必要はない。
