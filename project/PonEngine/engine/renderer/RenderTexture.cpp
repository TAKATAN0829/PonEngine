#include "RenderTexture.h"
#include "DirectXCommon.h"
#include "ResourceManager.h"
#include "SrvManager.h"

#include <cassert>
#include <utility>

//=================================================================================================//
// 初期化処理

void RenderTexture::Initialize(
	DirectXCommon* dxCommon, SrvManager* srvManager, uint32_t width, uint32_t height) {

	assert(dxCommon != nullptr && srvManager != nullptr);
	assert(width > 0 && height > 0);
	assert(width <= D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION);
	assert(height <= D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION);
	assert(texture_ == nullptr);
	dxCommon_ = dxCommon;
	srvManager_ = srvManager;
	ID3D12Device* device = dxCommon_->GetDevice();

	//===========================================//
	// 描画先
	//===========================================//

	// 背景色
	clearColor_[0] = 0.1f;
	clearColor_[1] = 0.25f;
	clearColor_[2] = 0.5f;
	clearColor_[3] = 1.0f;
	texture_ = ResourceManager::CreateRenderTextureResource(device, width, height, clearColor_);

	// RTVを置くHeap
	D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	heapDesc.NumDescriptors = 1;
	HRESULT result = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&rtvHeap_));
	assert(SUCCEEDED(result));
	rtvHandle_ = rtvHeap_->GetCPUDescriptorHandleForHeapStart();

	// 描き込み用の情報
	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
	rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	device->CreateRenderTargetView(texture_.Get(), &rtvDesc, rtvHandle_);

	//===========================================//
	// 画像としての読み取り
	//===========================================//

	srvIndex_ = srvManager_->Allocate();
	srvManager_->CreateSRVforTexture2D(srvIndex_, texture_.Get(), rtvDesc.Format, 1);
	gpuHandle_ = srvManager_->GetGPUDescriptorHandle(srvIndex_);

	//===========================================//
	// 深度バッファ
	//===========================================//

	depthResource_ = ResourceManager::CreateDepthStencilResource(device, width, height);
	// D24S8 のうち深度24ビットだけを t1 から読む。ステンシル8ビットは使わない。
	depthIndex_ = srvManager_->Allocate();
	srvManager_->CreateSRVforTexture2D(depthIndex_, depthResource_.Get(), DXGI_FORMAT_R24_UNORM_X8_TYPELESS, 1);
	depthHandle_ = srvManager_->GetGPUDescriptorHandle(depthIndex_);
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	result = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&dsvHeap_));
	assert(SUCCEEDED(result));
	dsvHandle_ = dsvHeap_->GetCPUDescriptorHandleForHeapStart();

	D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	device->CreateDepthStencilView(depthResource_.Get(), &dsvDesc, dsvHandle_);

	//===========================================//
	// 描画範囲
	//===========================================//

	viewport_ = {};
	viewport_.Width = static_cast<float>(width);
	viewport_.Height = static_cast<float>(height);
	viewport_.MaxDepth = 1.0f;
	scissorRect_ = {0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
}

//=================================================================================================//
// 描画前処理

void RenderTexture::PreDraw() {
	assert(texture_ != nullptr);
	ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

	// 読み取り用から描き込み用へ切り替える。
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = texture_.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	commandList->ResourceBarrier(1, &barrier);

	// 描画先と描画範囲を設定する。
	commandList->OMSetRenderTargets(1, &rtvHandle_, false, &dsvHandle_);
	commandList->RSSetViewports(1, &viewport_);
	commandList->RSSetScissorRects(1, &scissorRect_);
	commandList->ClearRenderTargetView(rtvHandle_, clearColor_, 0, nullptr);
	commandList->ClearDepthStencilView(dsvHandle_, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
}

//=================================================================================================//
// 描画後処理

void RenderTexture::PostDraw() {
	assert(texture_ != nullptr);

	// 描き込み用から、PixelShaderで読み取れる状態へ戻す。
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = texture_.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	dxCommon_->GetCommandList()->ResourceBarrier(1, &barrier);

	// ウィンドウの描画先と範囲を戻す。再クリアはしない。
	dxCommon_->SetBackBufferRenderTarget();
}

//=================================================================================================//
// 輪郭線を描く間だけ、深度書き込みからピクセルシェーダーの読み取りに切り替える。

void RenderTexture::TransitionDepth(bool read) {
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	auto& transition = barrier.Transition;
	transition.pResource = depthResource_.Get();
	transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	transition.StateBefore = D3D12_RESOURCE_STATE_DEPTH_WRITE;
	transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	if (!read) {
		std::swap(transition.StateBefore, transition.StateAfter);
	}
	dxCommon_->GetCommandList()->ResourceBarrier(1, &barrier);
}

//=================================================================================================//
// 終了処理

void RenderTexture::Finalize() {
	if (texture_ == nullptr) {
		return;
	}

	// カラーと深度のSRV解放
	srvManager_->Free(srvIndex_);
	srvManager_->Free(depthIndex_);
	depthHandle_ = {};

	// 描画リソースの解放
	texture_.Reset();
	rtvHeap_.Reset();
	depthResource_.Reset();
	dsvHeap_.Reset();

	// 描画状態のリセット
	rtvHandle_ = {};
	dsvHandle_ = {};
	gpuHandle_ = {};
	viewport_ = {};
	scissorRect_ = {};
	srvIndex_ = 0;
	dxCommon_ = nullptr;
	srvManager_ = nullptr;
}
