#pragma once
#include "EngineStructs.h"
#include "Material.h"
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>

class ParticleRenderer;

class GPUParticle {
public:
	void DrawImGui();
	bool IsEnabled() const { return enabled_; }

	struct EmitterSphere {
		Vector3 translate{};
		float radius = 1.f;
		uint32_t count = 10;
		float frequency = 0.5f;
		float frequencyTime = 0.f;
		uint32_t emit = 0;
	};

	explicit GPUParticle(ParticleRenderer* renderer, const std::string& texture);
	~GPUParticle();
	GPUParticle(const GPUParticle&) = delete;
	GPUParticle& operator=(const GPUParticle&) = delete;

	EmitterSphere& GetEmitter() { return emitter_; }
	void Simulate(float deltaTime);
	void Draw(const Matrix4x4& viewProjection, const Matrix4x4& camera);

private:
	bool enabled_ = true;
	static constexpr uint32_t kCapacity = 1024;
	ParticleRenderer* renderer_;
	Material material_;
	EmitterSphere emitter_;
	Microsoft::WRL::ComPtr<ID3D12Resource> freeListIndex_, freeList_, particles_, viewBuffer_, emitterBuffer_;
	uint32_t srvIndex_{}, uavIndex_{};
	float time_{};
	float elapsed_{};
	bool initialized_{};
};
