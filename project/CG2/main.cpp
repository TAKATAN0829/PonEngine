#include <Windows.h>
#include "D3DResourceLeakChecker.h"
#include "MyGame.h"
#include <memory>

//=================================================================================================//
// エントリーポイント

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// リークチェッカー
	D3DResourceLeakChecker leakCheck;

	std::unique_ptr<Framework> game = std::make_unique<MyGame>();

	game->Run();

	return 0;
}
