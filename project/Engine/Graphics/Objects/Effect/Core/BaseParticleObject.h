#pragma once
#include "Engine/Math/MathStructs.h"
#include "Engine/Math/Collision/CollisionStructs.h"
#include "Engine/Graphics/RenderStructs.h"
#include "Engine/Base/BaseResource.h"
#include "../Settings/EffectSetting.h"
#include <memory>
#include <vector>
#include <d3d12.h>
#include <wrl.h>
#include <random>
#include <list>
#include <string>
#include <algorithm>

/// <summary>
/// CPUパーティクル1粒分の状態（Transform・速度・時間変化パラメータ・現在色）構造体
/// </summary>
struct Particle {
    Transform transform;
    Vector3 velocity;
    Vector3 rotationVelocity;

    // 時間変化用のパラメータ
    Vector3 startScale;
    Vector3 endScale;
    Vector4 startColor;
    Vector4 endColor;

    Vector4 color; // 現在の色
    float lifeTime;
    float currentTime;
    float trailFrequencyTimer = 0.0f; // トレイル（火の粉）発生用の内部タイマー
    Vector4 inheritColor = { 0.0f, 0.0f, 0.0f, 0.0f }; // 子エフェクトに引き継ぐ色
};

/// <summary>
/// パーティクルエミッター（発生源）の位置・発生数・発生間隔を保持する構造体
/// </summary>
struct Emitter {
    Transform transform;
    uint32_t count;
    float frequency;
    float frequencyTime;
};

/// <summary>
/// 加速度場（領域内パーティクルへ加速度を与える範囲指定）構造体
/// </summary>
struct AcclerationField {
    Vector3 acceleration;
    AABB area;
};

/// <summary>
/// 2D/3D CPUパーティクルの共通ロジック（発生・更新・インスタンシング転送）を管理する基底クラス
/// </summary>
class BaseParticleObject : public Base3D {
public:
    virtual ~BaseParticleObject();

    /// <summary>エミッター・マテリアル・インスタンスバッファを初期化します。</summary>
    virtual void Initialize(int lightingMode = 0);
    /// <summary>パーティクルの発生・寿命・物理更新とインスタンスバッファ転送を行います。</summary>
    virtual void Update();
    /// <summary>ポーズ中に行列再計算のみを行います（粒子の時間は進めません）。</summary>
    void UpdateMatrices();
    /// <summary>派生クラスでパーティクルを描画します。</summary>
    virtual void Draw(const std::string& textureKey = "white", bool draw = true) = 0;

    /// <summary>エフェクト設定調整用のImGuiコントロールを描画します。</summary>
    void ImGuiControl(const std::string& name);

    /// <summary>指定座標・パラメータでワンショット発生させます。</summary>
    void EmitAt(uint32_t count, const EffectPlayParam& param);
    /// <summary>現在生存中のパーティクルをすべて即座に消去します。</summary>
    void ClearParticles();

    /// <summary>
    /// 全CPUパーティクル共通のカメラ距離フェード（遠距離になるほど闇・霧へ溶け込む減衰）を設定します。
    /// </summary>
    static void SetGlobalDistanceFade(float startDist, float endDist, float strength);

    /// <summary>エミッターのTransformへの参照を取得します。</summary>
    Transform& GetTransform() { return emitter_.transform; }
    /// <summary>エミッターの座標を設定します。</summary>
    void SetPosition(const Vector3& position) { emitter_.transform.translate = position; }
    /// <summary>連続発生（エミッター）モードの有効・無効を設定します。</summary>
    void SetEmitterMode(bool active) { setting_.isEmitter = active; }
    /// <summary>連続発生（エミッター）モードが有効かを返します。</summary>
    bool GetEmitterMode() const { return setting_.isEmitter; }
    /// <summary>エフェクト設定を丸ごと設定します。</summary>
    void SetSetting(const EffectSetting& setting) { setting_ = setting; }
    /// <summary>エフェクト設定への参照を取得します。</summary>
    EffectSetting& GetSettingRef() { return setting_; }
    /// <summary>エフェクト設定のconst参照を取得します。</summary>
    const EffectSetting& GetSetting() const { return setting_; }

protected:
    void CreateInstanceResource();
    Particle MakeNewParticle(std::mt19937& randomEngine, const EffectPlayParam& param);
    std::vector<Particle> Emit(const Emitter& emitter, std::mt19937& randomEngine);

    // メンバ変数
    Emitter emitter_{};
    AcclerationField accelerationFeild_;
    EffectSetting setting_{};

    // 数値管理
    UINT numMaxInstance_ = 1000;
    uint32_t numInstance_ = 0;

    // DX12リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Material* materialData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> instanceResource_;
    ParticleForGPU* instanceData_ = nullptr;

    // SRV
    UINT mySrvIndex_ = 0;
    bool isInitialized_ = false;
    D3D12_CPU_DESCRIPTOR_HANDLE instanceSrvHandleCPU_{};
    D3D12_GPU_DESCRIPTOR_HANDLE instanceSrvHandleGPU_{};

    // パーティクル・ランダム
    std::vector<Particle> particles_;
    std::random_device seedGenerator_;
    std::mt19937 randomEngine_;
    const float kDeltaTime_ = 1.0f / 60.0f;

    // ImGuiウィンドウの開閉状態
    bool isWindowOpen_ = false;

    // 全CPUパーティクル共通のカメラ距離フェード設定（Play中ホラー視界連動）
    static inline float sDistanceFadeStart_ = 11.0f;
    static inline float sDistanceFadeEnd_ = 34.0f;
    static inline float sDistanceFadeStrength_ = 0.0f;
};
