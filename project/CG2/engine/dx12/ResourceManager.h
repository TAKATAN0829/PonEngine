#pragma once

// Windows
#include <Windows.h>

// DirectX
#include <d3d12.h>

// DirectXTex
#include "DirectXTex/DirectXTex.h"

// WRL
#include <wrl.h>

// C++
#include <cstddef>
#include <cstdint>

class ResourceManager {
public:

	//===========================================//
	// BufferResourceを作る
	//===========================================//

	static Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource (ID3D12Device* device, size_t sizeInBytes, const char* resourceName);

	//===========================================//
	// TextureResourceを作る
	//===========================================//

	static Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource (ID3D12Device* device, const DirectX::TexMetadata& metadata);

	//===========================================//
	// TextureResourceにデータを転送
	//===========================================//

	[[nodiscard]]
	static Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData (
		const Microsoft::WRL::ComPtr<ID3D12Resource>& texture,
		const DirectX::ScratchImage& mipImages,
		ID3D12Device* device,
		ID3D12GraphicsCommandList* commandList);

	//===========================================//
	// 描画先テクスチャを作る
	//===========================================//

	static Microsoft::WRL::ComPtr<ID3D12Resource> CreateRenderTextureResource(
		ID3D12Device* device, uint32_t width, uint32_t height, const float* clearColor);

	//===========================================//
	// 深度バッファを作る
	//===========================================//

	static Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilResource(
		ID3D12Device* device, uint32_t width, uint32_t height);
};
