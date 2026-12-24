#include "AudioSystem.h"

#include "StringUtility.h"

// Media Foundation
#include <mfapi.h>
#include <mfidl.h>
#include <mferror.h>
#pragma comment(lib,"mfplat.lib")
#include <mfreadwrite.h>
#pragma comment(lib,"MfreadWrite.lib")
#pragma comment(lib,"mfuuid.lib")
#pragma comment(lib,"xaudio2.lib")

using Microsoft::WRL::ComPtr;

//=================================================================================================//
// 初期化処理

void AudioSystem::Initialize() {

	masterVoice_ = nullptr;
	sourceVoices_.clear();

	HRESULT result;

	//===========================================//
	// XAudio2生成
	//===========================================//

	result = XAudio2Create(&xAudio2_, 0, XAUDIO2_DEFAULT_PROCESSOR);

	assert(SUCCEEDED(result));

	//===========================================//
	// MasterVoice生成
	//===========================================//

	result = xAudio2_->CreateMasteringVoice(&masterVoice_);

	assert(SUCCEEDED(result));

	//===========================================//
	// MF初期化
	//===========================================//

	result = MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET);

	assert(SUCCEEDED(result));

}

//=================================================================================================//
// 終了処理

void AudioSystem::Finalize() {

	// 再生用Voiceを先に破棄し、波形データへの参照を終了する。
	for (IXAudio2SourceVoice* voice : sourceVoices_) {
		voice->DestroyVoice();
	}
	sourceVoices_.clear();

	//===========================================//
	// MasterVoice解放
	//===========================================//

	if (masterVoice_ != nullptr) {

		masterVoice_->DestroyVoice();

		masterVoice_ = nullptr;
	}

	//===========================================//
	// XAudio2解放
	//===========================================//

	xAudio2_.Reset();

	//===========================================//
	// MF終了
	//===========================================//

	HRESULT result;

	result = MFShutdown();

	assert(SUCCEEDED(result));
}

//=================================================================================================//
// 音声読み込み

SoundData AudioSystem::SoundLoadFile(const char* filename) {

	//===========================================//
	// 読み込み元の準備
	//===========================================//

	assert(filename != nullptr);
	std::wstring filePathW = StringUtility::ConvertString(std::string(filename));
	ComPtr<IMFSourceReader> reader;
	HRESULT result = MFCreateSourceReaderFromURL(filePathW.c_str(), nullptr, &reader);
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return {};
	}

	//===========================================//
	// PCM形式への変換設定
	//===========================================//

	ComPtr<IMFMediaType> pcmType;
	result = MFCreateMediaType(&pcmType);
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return {};
	}

	// 音声ストリームとPCM形式の指定
	result = pcmType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return {};
	}

	result = pcmType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return {};
	}

	// 読み込み形式の適用
	result = reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, pcmType.Get());
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return {};
	}

	// 変換後のメディア形式を取得
	ComPtr<IMFMediaType> outputType;
	result = reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, &outputType);
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return {};
	}

	// WAVEFORMATEXへの変換
	WAVEFORMATEX* waveFormat = nullptr;
	result = MFCreateWaveFormatExFromMFMediaType(outputType.Get(), &waveFormat, nullptr);
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return {};
	}

	SoundData soundData{};
	// このSoundDataが保持するのは、拡張情報を持たないPCM形式。
	if (waveFormat->wFormatTag != WAVE_FORMAT_PCM || waveFormat->cbSize != 0) {
		CoTaskMemFree(waveFormat);
		assert(false);
		return {};
	}
	soundData.wfex = *waveFormat;
	CoTaskMemFree(waveFormat);

	//===========================================//
	// 波形データ読み込み
	//===========================================//

	while (true) {
		ComPtr<IMFSample> sample;
		DWORD flags = 0;
		result = reader->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, nullptr, &sample);
		assert(SUCCEEDED(result));
		
		if (FAILED(result) || (flags & MF_SOURCE_READERF_ERROR) != 0 ||
			(flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0) {
			return {};
		}

		// サンプルを連続したバッファに変換
		if (sample != nullptr) {
			ComPtr<IMFMediaBuffer> mediaBuffer;
			result = sample->ConvertToContiguousBuffer(&mediaBuffer);
			assert(SUCCEEDED(result));
			if (FAILED(result)) {
				return {};
			}

			BYTE* data = nullptr; // データ読み取り用ポインタ
			DWORD currentLength = 0;
			// バッファ読み込み用にロック
			result = mediaBuffer->Lock(&data, nullptr, &currentLength);
			assert(SUCCEEDED(result));
			if (FAILED(result)) {
				return {};
			}
			// バッファの末尾にデータを追加
			soundData.buffer.insert(soundData.buffer.end(), data, data + currentLength);
			result = mediaBuffer->Unlock();
			assert(SUCCEEDED(result));
			if (FAILED(result)) {
				return {};
			}
		}

		if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) {
			break;
		}
	}

	return soundData;
}

//=================================================================================================//
// 音声解放

void AudioSystem::SoundUnload(SoundData* soundData) {

	soundData->buffer.clear();
	soundData->wfex = {};
}

//=================================================================================================//
// 音声再生

void AudioSystem::PlayWave(const SoundData& soundData) {

	if (soundData.buffer.empty() || soundData.buffer.size() > XAUDIO2_MAX_BUFFER_BYTES) {
		return;
	}

	// 再生が終わったVoiceを解放する。
	for (auto it = sourceVoices_.begin(); it != sourceVoices_.end();) {
		XAUDIO2_VOICE_STATE state{};
		(*it)->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
		if (state.BuffersQueued == 0) {
			(*it)->DestroyVoice();
			it = sourceVoices_.erase(it);
		} else {
			++it;
		}
	}

	HRESULT result;

	//===========================================//
	// SourceVoice生成
	//===========================================//

	IXAudio2SourceVoice* sourceVoice = nullptr;

	result = xAudio2_->CreateSourceVoice(&sourceVoice, &soundData.wfex);

	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		return;
	}

	//===========================================//
	// Buffer設定
	//===========================================//

	XAUDIO2_BUFFER buffer{};

	buffer.pAudioData = soundData.buffer.data();

	buffer.AudioBytes = static_cast<UINT32>(soundData.buffer.size());

	buffer.Flags = XAUDIO2_END_OF_STREAM;

	//===========================================//
	// Buffer送信
	//===========================================//

	result = sourceVoice->SubmitSourceBuffer(&buffer);
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		sourceVoice->DestroyVoice();
		return;
	}

	//===========================================//
	// 再生
	//===========================================//

	result = sourceVoice->Start();
	assert(SUCCEEDED(result));
	if (FAILED(result)) {
		sourceVoice->DestroyVoice();
		return;
	}
	sourceVoices_.push_back(sourceVoice);
}