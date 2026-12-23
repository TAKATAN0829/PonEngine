#pragma once

// 自作
#include "EngineStructs.h"
#include "Material.h"

// DirectX
#include <d3d12.h>
#include <wrl.h>

// C++
#include <cstdint>
#include <string>

using Microsoft::WRL::ComPtr;

class ParticleRenderer;

class GPUParticle {
public:
	//===========================================//
	// エミッターのデータ
	//===========================================//

	struct EmitterSphere {
		EmitterSphere();
		Vector3 translate;
		float radius;
		uint32_t count;
		float frequency;
		float frequencyTime;
		uint32_t emit;
	};

	//===========================================//
	// 生成・終了処理
	//===========================================//

	explicit GPUParticle(ParticleRenderer* renderer, const std::string& texture);
	~GPUParticle();
	GPUParticle(const GPUParticle&) = delete;
	GPUParticle& operator=(const GPUParticle&) = delete;

	//===========================================//
	// 更新・描画処理
	//===========================================//

	void Simulate(float deltaTime);
	void Draw(const Matrix4x4& viewProjection, const Matrix4x4& camera);
	void DrawImGui();

	//===========================================//
	// Getter
	//===========================================//

	bool IsEnabled() const { return isEnabled_; }
	EmitterSphere& GetEmitter() { return emitter_; }

private:
	//===========================================//
	// 定数
	//===========================================//

	// 粒子の格納数
	static constexpr uint32_t kCapacity = 1024;

	//===========================================//
	// 描画と発生設定
	//===========================================//

	ParticleRenderer* renderer_;
	Material material_;
	EmitterSphere emitter_;
	bool isEnabled_;

	//===========================================//
	// GPUリソース
	//===========================================//

	ComPtr<ID3D12Resource> freeListIndex_;
	ComPtr<ID3D12Resource> freeList_;
	ComPtr<ID3D12Resource> particles_;
	ComPtr<ID3D12Resource> viewBuffer_;
	ComPtr<ID3D12Resource> emitterBuffer_;
	uint32_t srvIndex_;
	uint32_t uavIndex_;

	//===========================================//
	// 更新状態
	//===========================================//

	float time_;
	float elapsed_;
	bool isInitialized_;
};
