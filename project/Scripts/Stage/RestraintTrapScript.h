#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapGimmickData.h"
#include <cstdint>
#include <memory>
#include <numbers>
#include <vector>

class GameObject;
class FlatRingObject;
class CylinderObject;
class RestraintRushSpawnerScript;

/// <summary>
/// ステージギミック：拘束停止円トラップ（Restraint Circle）
/// 自機の侵入検知・拘束タイマー制御・3Dホログラム檻描画を担当します。
/// （拘束連動エネミーラッシュ生成は同一オブジェクト上の RestraintRushSpawnerScript へ委譲）
/// </summary>
class RestraintTrapScript : public ScriptComponent {
public:
    /// <summary>
    /// 拘束停止円トラップの作動状態
    /// </summary>
    enum class TrapState {
        Armed,    // 待機中（侵入で発動）
        Active,   // 拘束発動中（エネルギー檻展開＆カウントダウン中）
        Disarmed  // 解除済み（制圧完了）
    };

    RestraintTrapScript();
    ~RestraintTrapScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void DrawTransparent() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// トラップを初期待機状態（Armed）へリセットします。
    /// </summary>
    void ResetTrap();

    /// <summary>
    /// 拘束停止円の侵入感知半径（m）を取得します。
    /// </summary>
    float GetTrapRadius() const { return trapRadius_; }

    /// <summary>
    /// 拘束停止円の侵入感知半径（m）を設定します。
    /// </summary>
    void SetTrapRadius(float radius) { trapRadius_ = radius; }

    /// <summary>
    /// 自動計算設定を反映した有効な拘束停止時間（秒）を取得します。
    /// </summary>
    float GetRestraintDurationSec() const { return GetEffectiveRestraintDurationSec(); }

    /// <summary>
    /// 手動指定時の拘束停止時間（秒）を設定します。
    /// </summary>
    void SetRestraintDurationSec(float seconds) { restraintDurationSec_ = seconds; }

    /// <summary>
    /// ラッシュ敵体数連動または手動設定に基づく最終的な拘束停止時間（秒）を算出します。
    /// </summary>
    float GetEffectiveRestraintDurationSec() const;

    /// <summary>
    /// 自動計算モード時のラッシュ敵1体あたり拘束時間（秒）を取得します。
    /// </summary>
    float GetDurationPerEnemySec() const { return durationPerEnemySec_; }

    /// <summary>
    /// 自動計算モード時のラッシュ敵1体あたり拘束時間（秒）を設定します。
    /// </summary>
    void SetDurationPerEnemySec(float secPerEnemy);

    /// <summary>
    /// ラッシュ敵体数に応じた拘束時間の自動計算が有効であるかを取得します。
    /// </summary>
    bool IsAutoCalcDurationByEnemyCount() const { return autoCalcDurationByEnemyCount_; }

    /// <summary>
    /// ラッシュ敵体数に応じた拘束時間自動計算の有効/無効を設定します。
    /// </summary>
    void SetAutoCalcDurationByEnemyCount(bool enable);

    /// <summary>
    /// このトラップが所属するエリア番号（0〜3）を取得します。
    /// </summary>
    int GetTargetArea() const { return targetArea_; }

    /// <summary>
    /// このトラップが所属するエリア番号（0〜3）を設定します。
    /// </summary>
    void SetTargetArea(int area) { targetArea_ = area; }

    /// <summary>
    /// トラップの現在作動状態（Armed / Active / Disarmed）を取得します。
    /// </summary>
    TrapState GetTrapState() const { return state_; }

    /// <summary>
    /// トラップが解除済み（Disarmed）であるかを取得します。
    /// </summary>
    bool IsDisarmed() const { return state_ == TrapState::Disarmed; }

    /// <summary>
    /// トラップが現在拘束発動中（Active）であるかを取得します。
    /// </summary>
    bool IsActive() const { return state_ == TrapState::Active; }

    /// <summary>
    /// 拘束発動時の連動エネミーラッシュが有効であるかを取得します（RestraintRushSpawnerScript へ委譲）。
    /// </summary>
    bool IsTriggerRushOnActivate() const;

    /// <summary>
    /// 拘束発動時の連動エネミーラッシュの有効/無効を設定します（RestraintRushSpawnerScript へ委譲）。
    /// </summary>
    void SetTriggerRushOnActivate(bool enable);

    /// <summary>
    /// 拘束連動ラッシュの出現敵体数を取得します（RestraintRushSpawnerScript へ委譲）。
    /// </summary>
    int GetRushEnemyCount() const;

    /// <summary>
    /// 拘束連動ラッシュの出現敵体数を設定し、自動計算中の拘束時間を同期します。
    /// </summary>
    void SetRushEnemyCount(int count);

    /// <summary>
    /// シーン上に存在するすべての拘束トラップ一覧を取得します（ミニマップ同期・一括制御用）。
    /// </summary>
    static const std::vector<RestraintTrapScript*>& GetActiveTraps() { return sActiveTraps_; }

    /// <summary>
    /// シーン上の全拘束トラップを待機状態（Armed）へ一括リセットします。
    /// </summary>
    static void ResetAllTraps();

    /// <summary>
    /// 現在の状態に応じたミニマップ表示用カラー（RGBA）を取得します。
    /// </summary>
    Vector4 GetMapColor() const;

private:
    RestraintRushSpawnerScript* ResolveRushSpawner() const;
    void SyncDurationFromRushCount();
    void EnsureVisuals();
    void EmitTrapParticles(bool isPlayPhase, bool didPulseWrap);
    void EmitActivationBurst();
    void UpdateAndDrawGroundDisc(bool isPlayPhase);
    void UpdateAndDrawVisuals(bool isPlayPhase);

private:
    static constexpr int kMinAreaIndex = 0;
    static constexpr int kMaxAreaIndex = 3;
    static constexpr int kMinEnemyDurationCount = 1;
    static constexpr float kDefaultTrapRadius = ::kDefaultTrapRadius;
    static constexpr float kMinTrapRadius = ::kMinTrapRadius;
    static constexpr float kMaxTrapRadius = ::kMaxTrapRadius;
    static constexpr float kDefaultDurationPerRushEnemySec = ::kDefaultTrapDurationPerEnemySec;
    static constexpr float kMinDurationPerEnemySec = ::kMinTrapDurationPerEnemySec;
    static constexpr float kMaxDurationPerEnemySec = ::kMaxTrapDurationPerEnemySec;
    static constexpr float kDefaultRestraintDurationSec = ::kDefaultTrapDurationSec;
    static constexpr float kMinRestraintDurationSec = ::kMinTrapDurationSec;
    static constexpr float kMaxRestraintDurationSec = ::kMaxTrapDurationSec;
    static constexpr float kTargetFps = 60.0f;

    static constexpr uint32_t kRingDivideCount = 32;
    static constexpr uint32_t kCageSubdivisions = 24;
    static constexpr float kUnitBaseRadius = 1.0f;
    static constexpr float kDiscInnerRadius = 0.0f;
    static constexpr float kOuterRingInnerRadius = 0.86f;
    static constexpr float kPulseRingInnerRadius = 0.90f;
    static constexpr float kTrapDiscElevation = 0.04f;
    static constexpr float kTrapRingElevation = 0.055f;
    static constexpr float kTrapPulseRingElevation = 0.065f;
    static constexpr float kCageActiveHeight = 3.2f;
    static constexpr float kCagePreviewHeight = 1.6f;
    static constexpr float kCagePreviewBobAmp = 0.28f;
    static constexpr float kFloatingRingInnerRadius = 0.84f;
    static constexpr float kFloatingRingPreviewBaseY = 1.65f;
    static constexpr float kFloatingRingActiveBaseY = 3.1f;
    static constexpr float kFloatingRingBobAmpY = 0.35f;
    static constexpr float kFloatingRingBobSpeed = 0.045f;
    static constexpr float kPulseSpeed = 0.025f;
    static constexpr float kCageRotationSpeed = 0.03f;
    static constexpr float kHalfPi = std::numbers::pi_v<float> * 0.5f;
    static constexpr float kMinVisibleScale = 0.05f;
    static constexpr float kFullVisibleAlpha = 1.0f;
    static constexpr float kDisarmFadeOutSpeed = 0.020f;
    static constexpr float kMinVisibleAlpha = 0.005f;

    static constexpr Vector4 kArmedDiscColor = { 0.88f, 0.24f, 1.0f, 0.45f };
    static constexpr Vector4 kArmedDiscPlayColor = { 0.88f, 0.24f, 1.0f, 0.35f };
    static constexpr Vector4 kArmedRingColor = { 0.88f, 0.24f, 1.0f, 0.85f };
    static constexpr Vector4 kArmedCoreHighlightColor = { 0.98f, 0.72f, 1.0f, 1.0f };
    static constexpr Vector4 kArmedPulseColor = { 0.95f, 0.45f, 1.0f, 0.65f };
    static constexpr Vector4 kArmedCageColor = { 0.78f, 0.18f, 1.0f, 0.16f };
    static constexpr Vector4 kArmedLockRingColor = { 0.95f, 0.38f, 1.0f, 0.82f };

    static constexpr Vector4 kActiveDiscColor = { 1.0f, 0.16f, 0.36f, 0.48f };
    static constexpr Vector4 kActiveDiscPlayColor = { 1.0f, 0.16f, 0.36f, 0.40f };
    static constexpr Vector4 kActiveRingColor = { 1.0f, 0.18f, 0.42f, 0.90f };
    static constexpr Vector4 kActiveCoreHighlightColor = { 1.0f, 0.68f, 0.78f, 1.0f };
    static constexpr Vector4 kActivePulseColor = { 1.0f, 0.75f, 0.82f, 0.78f };
    static constexpr Vector4 kActiveCageColor = { 1.0f, 0.15f, 0.40f, 0.28f };
    static constexpr Vector4 kActiveLockRingColor = { 1.0f, 0.30f, 0.55f, 0.92f };

    float trapRadius_ = kDefaultTrapRadius;
    float durationPerEnemySec_ = kDefaultDurationPerRushEnemySec;
    float restraintDurationSec_ = kDefaultRestraintDurationSec;
    bool autoCalcDurationByEnemyCount_ = true;
    int targetArea_ = 0;
    TrapState state_ = TrapState::Armed;
    int activeTimerFrames_ = 0;
    float visualPulseTimer_ = 0.0f;
    float cageRotationAngle_ = 0.0f;
    float floatingBobTimer_ = 0.0f;
    float disarmFadeAlpha_ = kFullVisibleAlpha;
    float playPerimeterFadeAlpha_ = kFullVisibleAlpha;
    int emitFrameCounter_ = 0;
    bool enableParticleVisuals_ = true;
    bool showGroundFillDisc_ = true;
    bool showGuideMeshInDrawRoute_ = false;

    GameObject* cachedPlayer_ = nullptr;
    mutable RestraintRushSpawnerScript* rushSpawner_ = nullptr;

    std::unique_ptr<FlatRingObject> groundDisc_;
    std::unique_ptr<FlatRingObject> outerRing_;
    std::unique_ptr<FlatRingObject> innerPulseRing_;
    std::unique_ptr<FlatRingObject> floatingLockRing_;
    std::unique_ptr<CylinderObject> energyCage_;

    static std::vector<RestraintTrapScript*> sActiveTraps_;
};
