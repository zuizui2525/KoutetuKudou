#pragma once
#include <Windows.h>
#include <xaudio2.h>
#include <cstdint>
#include <vector>

/// <summary>
/// XAudio2 で再生する読み込み済み音声データ構造体
/// </summary>
struct SoundData {
    std::vector<BYTE> audioData;                // 音声データ本体
    WAVEFORMATEX wfex{};                        // フォーマット情報
    bool hasValidFormat = false;                // フォーマット情報初期化済みフラグ
    IXAudio2SourceVoice* sourceVoice = nullptr; // ソースボイス
};
