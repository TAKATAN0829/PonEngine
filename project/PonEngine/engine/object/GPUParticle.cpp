#include "GPUParticle.h"

#ifdef USE_IMGUI
#include "imgui/imgui.h"
#endif
#include "ParticleRenderer.h"
#include "DirectXCommon.h"
#include "ResourceManager.h"
#include "SrvManager.h"
#include "TextureManager.h"
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace {
	// GPUParticle.hlsli と同じ順序で配置する。
	struct ParticleCS {
		Vector3 translate;
		Vector3 scale;
		float lifeTime;
		Vector3 velocity;
		float currentTime;
		Vector4 color;
	};
	struct PerView {
		Matrix4x4 viewProjection;
		Matrix4x4 billboardMatrix;
	};
	static_assert(sizeof(ParticleCS) == 60);
	static_assert(sizeof(GPUParticle::EmitterSphere) == 32);

	// 定数バッファへの転送
	template<class T>
	void Upload(ID3D12Resource* buffer, const T& data) {
		static_assert(sizeof(T) <= 256);
		void* mapped = nullptr;
		if (FAILED(buffer->Map(0, nullptr, &mapped))) {
			throw std::runtime_error("GPU particle upload failed");
		}
		std::memcpy(mapped, &data, sizeof(T));
		buffer->Unmap(0, nullptr);
	}
}

//=================================================================================================//
// エミッターの初期値

GPUParticle::EmitterSphere::EmitterSphere() {
	translate = {};
	radius = 1.f;
	count = 10;
	frequency = 0.5f;
	frequencyTime = 0.f;
	emit = 0;
}

//=================================================================================================//
// 生成処理

GPUParticle::GPUParticle(ParticleRenderer* renderer, const std::string& texture)
	: renderer_(renderer) {
	//===========================================//
	// 更新状態の初期化
	//===========================================//

	isEnabled_ = true;
	srvIndex_ = 0;
	uavIndex_ = 0;
	time_ = 0.f;
	elapsed_ = 0.f;
	isInitialized_ = false;

	//===========================================//
	// GPUリソースの生成
	//===========================================//


	renderer_->PrepareGPU();
	auto dx = renderer_->GetDxCommon();
	auto device = dx->GetDevice();
	auto srv = renderer_->GetSrvManager();

	// マテリアルと定数バッファ
	material_.Initialize(dx, srv);
	material_.SetTextureIndex(TextureManager::GetInstance()->Load(texture));
	viewBuffer_ = ResourceManager::CreateBufferResource(device, 256, "particleView");
	emitterBuffer_ = ResourceManager::CreateBufferResource(device, 256, "particleEmitter");

	// 粒子データ用バッファ
	D3D12_HEAP_PROPERTIES heap{};
	heap.Type = D3D12_HEAP_TYPE_DEFAULT;
	D3D12_RESOURCE_DESC desc{};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = sizeof(ParticleCS) * kCapacity;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
	if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&particles_)))) {
		throw std::runtime_error("GPU particle allocation failed");
	}

	// 空き番号の管理バッファ
	desc.Width = sizeof(int32_t);
	if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&freeListIndex_)))) {
		throw std::runtime_error("Particle counter allocation failed");
	}
	desc.Width = sizeof(uint32_t) * kCapacity;
	if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&freeList_)))) {
		throw std::runtime_error("Particle free list allocation failed");
	}

	// 同じ粒子配列を計算時はUAV、描画時はSRVで参照する。
	if (srv->IsFull()) {
		throw std::runtime_error("No particle SRV slot");
	}
	srvIndex_ = srv->Allocate();
	if (srv->IsFull()) {
		srv->Free(srvIndex_);
		throw std::runtime_error("No particle UAV slot");
	}
	uavIndex_ = srv->Allocate();
	srv->CreateSRVforStructuredBuffer(srvIndex_, particles_.Get(), kCapacity, sizeof(ParticleCS));
	D3D12_UNORDERED_ACCESS_VIEW_DESC uav{};
	uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
	uav.Buffer.NumElements = kCapacity;
	uav.Buffer.StructureByteStride = sizeof(ParticleCS);
	device->CreateUnorderedAccessView(particles_.Get(), nullptr, &uav, srv->GetCPUDescriptorHandle(uavIndex_));
}

//=================================================================================================//
// 終了処理

GPUParticle::~GPUParticle() {
	renderer_->GetSrvManager()->Free(srvIndex_);
	renderer_->GetSrvManager()->Free(uavIndex_);
}

//=================================================================================================//
// 更新処理

void GPUParticle::Simulate(float deltaTime) {
	if (deltaTime > 0.f) {
		elapsed_ += deltaTime;
	}
}

//=================================================================================================//
// 描画処理

void GPUParticle::Draw(const Matrix4x4& viewProjection, const Matrix4x4& camera) {
	auto cmd = renderer_->GetDxCommon()->GetCommandList();
	auto srv = renderer_->GetSrvManager();
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = particles_.Get();
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;

	if (!isInitialized_ || elapsed_ > 0.f) {
		// 初回のバッファは COMMON から UAV へ暗黙に昇格する。
		if (isInitialized_) {
			cmd->ResourceBarrier(1, &barrier);
		}

		// 計算パスの共通設定
		using Pass = ParticleRenderer::Pass;
		auto dispatch = [&](Pass pass) {
			renderer_->BeginGPUCompute(pass);
			cmd->SetComputeRootDescriptorTable(0, srv->GetGPUDescriptorHandle(uavIndex_));
			cmd->SetComputeRootConstantBufferView(1, emitterBuffer_->GetGPUVirtualAddress());

			// 経過時間とフレーム時間
			struct PerFrame {
				float time;
				float deltaTime;
			};
			PerFrame frame{ time_, elapsed_ };
			cmd->SetComputeRoot32BitConstants(2, 2, &frame, 0);
			cmd->SetComputeRootUnorderedAccessView(3, freeListIndex_->GetGPUVirtualAddress());
			cmd->SetComputeRootUnorderedAccessView(4, freeList_->GetGPUVirtualAddress());
			cmd->Dispatch(1, 1, 1);

			// 次の処理が粒子、カウンター、空き番号を読む前に書き込みを完了させる。
			D3D12_RESOURCE_BARRIER wait{};
			wait.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
			cmd->ResourceBarrier(1, &wait);
		};

		// 粒子の初期化
		if (!isInitialized_) {
			dispatch(Pass::Initialize);
			isInitialized_ = true;
		}
		if (elapsed_ > 0.f) {
			time_ += elapsed_;

			// 発生間隔の判定
			emitter_.frequencyTime += elapsed_;
			emitter_.emit = 0;
			if (emitter_.frequencyTime >= emitter_.frequency) {
				emitter_.emit = 1;
				if (emitter_.frequency > 0.f) {
					emitter_.frequencyTime = std::fmod(emitter_.frequencyTime, emitter_.frequency);
				} else {
					emitter_.frequencyTime = 0.f;
				}
			}

			// パーティクルの発生と移動
			Upload(emitterBuffer_.Get(), emitter_);
			if (emitter_.emit) {
				dispatch(Pass::Emit);
			}
			dispatch(Pass::Update);
			elapsed_ = 0.f;
		}

		// 描画用の読み取り状態へ切り替え
		std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
		cmd->ResourceBarrier(1, &barrier);
	}

	// ビルボード行列の転送
	PerView view{ viewProjection, camera };
	view.billboardMatrix.m[3][0] = 0.f;
	view.billboardMatrix.m[3][1] = 0.f;
	view.billboardMatrix.m[3][2] = 0.f;
	Upload(viewBuffer_.Get(), view);

	// インスタンス描画
	renderer_->PreDrawGPU();
	material_.Bind();
	srv->SetGraphicsRootDescriptorTable(1, srvIndex_);
	cmd->SetGraphicsRootConstantBufferView(3, viewBuffer_->GetGPUVirtualAddress());
	renderer_->Draw(kCapacity);
}

//=================================================================================================//
// パラメーターの描画

void GPUParticle::DrawImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("Settings")) {
		ImGui::PushID(this);
		ImGui::Separator();
		ImGui::Checkbox("GPU Particles", &isEnabled_);

		// エミッター設定
		auto& emitter = emitter_;
		ImGui::DragFloat3("GPU Position", &emitter.translate.x, 0.05f);
		ImGui::SliderFloat("GPU Radius", &emitter.radius, 0.f, 10.f);
		ImGui::SliderFloat("GPU Interval (s)", &emitter.frequency, 0.01f, 2.f);
		int count = static_cast<int>(emitter.count);
		if (ImGui::SliderInt("GPU Count", &count, 0, static_cast<int>(kCapacity), "%d", ImGuiSliderFlags_AlwaysClamp)) {
			emitter.count = static_cast<uint32_t>(count);
		}
		ImGui::PopID();
	}
	ImGui::End();
#endif
}
