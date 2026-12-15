#pragma once

// Windows
#include <Windows.h>

// C++
#include <cstdint>
#include <vector>
#include <cassert>

// XAudio2
#include <xaudio2.h>

// WRL
#include <wrl.h>

using Microsoft::WRL::ComPtr;

//=================================================================================================//
// チャンクヘッダ

struct ChunkHeader {
	char id[4];
	int32_t size;
};

//=================================================================================================//
// RIFFヘッダチャンク

struct RiffHeader {
	ChunkHeader chunk;
	char type[4];
};

//=================================================================================================//
// FMTチャンク

struct FormatChunk {
	ChunkHeader chunk;
	WAVEFORMATEX fmt;
};

//=================================================================================================//
// 音声データ

struct SoundData {
	WAVEFORMATEX wfex;
	std::vector<BYTE> buffer;
};

class AudioSystem {
public:

	//===========================================//
	// 初期化処理
	//===========================================//

	void Initialize ();

	//===========================================//
	// 終了処理
	//===========================================//

	void Finalize ();

	//===========================================//
	// 音声読み込み
	//===========================================//

	SoundData SoundLoadFile (const char* filename);

	//===========================================//
	// 音声解放
	//===========================================//

	// 再生が終了してから解放する。
	void SoundUnload (SoundData* soundData);

	//===========================================//
	// 音声再生
	//===========================================//

	// 再生が終了するまでsoundDataを保持し、bufferを変更しない。
	void PlayWave (const SoundData& soundData);

private:

	//===========================================//
	// XAudio2
	//===========================================//

	ComPtr<IXAudio2> xAudio2_;

	//===========================================//
	// MasterVoice
	//===========================================//

	IXAudio2MasteringVoice* masterVoice_;

	// 再生用Voiceは終了処理で解放する。
	std::vector<IXAudio2SourceVoice*> sourceVoices_;
};