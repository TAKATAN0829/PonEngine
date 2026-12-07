#include <Windows.h>
#include "D3DResourceLeakChecker.h"
#include "Game.h"

//=================================================================================================//
// エントリーポイント

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// リークチェッカー
	D3DResourceLeakChecker leakCheck;
	
	Framework* game = new Game;

	game->Run();

	delete game;

	return 0;
}
