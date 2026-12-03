#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <vector>

class EnemyAIScript;
class EnemyHealthScript;
class Line2DObject;
class Ring2DObject;
class Circle2DObject;
class FlatRingObject;

/// <summary>
/// 敵キャラクターの3D足元チャージリング・出現衝撃波リング、
/// 2Dトランスフォーマー風円形ターゲットサイト（動的円形放射HPバー［1HP=1本］・12分割時計回り攻撃チャージゲージ・発射直前クロス閃光）、
/// および画面中央の放射状脅威＆サウンドビジュアライザーの描画を担当するスクリプト
/// </summary>
class EnemyHudVisualScript : public ScriptComponent {
public:
    EnemyHudVisualScript();
    ~EnemyHudVisualScript() override;

    void Awake() override;
    void Start() override;
    void Draw() override;
    void DrawTransparent() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

private:
    /// <summary>
    /// 同一オーナー上の EnemyAIScript / EnemyHealthScript 参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// 2Dターゲットサイト・動的HPゲージ・脅威ビジュアライザー用オブジェクトを初期化します。
    /// </summary>
    void EnsureTargetSightVisuals();

    /// <summary>
    /// 最大HPに応じた1HP=1本バー描画用 Line2DObject プールを必要本数まで確保します。
    /// </summary>
    void EnsureHpSegmentPool(int requiredCount);

    /// <summary>
    /// 3D足元地面警告サークル用オブジェクトを初期化します。
    /// </summary>
    void EnsureChargeRingVisuals();

    /// <summary>
    /// 3D空間上の出現着地衝撃波リングを描画します。
    /// </summary>
    void DrawSpawnWaveRing();

    /// <summary>
    /// 3D空間上の足元攻撃チャージリングを描画します。
    /// </summary>
    void DrawChargeRings();

    /// <summary>
    /// 2D円形ターゲットサイト（動的円形放射HPバー＋照準クロスヘア＋12分割時計回り攻撃チャージゲージ）を描画します。
    /// </summary>
    void DrawTargetSight();

    /// <summary>
    /// ターゲットサイトの下地ベースリングおよび最大HP連動の動的円形放射HPバーを描画します。
    /// </summary>
    void DrawTargetSightHpRing(
        float screenX,
        float screenY,
        float drawBaseRadius,
        float halfBarRadialH,
        bool isBoss,
        bool isIntroActive,
        float hpRevealT,
        float lockOnFlashPulse);

    /// <summary>
    /// 四隅L字ロックオンブラケットおよびロックオン確定時の外周拡張フラッシュリングを描画します。
    /// </summary>
    void DrawTargetSightLockOnBrackets(
        float screenX,
        float screenY,
        float baseRadius,
        float halfBarRadialH,
        bool isIntroActive,
        bool isAttackingSequence,
        float introT,
        float snapEase,
        float lockOnFlashPulse,
        const Vector4& crossColor);

    /// <summary>
    /// ターゲットサイトの中心ドットおよび4方向クロスヘアを描画します。
    /// </summary>
    void DrawTargetSightCrosshair(
        float screenX,
        float screenY,
        float baseRadius,
        bool isAttackingSequence,
        bool isAttackImminent,
        float imminentRatio,
        const Vector4& crossColor);

    /// <summary>
    /// 12分割時計回り攻撃チャージゲージおよび発射直前のクロス閃光を描画します。
    /// </summary>
    void DrawTargetSightChargeAndFlash(
        float screenX,
        float screenY,
        float chargeRadius,
        float attackProgress,
        bool isAttackImminent,
        float imminentRatio,
        const Vector4& chargeColor);

    /// <summary>
    /// 画面中央の放射状目盛りサークルおよび脅威インジケーターを描画します。
    /// </summary>
    void DrawThreatIndicator();

private:
    // ターゲットサイト＆動的HPバー定数（HP1に対して1本・HPが多いほど細密化）
    static constexpr float kNormalTargetCenterYOffset = 0.0f;
    static constexpr float kBossTargetCenterYOffset = 0.0f;
    static constexpr float kNormalTargetRadius = 28.0f;
    static constexpr float kFastTargetRadius = 25.0f;
    static constexpr float kBomberTargetRadius = 32.0f;
    static constexpr float kHeavyTargetRadius = 38.0f;
    static constexpr float kBossTargetRadius = 45.0f;
    static constexpr int kMinHpSegmentCount = 1;
    static constexpr int kDefaultHpSegmentCount = 15;
    static constexpr int kMaxHpSegmentCount = 200;
    static constexpr float kHpBarFillRatio = 0.72f;
    static constexpr float kMinHpBarWidth = 1.1f;
    static constexpr float kMaxHpBarWidth = 10.5f;
    static constexpr float kNormalHpBarRadialHeight = 5.0f;
    static constexpr float kHeavyHpBarRadialHeight = 6.0f;
    static constexpr float kBossHpBarRadialHeight = 6.5f;
    static constexpr int kCrosshairLineCount = 4;
    static constexpr int kChargeGaugeSegmentCount = 12;
    static constexpr float kChargeGaugeRadiusOffset = 11.0f;
    static constexpr float kChargeGaugeThickness = 4.5f;
    static constexpr float kChargeGaugeTrackThickness = 3.0f;
    static constexpr float kChargeGaugeSegmentGapRatio = 0.08f;
    static constexpr int kImminentFlashLineCount = 4;
    static constexpr float kImminentFlashPrimaryLength = 44.0f;
    static constexpr float kImminentFlashDiagonalLength = 26.0f;
    static constexpr float kImminentFlashThickness = 3.5f;
    static constexpr float kImminentCoreDotScale = 2.4f;
    static constexpr float kMarkerThickness = 2.5f;
    static constexpr float kCenterDotRadius = 4.0f;
    static constexpr float kCenterCrosshairSize = 10.0f;
    static constexpr float kCenterCrosshairGap = 4.0f;

    // トランスフォーマーアーケード風 ロックオン捕捉＆HPバー強調展開定数
    static constexpr int kLockOnBracketLineCount = 8;           // 四隅 × L字2本
    static constexpr int kLockOnIntroDurationFrames = 33;       // 0.55秒（60FPS基準）
    static constexpr int kReLockOffscreenFrames = 45;           // 0.75秒以上画面外だった後の再捕捉で再演出
    static constexpr float kLockOnStartRadiusScale = 2.80f;     // 収束開始時の大枠倍率
    static constexpr float kLockOnStartRotationRad = 0.785398f; // 収束開始時の回転オフセット（45度）
    static constexpr float kLockOnSnapEndRatio = 0.65f;         // 四隅ブラケット収束完了タイミング
    static constexpr float kHpRevealStartRatio = 0.20f;         // HPバー時計回り展開開始タイミング
    static constexpr float kHpRevealEndRatio = 0.82f;           // HPバー時計回り展開完了タイミング
    static constexpr float kLockOnFlashStartRatio = 0.78f;      // ロックオン確定フラッシュ開始タイミング
    static constexpr float kLockOnHpThickBoost = 1.35f;         // ロックオン確定時のHPバー太さ強調倍率
    static constexpr float kLockOnLeadSegThickBoost = 1.45f;    // HPバー展開先端の太さ強調倍率
    static constexpr float kLockOnBracketRestOffset = 5.0f;     // 通常時の四隅ブラケット外周オフセット
    static constexpr float kLockOnBracketArmRatio = 0.34f;      // ターゲット半径に対するブラケット腕長比率
    static constexpr float kLockOnBracketBaseThickness = 2.6f;  // ブラケット標準太さ
    static constexpr float kLockOnBracketIntroThickness = 4.0f; // 収束演出中の太さ強調
    static constexpr float kLockOnPulseMaxScale = 2.15f;        // 確定拡張リングの最大倍率
    static constexpr float kLockOnPulseRingThickness = 4.5f;    // 確定拡張リングの帯幅

    // 3D足元出現衝撃波リング定数
    static constexpr int kSpawnWaveDurationFrames = 36;         // 0.60秒（60FPS基準）
    static constexpr float kSpawnWaveStartScaleMul = 0.45f;     // 出現衝撃波の初期半径倍率
    static constexpr float kSpawnWaveEndScaleMul = 3.40f;       // 出現衝撃波の最大拡散倍率
    static constexpr float kSpawnWaveInnerRadius = 0.72f;       // 出現衝撃波リング内径比率
    static constexpr float kSpawnWaveGroundY = 0.11f;           // 地面Zファイティング回避オフセット

    // 3D足元攻撃予兆サークル定数
    static constexpr uint32_t k3DChargeRingDivide = 32;
    static constexpr float k3DChargeRingBaseOuterRadius = 1.0f;
    static constexpr float k3DChargeFillInnerRadius = 0.58f;
    static constexpr float k3DChargeFrameScaleMultiplier = 1.35f;
    static constexpr float k3DChargeFillStartRatio = 0.22f;
    static constexpr float k3DChargeFillEndRatio = 1.00f;
    static constexpr float k3DChargeRingMinDrawScale = 0.05f;
    static constexpr float k3DChargeRingGroundY = 0.08f;

    // 画面中央脅威＆サウンドビジュアライザー定数
    static constexpr float kThreatBaseRadius = 115.0f;
    static constexpr int kRadialTickCount = 20;
    static constexpr float kRadialTickInnerLen = 6.0f;
    static constexpr float kRadialTickOuterLen = 6.0f;
    static constexpr float kRadialTickPulseScale = 18.0f;
    static constexpr float kRadialTickAlpha = 0.12f;
    static constexpr float kThreatRayInnerGap = 10.0f;
    static constexpr float kThreatRayLength = 62.0f;
    static constexpr float kThreatRayThickness = 5.5f;
    static constexpr float kThreatArrowWingLength = 20.0f;
    static constexpr float kThreatArrowWingAngle = 2.45f;
    static constexpr int kThreatArrowWingCount = 2;
    static constexpr int kThreatArcSegmentCount = 5;
    static constexpr float kThreatArcThickness = 4.0f;
    static constexpr float kSoundPerceptionRange = 40.0f;

    // 依存コンポーネント参照
    EnemyAIScript* enemyAI_ = nullptr;
    EnemyHealthScript* healthScript_ = nullptr;

    // アニメーション・表示制御
    float markerPulseTimer_ = 0.0f;
    int lockOnIntroFrame_ = 0;
    int offscreenFrames_ = 0;
    bool lockOnIntroStarted_ = false;
    bool showChargeRings_ = true;
    bool showTargetSight_ = true;
    bool showThreatIndicator_ = true;

    // 2Dターゲットサイト＆動的円形HPバー＆時計回り攻撃チャージゲージ描画オブジェクト
    std::vector<std::unique_ptr<Line2DObject>> hpSegments_;
    std::unique_ptr<Ring2DObject> targetBaseRing_;
    std::unique_ptr<Ring2DObject> lockOnPulseRing_;
    std::unique_ptr<Line2DObject> lockOnBrackets_[kLockOnBracketLineCount];
    std::unique_ptr<Ring2DObject> chargeGaugeTrackRing_;
    std::unique_ptr<Line2DObject> chargeGaugeSegments_[kChargeGaugeSegmentCount];
    std::unique_ptr<Line2DObject> imminentFlashLines_[kImminentFlashLineCount];
    std::unique_ptr<Circle2DObject> targetCenterDot_;
    std::unique_ptr<Line2DObject> targetCrossLines_[kCrosshairLineCount];

    // 3D空間足元出現衝撃波＆攻撃予兆サークル描画オブジェクト
    std::unique_ptr<FlatRingObject> spawnWaveRing_;
    std::unique_ptr<FlatRingObject> groundChargeRing_;

    // 2D脅威＆サウンドビジュアライザー描画オブジェクト
    std::unique_ptr<Line2DObject> radialTicks_[kRadialTickCount];
    std::unique_ptr<Line2DObject> threatRay_;
    std::unique_ptr<Line2DObject> threatArrowWings_[kThreatArrowWingCount];
    std::unique_ptr<Line2DObject> threatArcBars_[kThreatArcSegmentCount];
};
