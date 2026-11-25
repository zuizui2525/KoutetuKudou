#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>
#include <memory>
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
    void OnInspectorGUI() override;

    /// <summary>
    /// トラップを初期待機状態（Armed）へリセットします。
    /// </summary>
    void ResetTrap();

    // ゲッター / セッター
    float GetTrapRadius() const { return trapRadius_; }
    void SetTrapRadius(float radius) { trapRadius_ = radius; }

    float GetRestraintDurationSec() const { return GetEffectiveRestraintDurationSec(); }
    void SetRestraintDurationSec(float seconds) { restraintDurationSec_ = seconds; }
    float GetEffectiveRestraintDurationSec() const;

    float GetDurationPerEnemySec() const { return durationPerEnemySec_; }
    void SetDurationPerEnemySec(float secPerEnemy);

    bool IsAutoCalcDurationByEnemyCount() const { return autoCalcDurationByEnemyCount_; }
    void SetAutoCalcDurationByEnemyCount(bool enable);

    int GetTargetArea() const { return targetArea_; }
    void SetTargetArea(int area) { targetArea_ = area; }

    TrapState GetTrapState() const { return state_; }
    bool IsDisarmed() const { return state_ == TrapState::Disarmed; }
    bool IsActive() const { return state_ == TrapState::Active; }

    // 拘束連動ラッシュ設定の委譲アクセサ
    bool IsTriggerRushOnActivate() const;
    void SetTriggerRushOnActivate(bool enable);
    int GetRushEnemyCount() const;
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
    void UpdateAndDrawVisuals(bool isPlayPhase);

private:
    static constexpr int kMinAreaIndex = 0;
    static constexpr int kMaxAreaIndex = 3;
    static constexpr int kMinEnemyDurationCount = 1;
    static constexpr float kDefaultTrapRadius = 4.5f;
    static constexpr float kMinTrapRadius = 1.5f;
    static constexpr float kMaxTrapRadius = 15.0f;
    static constexpr float kDefaultDurationPerRushEnemySec = 2.0f;
    static constexpr float kMinDurationPerEnemySec = 0.5f;
    static constexpr float kMaxDurationPerEnemySec = 5.0f;
    static constexpr float kDefaultRestraintDurationSec = 6.0f;
    static constexpr float kMinRestraintDurationSec = 1.0f;
    static constexpr float kMaxRestraintDurationSec = 20.0f;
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
    static constexpr float kHalfPi = 1.5707963f;
    static constexpr float kMinVisibleScale = 0.05f;
    static constexpr float kFullVisibleAlpha = 1.0f;
    static constexpr float kDisarmFadeOutSpeed = 0.020f;
    static constexpr float kMinVisibleAlpha = 0.005f;

    static constexpr Vector4 kArmedDiscColor = { 0.72f, 0.12f, 0.95f, 0.24f };
    static constexpr Vector4 kArmedRingColor = { 0.88f, 0.22f, 1.0f, 0.78f };
    static constexpr Vector4 kArmedPulseColor = { 0.95f, 0.45f, 1.0f, 0.65f };
    static constexpr Vector4 kArmedCageColor = { 0.78f, 0.18f, 1.0f, 0.16f };
    static constexpr Vector4 kArmedLockRingColor = { 0.95f, 0.38f, 1.0f, 0.82f };

    static constexpr Vector4 kActiveDiscColor = { 1.0f, 0.12f, 0.35f, 0.36f };
    static constexpr Vector4 kActiveRingColor = { 1.0f, 0.18f, 0.42f, 0.90f };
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

    GameObject* cachedPlayer_ = nullptr;
    mutable RestraintRushSpawnerScript* rushSpawner_ = nullptr;

    std::unique_ptr<FlatRingObject> groundDisc_;
    std::unique_ptr<FlatRingObject> outerRing_;
    std::unique_ptr<FlatRingObject> innerPulseRing_;
    std::unique_ptr<FlatRingObject> floatingLockRing_;
    std::unique_ptr<CylinderObject> energyCage_;

    static std::vector<RestraintTrapScript*> sActiveTraps_;
};
