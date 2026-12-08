#pragma once
#include <wrl.h>

using Microsoft::WRL::ComPtr;

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

class WinApp;

class Input {
public:

	//===========================================//
	// 初期化
	//===========================================//

	void Initialize(WinApp* winApp);

	//===========================================//
	// 更新
	//===========================================//

	void Update();

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize();

	//===========================================//
	// キー入力
	//===========================================//

	bool IsPressKey(BYTE keyNumber) const;

	bool IsReleaseKey(BYTE keyNumber) const;

	bool IsTriggerKey(BYTE keyNumber) const;

	bool IsReleaseTriggerKey(BYTE keyNumber) const;

private:

	//===========================================//
	// WinApp
	//===========================================//

	WinApp* winApp_ = nullptr;

	//===========================================//
	// DirectInput
	//===========================================//

	ComPtr<IDirectInput8> directInput_ = nullptr;

	//===========================================//
	// Keyboard
	//===========================================//

	ComPtr<IDirectInputDevice8> keyboard_ = nullptr;

	//===========================================//
	// Key
	//===========================================//

	BYTE key_[256] = {};

	BYTE preKey_[256] = {};
};