#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>

class EnemyAIScript;
class EnemyHealthScript;
class GameObject;
class LightComponent;
class LightManager;
class PlayerHealthScript;
class Scene;
class SkydomeScript;

/// <summary>
/// ホラー演出用ライティングを統括するディレクタースクリプト。
/// DrawRoute フェーズでは俯瞰視認性のため明るい環境を維持し、
/// Countdown / Play フェーズでは暗闇へフェードしてプレイヤーおよび敵の視線スポットライトのみを残します。
/// </summary>
class HorrorLightingControllerScript : public ScriptComponent {
public:
    /// <summary>
    /// 敵アーキタイプごとの視線スポットライト仕様
    /// </summary>
    struct EnemyLightProfile {
        Vector4 color;
        float intensity;
        float distance;
        float decay;
        float innerAngleDeg;
        float outerAngleDeg;
    };

    HorrorLightingControllerScript();
    ~HorrorLightingControllerScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnLateUpdate() override;
    void OnDestroy() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// ホラー暗闇ライティングの有効/無効を設定します。
    /// </summary>
    void SetHorrorLightingEnabled(bool enabled) { enableHorrorLighting_ = enabled; }

    /// <summary>
    /// ホラー暗闇ライティングが現在有効であるかを取得します。
    /// </summary>
    bool IsHorrorLightingEnabled() const { return enableHorrorLighting_; }

    /// <summary>
    /// 現在の暗闇適用度（0.0: 通常明所 〜 1.0: ホラー暗闇）を取得します。
    /// </summary>
    float GetDarknessFactor() const { return darknessFactor_; }

    /// <summary>
    /// 直近フレームで GPU へ登録した敵視線スポットライト数を取得します。
    /// </summary>
    int GetActiveEnemyLightCount() const { return activeEnemyLightCount_; }

private:
    /// <summary>
    /// 現在のシーンから環境制御対象およびプレイヤー参照を解決します。
    /// </summary>
    void ResolveSceneTargets(
        Scene* scene,
        LightComponent*& outDirLight,
        SkydomeScript*& outSkydome,
        GameObject*& outPlayerObj,
        PlayerHealthScript*& outPlayerHealth);

    /// <summary>
    /// フェーズに応じて暗闇適用度（darknessFactor_）を滑らかに補間更新します。
    /// </summary>
    void UpdateDarknessFactor();

    /// <summary>
    /// 平行光源・天球カラー・ポストプロセスビネットへ現在の暗闇適用度を反映します。
    /// </summary>
    void ApplyEnvironmentDarkness(LightComponent* dirLight, SkydomeScript* skydome);

    /// <summary>
    /// 最新のカメラおよび全敵姿勢から動的スポットライト・手元補助光を組み立てて LightManager へ登録します。
    /// </summary>
    void RebuildDynamicLights(Scene* scene, GameObject* playerObj, PlayerHealthScript* playerHealth);

    /// <summary>
    /// スタート／ゴール 3Dゲートを照らす動的ポイントライトを LightManager へ登録します。
    /// </summary>
    void SubmitGateLights(Scene* scene, LightManager* lightMgr);

    /// <summary>
    /// プレイヤー視点フラッシュライトおよび手持ち銃用補助光を LightManager へ登録します。
    /// </summary>
    void SubmitPlayerLights(
        LightManager* lightMgr,
        const Vector3& camPos,
        const Vector3& camForward,
        const Vector3& camRight,
        const Vector3& camUp,
        float flickerMul);

    /// <summary>
    /// 生存・可視・非ゴースト状態の敵から距離優先で視線スポットライトを登録します。
    /// </summary>
    void SubmitEnemySightLights(
        Scene* scene,
        LightManager* lightMgr,
        const Vector3& referencePos);

    /// <summary>
    /// 敵の種別に応じたスポットライトプロファイルを返します。
    /// </summary>
    static EnemyLightProfile ResolveEnemyLightProfile(const EnemyHealthScript* health);

    /// <summary>
    /// 被弾無敵中または幽霊接近時の不穏なフラッシュライト明滅係数を算出します。
    /// </summary>
    float ComputePlayerFlickerMultiplier(const PlayerHealthScript* playerHealth, bool hasNearbyGhost) const;

    /// <summary>
    /// 破棄時に動的ライトおよびビネット設定を安全に後始末します。
    /// </summary>
    void CleanupGlobalEffects();

private:
    // 暗闇フェード・共通しきい値定数
    static constexpr float kZero = 0.0f;
    static constexpr float kOne = 1.0f;
    static constexpr float kMinActiveDarkness = 0.001f;
    static constexpr float kDarknessFadeInSpeed = 0.045f;
    static constexpr float kDarknessFadeOutSpeed = 0.075f;
    static constexpr float kFrameTimeStepSec = 1.0f / 60.0f;

    // 暗闇環境既定定数（sRGB 出力で完全な闇になるようリニア値を極小〜0に設定）
    static constexpr Vector4 kDefaultNightMoonColor = { 0.25f, 0.35f, 0.55f, 1.0f };
    static constexpr float kDefaultNightAmbientIntensity = 0.0f;
    static constexpr Vector4 kDefaultNightSkydomeColor = { 0.001f, 0.0015f, 0.003f, 1.0f };
    static constexpr float kDefaultVignetteScale = 14.5f;
    static constexpr float kDefaultVignetteExponent = 1.20f;

    // 遠景ぼかし＆段階的暗闇フォグ既定定数（手前から薄い靄を段階的に重ね、遠方へ滑らかに溶かす）
    static constexpr Vector3 kDefaultDepthFogColor = { 0.002f, 0.003f, 0.006f };
    static constexpr float kDefaultDepthFogDensity = 0.96f;
    static constexpr float kDefaultDepthFogStart = 16.0f;
    static constexpr float kDefaultDepthFogEnd = 74.0f;
    static constexpr float kDefaultDepthBlurStart = 24.0f;
    static constexpr float kDefaultDepthBlurEnd = 72.0f;
    static constexpr float kDefaultDepthMaxBlurPx = 5.5f;

    // プレイヤー視線フラッシュライト既定定数（周囲の闇を保ちつつ、照らした先をクッキリ視認できる懐中電灯設定）
    static constexpr Vector4 kDefaultPlayerLightColor = { 0.96f, 0.92f, 0.84f, 1.0f };
    static constexpr float kDefaultPlayerLightIntensity = 2.10f;
    static constexpr float kDefaultPlayerLightDistance = 62.0f;
    static constexpr float kDefaultPlayerLightDecay = 1.20f;
    static constexpr float kDefaultPlayerInnerAngleDeg = 8.5f;
    static constexpr float kDefaultPlayerOuterAngleDeg = 21.0f;
    static constexpr float kDefaultPlayerOffsetRight = 0.14f;
    static constexpr float kDefaultPlayerOffsetUp = -0.08f;
    static constexpr float kDefaultPlayerOffsetForward = 0.05f;

    // 手持ち銃の黒潰れ防止用・手元極小点光源定数
    static constexpr float kDefaultGunFillIntensity = 0.22f;
    static constexpr float kDefaultGunFillRadius = 1.15f;
    static constexpr float kDefaultGunFillDecay = 2.4f;
    static constexpr float kGunFillOffsetRight = 0.22f;
    static constexpr float kGunFillOffsetUp = -0.18f;
    static constexpr float kGunFillOffsetForward = 0.32f;

    // スタート／ゴール 3Dゲート照明用ポイントライト定数
    static constexpr Vector4 kStartGateLightColor = { 0.24f, 1.0f, 0.56f, 1.0f };
    static constexpr Vector4 kGoalGateLightColor = { 1.0f, 0.22f, 0.26f, 1.0f };
    static constexpr float kStartGateLightHeight = 5.0f;
    static constexpr float kStartGateLightOffsetZ = 2.0f;
    static constexpr float kStartGateLightRadius = 24.0f;
    static constexpr float kStartGateLightDecay = 1.35f;
    static constexpr float kStartGateLightIntensityDraw = 1.9f;
    static constexpr float kStartGateLightIntensityPlay = 3.6f;
    static constexpr float kGoalGateLightFrontHeight = 6.2f;
    static constexpr float kGoalGateLightFrontOffsetZ = -2.4f;
    static constexpr float kGoalGateLightCrownHeight = 9.8f;
    static constexpr float kGoalGateLightCrownOffsetZ = 1.6f;
    static constexpr float kGoalGateLightRadius = 30.0f;
    static constexpr float kGoalGateLightCrownRadius = 26.0f;
    static constexpr float kGoalGateLightDecay = 1.25f;
    static constexpr float kGoalGateLightIntensityDraw = 2.4f;
    static constexpr float kGoalGateLightIntensityPlay = 4.8f;
    static constexpr float kGoalGateCrownIntensityRatio = 0.78f;
    static constexpr float kGateLightPulseSpeed = 2.8f;
    static constexpr float kGateLightPulseBase = 0.86f;
    static constexpr float kGateLightPulseAmp = 0.14f;

    // 敵視線スポットライト共通定数
    static constexpr float kDefaultEnemyIntensityMul = 1.0f;
    static constexpr float kDefaultEnemyDistanceMul = 1.0f;
    static constexpr float kEnemyEyeUpOffsetRatio = 0.25f;
    static constexpr float kEnemyEyeForwardOffsetRatio = 0.55f;
    static constexpr float kEnemyDownedIntensityMul = 0.42f;
    static constexpr float kEnemySpawnLightStartProgress = 0.62f;
    static constexpr float kEnemySpawnLightMinMul = 0.12f;
    static constexpr float kEnemyChargePulseBase = 1.15f;
    static constexpr float kEnemyChargePulseAmp = 0.22f;
    static constexpr float kEnemyChargePulseFreq = 18.0f;

    // フラッシュライト明滅演出定数
    static constexpr float kGhostFlickerRadius = 12.0f;
    static constexpr float kFlickerMinMultiplier = 0.58f;
    static constexpr float kFlickerHitAmp = 0.28f;
    static constexpr float kFlickerGhostAmp = 0.16f;
    static constexpr float kFlickerPrimaryFreq = 37.0f;
    static constexpr float kFlickerSecondaryFreq = 61.0f;

    // 有効フラグ・現在状態
    bool enableHorrorLighting_ = true;
    bool enableVignette_ = true;
    bool enableDepthFogBlur_ = true;
    bool enablePlayerFlicker_ = true;
    bool enableEnemyLights_ = true;
    bool isOriginalEnvSaved_ = false;
    bool isVignetteOwned_ = false;
    bool isDepthFogBlurOwned_ = false;
    bool isClearColorOwned_ = false;
    int origClearColorMode_ = 0;

    float darknessFactor_ = 0.0f;
    float effectTimerSec_ = 0.0f;
    int activeEnemyLightCount_ = 0;

    // 元の環境設定退避（DrawRoute 復帰用）
    Vector4 origDirLightColor_ = { 1.0f, 0.98f, 0.95f, 1.0f };
    float origDirLightIntensity_ = 1.5f;
    Vector4 origSkydomeColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 調整可能パラメータ（暗闇環境）
    Vector4 nightMoonColor_ = kDefaultNightMoonColor;
    float nightAmbientIntensity_ = kDefaultNightAmbientIntensity;
    Vector4 nightSkydomeColor_ = kDefaultNightSkydomeColor;
    float vignetteScale_ = kDefaultVignetteScale;
    float vignetteExponent_ = kDefaultVignetteExponent;

    // 調整可能パラメータ（遠景ぼかし＆暗闇フォグ）
    Vector3 depthFogColor_ = kDefaultDepthFogColor;
    float depthFogDensity_ = kDefaultDepthFogDensity;
    float depthFogStart_ = kDefaultDepthFogStart;
    float depthFogEnd_ = kDefaultDepthFogEnd;
    float depthBlurStart_ = kDefaultDepthBlurStart;
    float depthBlurEnd_ = kDefaultDepthBlurEnd;
    float depthMaxBlurPx_ = kDefaultDepthMaxBlurPx;

    // 調整可能パラメータ（プレイヤー視線ライト＆手元補助光）
    Vector4 playerLightColor_ = kDefaultPlayerLightColor;
    float playerLightIntensity_ = kDefaultPlayerLightIntensity;
    float playerLightDistance_ = kDefaultPlayerLightDistance;
    float playerLightDecay_ = kDefaultPlayerLightDecay;
    float playerInnerAngleDeg_ = kDefaultPlayerInnerAngleDeg;
    float playerOuterAngleDeg_ = kDefaultPlayerOuterAngleDeg;
    float playerOffsetRight_ = kDefaultPlayerOffsetRight;
    float playerOffsetUp_ = kDefaultPlayerOffsetUp;
    float playerOffsetForward_ = kDefaultPlayerOffsetForward;
    float gunFillIntensity_ = kDefaultGunFillIntensity;
    float gunFillRadius_ = kDefaultGunFillRadius;

    // 調整可能パラメータ（敵視線ライト全体倍率）
    float enemyLightIntensityMul_ = kDefaultEnemyIntensityMul;
    float enemyLightDistanceMul_ = kDefaultEnemyDistanceMul;
};
