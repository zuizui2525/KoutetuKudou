#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include <string>

/// <summary>
/// エフェクト発生・制御を担うコンポーネント (UnityライクなParticleSystem/ParticleEffect)
/// </summary>
class ParticleEffectComponent : public IComponent {
public:
    ParticleEffectComponent() = default;
    ~ParticleEffectComponent() override {
        Stop();
    }

    void Initialize() override {}
    void Update() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "ParticleEffect"; }

    /// <summary>指定エフェクトを現在位置＋オフセットで再生開始します。</summary>
    void Play();
    /// <summary>再生中のエフェクト放出を停止します。</summary>
    void Stop();

    /// <summary>再生対象のエフェクト名を取得します。</summary>
    const std::string& GetEffectName() const { return effectName_; }
    /// <summary>再生対象のエフェクト名を設定します。</summary>
    void SetEffectName(const std::string& name) { effectName_ = name; }

    /// <summary>オーナー位置からの発生ローカルオフセットを取得します。</summary>
    const Vector3& GetOffset() const { return offset_; }
    /// <summary>オーナー位置からの発生ローカルオフセットを設定します。</summary>
    void SetOffset(const Vector3& offset) { offset_ = offset; }

    /// <summary>ループ発生モードが有効であるかを取得します。</summary>
    bool IsLoop() const { return isLoop_; }
    /// <summary>ループ発生モードの有効・無効を設定します。</summary>
    void SetLoop(bool loop) { isLoop_ = loop; }

    /// <summary>初回更新時の自動再生が有効であるかを取得します。</summary>
    bool IsAutoPlay() const { return autoPlay_; }
    /// <summary>初回更新時の自動再生の有効・無効を設定します。</summary>
    void SetAutoPlay(bool autoPlay) { autoPlay_ = autoPlay; }

private:
    std::string effectName_ = "Hit";
    Vector3 offset_ = { 0.0f, 0.0f, 0.0f };
    bool isLoop_ = false;
    bool autoPlay_ = false;
    bool hasAutoPlayed_ = false;
};
