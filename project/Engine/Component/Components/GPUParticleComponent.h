#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include <string>
#include <memory>
#include <vector>

#include "Engine/Graphics/Objects/Effect/GPU/GPUParticleObject.h"
#include "Engine/Graphics/Text/TextShapeSampler.h"

/// <summary>
/// 各GameObjectに完全独立したGPUパーティクルエミッターを付与するコンポーネント。
/// オブジェクトプールパターンにより、毎フレームのVRAM再割り当てやGPUストールをゼロに抑えて高速動作します。
/// </summary>
class GPUParticleComponent : public IComponent {
public:
    // GPU パーティクル既定定数
    static constexpr uint32_t kDefaultComponentMaxParticles = 2048;
    static constexpr float kDefaultLaunchDuration = 0.75f;
    static constexpr uint32_t kFireworkBurstCount = 1024;
    static constexpr float kDefaultSpawnRate = 50.0f;
    static constexpr float kDefaultDeltaTime = 1.0f / 60.0f;

    GPUParticleComponent();
    ~GPUParticleComponent() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "GPUParticle"; }

    /// <summary>指定名の GPU パーティクルプリセットを適用します。</summary>
    void ApplyPreset(const std::string& presetName);

    /// <summary>指定粒子数のバースト放出を即座に実行します。</summary>
    void EmitBurst(uint32_t count);

    /// <summary>パーティクル放出を再生・再開します（旧 ParticleEffect 互換）。</summary>
    void Play();
    /// <summary>パーティクル放出を停止します（旧 ParticleEffect 互換）。</summary>
    void Stop();

    /// <summary>現在のエフェクト（プリセット）名を取得します（旧 ParticleEffect 互換）。</summary>
    const std::string& GetEffectName() const { return presetName_; }
    /// <summary>エフェクト（プリセット）名を設定します（旧 ParticleEffect 互換）。</summary>
    void SetEffectName(const std::string& name) { SetPresetName(name); }
    /// <summary>自動再生（ループ）が有効であるかを取得します（旧 ParticleEffect 互換）。</summary>
    bool IsAutoPlay() const { return IsLoop(); }
    /// <summary>自動再生（ループ）の有効・無効を設定します（旧 ParticleEffect 互換）。</summary>
    void SetAutoPlay(bool autoPlay) { SetLoop(autoPlay); }

    /// <summary>適用中のプリセット名を取得します。</summary>
    const std::string& GetPresetName() const { return presetName_; }
    /// <summary>プリセット名を設定して対応する設定を適用します。</summary>
    void SetPresetName(const std::string& name);

    /// <summary>使用するパーティクルテクスチャキーを取得します。</summary>
    const std::string& GetTextureKey() const { return textureKey_; }
    /// <summary>使用するパーティクルテクスチャキーを設定します。</summary>
    void SetTextureKey(const std::string& key) { textureKey_ = key; }

    /// <summary>オーナー位置からの放出ローカルオフセットを取得します。</summary>
    const Vector3& GetOffset() const { return offset_; }
    /// <summary>オーナー位置からの放出ローカルオフセットを設定します。</summary>
    void SetOffset(const Vector3& offset) { offset_ = offset; }

    /// <summary>毎フレーム自動放出が有効であるかを取得します。</summary>
    bool IsAutoSpawning() const { return isAutoSpawning_; }
    /// <summary>毎フレーム自動放出の有効・無効を設定します。</summary>
    void SetAutoSpawning(bool active);

    /// <summary>1秒あたりの粒子放出レートを取得します。</summary>
    float GetSpawnRate() const { return spawnRatePerSec_; }
    /// <summary>1秒あたりの粒子放出レートを設定します。</summary>
    void SetSpawnRate(float rate);

    /// <summary>描画ブレンドモードを取得します。</summary>
    ParticleBlendMode GetBlendMode() const { return blendMode_; }
    /// <summary>描画ブレンドモードを設定します。</summary>
    void SetBlendMode(ParticleBlendMode mode);

    /// <summary>ループ放出モードが有効であるかを取得します。</summary>
    bool IsLoop() const { return isLoop_; }
    /// <summary>ループ放出モードの有効・無効を設定します。</summary>
    void SetLoop(bool loop);

    /// <summary>非ループ時の定期バースト間隔（秒）を取得します。</summary>
    float GetBurstInterval() const { return burstInterval_; }
    /// <summary>非ループ時の定期バースト間隔（秒）を設定します。</summary>
    void SetBurstInterval(float interval) { burstInterval_ = interval; }

    /// <summary>1回のバーストで放出する粒子数を取得します。</summary>
    uint32_t GetBurstCount() const { return burstCount_; }
    /// <summary>1回のバーストで放出する粒子数を設定します。</summary>
    void SetBurstCount(uint32_t count) { burstCount_ = count; }

    /// <summary>粒子の最小寿命（秒）を取得します。</summary>
    float GetMinLifeTime() const { return minLifeTime_; }
    /// <summary>粒子の最小寿命（秒）を設定します。</summary>
    void SetMinLifeTime(float life);

    /// <summary>粒子の最大寿命（秒）を取得します。</summary>
    float GetMaxLifeTime() const { return maxLifeTime_; }
    /// <summary>粒子の最大寿命（秒）を設定します。</summary>
    void SetMaxLifeTime(float life);

    /// <summary>粒子に作用する重力加速度を取得します。</summary>
    float GetGravity() const { return gravity_; }
    /// <summary>粒子に作用する重力加速度を設定します。</summary>
    void SetGravity(float g);

    /// <summary>粒子の発生時カラー（RGBA）を取得します。</summary>
    const Vector4& GetStartColor() const { return startColor_; }
    /// <summary>粒子の発生時カラー（RGBA）を設定します。</summary>
    void SetStartColor(const Vector4& color);

    /// <summary>粒子の消滅時カラー（RGBA）を取得します。</summary>
    const Vector4& GetEndColor() const { return endColor_; }
    /// <summary>粒子の消滅時カラー（RGBA）を設定します。</summary>
    void SetEndColor(const Vector4& color);

    /// <summary>文字花火モードで展開する文字列を取得します。</summary>
    const std::string& GetFireworkText() const { return fireworkText_; }
    /// <summary>文字花火モードで展開する文字列を設定します。</summary>
    void SetFireworkText(const std::string& text) { fireworkText_ = text; }

    /// <summary>文字花火の打ち上げ高度（m）を取得します。</summary>
    float GetLaunchHeight() const { return launchHeight_; }
    /// <summary>文字花火の打ち上げ高度（m）を設定します。</summary>
    void SetLaunchHeight(float height) { launchHeight_ = height; }

    /// <summary>文字花火の展開文字スケールを取得します。</summary>
    float GetTextScale() const { return textScale_; }
    /// <summary>文字花火の展開文字スケールを設定します。</summary>
    void SetTextScale(float scale) { textScale_ = scale; }

    /// <summary>内部で保持している GPUParticleObject インスタンスを取得します。</summary>
    GPUParticleObject* GetParticleObject() { return particleObject_.get(); }

    /// <summary>共有オブジェクトプール内の全 GPUParticleObject を安全に解放します（終了時用）。</summary>
    static void ClearPool();

private:
    void AcquireParticleObject();
    void ReleaseParticleObject();

    std::unique_ptr<GPUParticleObject> particleObject_;
    std::string presetName_ = "BulletTrail";
    std::string textureKey_ = "circle";
    ParticleBlendMode blendMode_ = ParticleBlendMode::Add;
    Vector3 offset_ = { 0.0f, 0.0f, 0.0f };
    float spawnRatePerSec_ = kDefaultSpawnRate;
    bool isAutoSpawning_ = true;
    bool isLoop_ = true;
    float burstInterval_ = 2.0f;
    float burstTimer_ = 0.0f;
    uint32_t burstCount_ = 30;

    float minLifeTime_ = 0.6f;
    float maxLifeTime_ = 1.0f;
    float gravity_ = 2.2f;
    Vector4 startColor_ = { 1.0f, 0.8f, 0.2f, 1.0f };
    Vector4 endColor_ = { 1.0f, 0.1f, 0.0f, 0.0f };

    std::string fireworkText_ = "祝";
    float launchHeight_ = 30.0f;
    float textScale_ = 15.0f;

    enum class FireworkPhase {
        Idle,
        Launching,
        Exploded
    };

    FireworkPhase fireworkPhase_ = FireworkPhase::Idle;
    float launchProgress_ = 0.0f;
    float currentLaunchOffsetY_ = 0.0f;
    TextShapeSampler textSampler_;

    // オブジェクトプール
    static inline std::vector<std::unique_ptr<GPUParticleObject>> sParticlePool_;
};
