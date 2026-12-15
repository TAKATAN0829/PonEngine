#pragma once

// Windows
#include <Windows.h>

// DXC
#include <dxcapi.h>

// WRL
#include <wrl.h>

using Microsoft::WRL::ComPtr;

// C++
#include <string>

class ShaderCompiler {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize ();

	//===========================================//
	// ShaderCompile
	//===========================================//

	ComPtr<IDxcBlob> CompileShader (const std::wstring& filePath, const wchar_t* profile);

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize ();

private:

	//===========================================//
	// DxcUtils
	//===========================================//

	ComPtr<IDxcUtils> dxcUtils_ = nullptr;

	//===========================================//
	// DxcCompiler
	//===========================================//

	ComPtr<IDxcCompiler3> dxcCompiler_ = nullptr;

	//===========================================//
	// IncludeHandler
	//===========================================//

	ComPtr<IDxcIncludeHandler> includeHandler_ = nullptr;
};