#include "ResourceManager.h"

// LogSystem
#include "LogSystem.h"

// C++
#include <cassert>
#include <string>
#include <vector>
#include "DirectXTex/d3dx12.h"

using Microsoft::WRL::ComPtr;

//=================================================================================================//
// BufferResourceを作る

ComPtr<ID3D12Resource>
ResourceManager::CreateBufferResource (ID3D12Device* device, size_t sizeInBytes, const char* resourceName) {

	//===========================================//
	// UploadHeap設定
	//===========================================//

	D3D12_HEAP_PROPERTIES uploadHeapProperties{};

	uploadHeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;

	//===========================================//
	// Resource設定
	//===========================================//

	D3D12_RESOURCE_DESC resourceDesc{};

	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	resourceDesc.Width = sizeInBytes;
	resourceDesc.Height = 1;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	//===========================================//
	// Resource生成
	//===========================================//

	ComPtr<ID3D12Resource> resource = nullptr;

	HRESULT hr = device->CreateCommittedResource (
		&uploadHeapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS (&resource));

	assert (SUCCEEDED (hr));

	LogSystem::Log (std::string (resourceName) + " is Generated!!\n");

	return resource;
}

//=================================================================================================//
// TextureResourceを作る

ComPtr<ID3D12Resource>
ResourceManager::CreateTextureResource (ID3D12Device* device, const DirectX::TexMetadata& metadata) {

	//===========================================//
	// Resource設定
	//===========================================//

	D3D12_RESOURCE_DESC resourceDesc{};

	resourceDesc.Width = UINT (metadata.width);
	resourceDesc.Height = UINT (metadata.height);
	resourceDesc.MipLevels = UINT16 (metadata.mipLevels);
	resourceDesc.DepthOrArraySize = UINT16 (metadata.arraySize);
	resourceDesc.Format = metadata.format;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION (metadata.dimension);

	//===========================================//
	// Heap設定
	//===========================================//

	D3D12_HEAP_PROPERTIES heapProperties{};

	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	//===========================================//
	// Resource生成
	//===========================================//

	ComPtr<ID3D12Resource> resource = nullptr;

	HRESULT hr = device->CreateCommittedResource (
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_COPY_DEST,
		nullptr,
		IID_PPV_ARGS (&resource));

	assert (SUCCEEDED (hr));

	return resource;
}

//=================================================================================================//
// TextureResourceにデータを転送

[[nodiscard]]
ComPtr<ID3D12Resource>
ResourceManager::UploadTextureData (
	const ComPtr<ID3D12Resource>& texture,
	const DirectX::ScratchImage& mipImages,
	ID3D12Device* device,
	ID3D12GraphicsCommandList* commandList) {

	//===========================================//
	// SubResource作成
	//===========================================//

	std::vector<D3D12_SUBRESOURCE_DATA> subresources;

	DirectX::PrepareUpload (
		device,
		mipImages.GetImages (),
		mipImages.GetImageCount (),
		mipImages.GetMetadata (),
		subresources);

	//===========================================//
	// IntermediateResourceのサイズ取得
	//===========================================//

	uint64_t intermediateSize = GetRequiredIntermediateSize (texture.Get (), 0, UINT (subresources.size ()));

	//===========================================//
	// IntermediateResource生成
	//===========================================//

	ComPtr<ID3D12Resource> intermediateResource = CreateBufferResource (device, intermediateSize, "intermediateResource");

	//===========================================//
	// Textureに転送
	//===========================================//

	UpdateSubresources (
		commandList,
		texture.Get (),
		intermediateResource.Get (),
		0,
		0,
		UINT (subresources.size ()),
		subresources.data ());

	//===========================================//
	// ResourceBarrier設定
	//===========================================//

	D3D12_RESOURCE_BARRIER barrier{};

	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;

	barrier.Flags =	D3D12_RESOURCE_BARRIER_FLAG_NONE;

	barrier.Transition.pResource = texture.Get ();

	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;

	barrier.Transition.StateAfter =	D3D12_RESOURCE_STATE_GENERIC_READ;

	//===========================================//
	// ResourceBarrierを張る
	//===========================================//

	commandList->ResourceBarrier (1, &barrier);

	return intermediateResource;
}
//=================================================================================================//
// 深度バッファを作る

ComPtr<ID3D12Resource> ResourceManager::CreateDepthStencilResource(
	ID3D12Device* device, uint32_t width, uint32_t height) {

	assert(device != nullptr);
	assert(width > 0 && height > 0);

	//===========================================//
	// 深度バッファ設定
	//===========================================//

	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	// DSV と深度読み取り用 SRV で同じメモリを共有する。
	resourceDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	// Heap設定
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	// ClearValue設定
	D3D12_CLEAR_VALUE clearValue{};
	clearValue.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;

	//===========================================//
	// 深度バッファ生成
	//===========================================//

	ComPtr<ID3D12Resource> resource;
	HRESULT result = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE,
		&clearValue,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(result));

	return resource;
}

//=================================================================================================//
// 描画先テクスチャを作る

ComPtr<ID3D12Resource> ResourceManager::CreateRenderTextureResource(
	ID3D12Device* device, uint32_t width, uint32_t height, const float* clearColor) {

	assert(device != nullptr);
	assert(width > 0 && height > 0);
	assert(clearColor != nullptr);

	//===========================================//
	// 描画先の設定
	//===========================================//

	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	resourceDesc.Width = width;
	resourceDesc.Height = height;
	resourceDesc.DepthOrArraySize = 1;
	resourceDesc.MipLevels = 1;
	resourceDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

	// Heap設定
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

	// クリア時に使う色を、生成時にも指定する。
	D3D12_CLEAR_VALUE clearValue{};
	clearValue.Format = resourceDesc.Format;
	for (uint32_t index = 0; index < 4; ++index) {
		clearValue.Color[index] = clearColor[index];
	}

	//===========================================//
	// 描画先の生成
	//===========================================//

	ComPtr<ID3D12Resource> resource;
	HRESULT result = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
		&clearValue,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(result));

	return resource;
}
