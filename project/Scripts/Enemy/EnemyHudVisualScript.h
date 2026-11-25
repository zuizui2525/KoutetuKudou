#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>

class EnemyAIScript;
class EnemyHealthScript;
class Line2DObject;
class Ring2DObject;
class Circle2DObject;
class FlatRingObject;

/// <summary>
/// 敵キャラクターの3D攻撃予兆サークル（足元地面＆胴体正面ビルボードリング）、
/// 2Dトランスフォーマー風円形ターゲットサイト＆八角形HPゲージ、および
/// 画面中央の放射状脅威＆サウンドビジュアライザーの描画を担当するスクリプト
/// </summary>
class EnemyHudVisualScript : public ScriptComponent {
public:
    EnemyHudVisualScript();
    ~EnemyHudVisualScript() override;

    void Awake() override;
    void Start() override;
    void Draw() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

private:
    /// <summary>
    /// 同一オーナー上の EnemyAIScript / EnemyHealthScript 参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// 2Dターゲットサイト・八角形HPゲージ・脅威ビジュアライザー用オブジェクトを初期化します。
    /// </summary>
    void EnsureTargetSightVisuals();

    /// <summary>
    /// 3D足元地面警告サークルおよび胴体ビルボード警告サークル用オブジェクトを初期化します。
    /// </summary>
    void EnsureChargeRingVisuals();

    /// <summary>
    /// 3D空間上の攻撃チャージ予兆サークル（収縮する警告リング）を描画します。
    /// </summary>
    void DrawChargeRings();

    /// <summary>
    /// 2D円形ターゲットサイト（外周八角形HPゲージ＋照準クロスヘア＋攻撃予兆収束リング）を描画します。
    /// </summary>
    void DrawTargetSight();

    /// <summary>
    /// 画面中央の放射状目盛りサークルおよび脅威インジケーターを描画します。
    /// </summary>
    void DrawThreatIndicator();

private:
    // ターゲットサイト＆八角形HPゲージ定数
    static constexpr float kNormalTargetCenterYOffset = 0.0f;
    static constexpr float kBossTargetCenterYOffset = 0.0f;
    static constexpr float kNormalTargetRadius = 28.0f;
    static constexpr float kBossTargetRadius = 45.0f;
    static constexpr int kHpSegmentCount = 8;
    static constexpr float kHpSegmentThickness = 4.0f;
    static constexpr float kHpSegmentGapRatio = 0.12f;
    static constexpr int kCrosshairLineCount = 4;
    static constexpr float kTimingMarkerStartRadius = 40.0f;
    static constexpr float kMarkerThickness = 2.5f;
    static constexpr float kCenterDotRadius = 4.0f;
    static constexpr float kCenterCrosshairSize = 10.0f;
    static constexpr float kCenterCrosshairGap = 4.0f;

    // 3D攻撃予兆サークル定数
    static constexpr uint32_t k3DChargeRingDivide = 32;
    static constexpr float k3DChargeRingBaseOuterRadius = 1.0f;
    static constexpr float k3DChargeRingBaseInnerRadius = 0.85f;
    static constexpr float k3DChargeRingStartScale = 0.80f;
    static constexpr float k3DChargeRingEndScale = 0.0f;
    static constexpr float k3DChargeRingMinDrawScale = 0.02f;
    static constexpr float k3DChargeRingGroundY = 0.05f;
    static constexpr float k3DChargeRingForwardOffset = 0.32f;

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
    bool showChargeRings_ = true;
    bool showTargetSight_ = true;
    bool showThreatIndicator_ = true;

    // 2Dターゲットサイト＆円形HPバー描画オブジェクト
    std::unique_ptr<Line2DObject> hpSegments_[kHpSegmentCount];
    std::unique_ptr<Ring2DObject> targetBaseRing_;
    std::unique_ptr<Ring2DObject> attackTimingRing_;
    std::unique_ptr<Circle2DObject> targetCenterDot_;
    std::unique_ptr<Line2DObject> targetCrossLines_[kCrosshairLineCount];

    // 3D空間攻撃予兆サークル描画オブジェクト
    std::unique_ptr<FlatRingObject> groundChargeRing_;
    std::unique_ptr<FlatRingObject> bodyChargeRing_;

    // 2D脅威＆サウンドビジュアライザー描画オブジェクト
    std::unique_ptr<Line2DObject> radialTicks_[kRadialTickCount];
    std::unique_ptr<Line2DObject> threatRay_;
    std::unique_ptr<Line2DObject> threatArrowWings_[kThreatArrowWingCount];
    std::unique_ptr<Line2DObject> threatArcBars_[kThreatArcSegmentCount];
};
