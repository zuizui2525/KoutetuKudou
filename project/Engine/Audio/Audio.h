#pragma once
#include <xaudio2.h>
#include <wrl.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <string>
#include <vector>
#include <cassert>
#include "Engine/Audio/AudioStructs.h"

/// <summary>
/// XAudio2 および Media Foundation を用いた音声読み込み・再生・一時停止を統括するシングルトンクラス
/// </summary>
class Audio {
public:
    Audio();
    ~Audio();

    /// <summary>
    /// Audio のシングルトンインスタンスを取得します。
    /// </summary>
    static Audio* GetInstance();

    /// <summary>
    /// XAudio2 エンジンとマスターボイス・Media Foundation を初期化します。
    /// </summary>
    void Initialize();

    /// <summary>
    /// オーディオエンジンおよび関連リソースを終了・解放します。
    /// </summary>
    void Finalize();

    /// <summary>
    /// 再生中のすべての音声を一括一時停止します。
    /// </summary>
    void PauseAll();

    /// <summary>
    /// 一時停止中の音声再生を一括再開します。
    /// </summary>
    void ResumeAll();

    /// <summary>
    /// オーディオ全体が一時停止状態であるかを取得します。
    /// </summary>
    bool IsPaused() const { return isPaused_; }

    /// <summary>
    /// 指定パスの音声ファイル（.wav / .mp3 等）をメモリへ読み込みます。
    /// </summary>
    SoundData LoadSound(const std::string& filePath);

    /// <summary>
    /// 読み込み済みの SoundData を指定音量・ループ設定で再生します。
    /// </summary>
    void PlaySoundW(SoundData& soundData, float volume = 1.0f, bool loop = false);

    /// <summary>
    /// 指定 SoundData の再生を停止します。
    /// </summary>
    void StopSound(SoundData& soundData);

    /// <summary>
    /// 読み込み済みの SoundData バッファおよびソースボイスを解放します。
    /// </summary>
    void Unload(SoundData& soundData);

private:
    Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
    IXAudio2MasteringVoice* masterVoice_ = nullptr;
    bool isPaused_ = false;
};
