#pragma once

#include <cstdint>
#include <wrl.h>
#include <d3d12.h>

class DirectXCommon;
class SrvManager;

class RendererTexture {
public:
	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, uint32_t width, uint32_t height);

	//===========================================//
	// 描画処理
	//===========================================//

	// DirectXCommon::PreDraw()の後に呼ぶ。
	// 前処理
	void PreDraw();

	// 読み取り可能な状態へ戻し、描画先をバックバッファへ戻す。
	// 後処理
	void PostDraw();

	//===========================================//
	// 終了処理
	//===========================================//

	// GPUによる使用が完了してから呼ぶ。
	void Finalize();

	//===========================================//
	// 表示用ハンドル取得
	//===========================================//

	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle() const { return gpuHandle_; }

private:

	//===========================================//
	// 描画機能
	//===========================================//

	DirectXCommon* dxCommon_;
	SrvManager* srvManager_;

	//===========================================//
	// 描画先
	//===========================================//

	Microsoft::WRL::ComPtr<ID3D12Resource> texture_;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvHeap_;
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_;

	//===========================================//
	// 画像としての読み取り
	//===========================================//

	uint32_t srvIndex_;
	D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle_;

	//===========================================//
	// 深度バッファ
	//===========================================//

	Microsoft::WRL::ComPtr<ID3D12Resource> depthResource_;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap_;
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_;

	//===========================================//
	// 描画範囲
	//===========================================//

	D3D12_VIEWPORT viewport_;
	D3D12_RECT scissorRect_;
	float clearColor_[4];
};

