#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Audio/AudioStructs.h"
#include <string>

/// <summary>
/// 音声再生を担うコンポーネント (UnityライクなAudioSource)
/// </summary>
class AudioSourceComponent : public IComponent {
public:
    AudioSourceComponent();
    ~AudioSourceComponent() override;

    void Initialize() override;
    void Update() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "AudioSource"; }

    /// <summary>指定パスの音声ファイルを読み込みます。</summary>
    void Load(const std::string& filePath);
    /// <summary>読み込み済み音声の再生を開始します。</summary>
    void Play();
    /// <summary>再生中の音声を停止します。</summary>
    void Stop();

    /// <summary>設定されている音声ファイルパスを取得します。</summary>
    const std::string& GetFilePath() const { return filePath_; }
    /// <summary>再生対象となる音声ファイルパスを設定します。</summary>
    void SetFilePath(const std::string& path) { filePath_ = path; }

    /// <summary>再生音量（0.0〜1.0 目安）を取得します。</summary>
    float GetVolume() const { return volume_; }
    /// <summary>再生音量を設定します。</summary>
    void SetVolume(float volume);

    /// <summary>ループ再生が有効であるかを取得します。</summary>
    bool IsLoop() const { return isLoop_; }
    /// <summary>ループ再生の有効・無効を設定します。</summary>
    void SetLoop(bool loop) { isLoop_ = loop; }

    /// <summary>シーン開始時の自動再生が有効であるかを取得します。</summary>
    bool IsAutoPlay() const { return autoPlay_; }
    /// <summary>シーン開始時の自動再生の有効・無効を設定します。</summary>
    void SetAutoPlay(bool autoPlay) { autoPlay_ = autoPlay; }

    /// <summary>音声データの読み込みが完了しているかを取得します。</summary>
    bool IsLoaded() const { return isLoaded_; }

private:
    void UnloadSound();

private:
    std::string filePath_ = "";
    float volume_ = 1.0f;
    bool isLoop_ = false;
    bool autoPlay_ = false;

    SoundData soundData_{};
    bool isLoaded_ = false;
    bool hasAutoPlayed_ = false;
};
