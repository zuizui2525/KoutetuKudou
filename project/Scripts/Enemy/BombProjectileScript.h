#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>
#include <memory>
#include <vector>

class FlatRingObject;
class Line2DObject;
class Ring2DObject;

/// <summary>
/// 遠距離ボマー敵（BomberEnemy）が放物線で投擲する「空中撃ち落とし対応エネルギー爆弾」。
/// ・遅めで視認しやすい山なり軌道（滞空3.6〜4.8秒・速度上限キャップ付き）
/// ・トランスフォーマーアーケード風の2D超強調ロックオン警告枠＋画面外オフスクリーン方向矢印
/// ・空中で撃ち落とすと自機無傷で範囲65ダメージ＋生存敵の強制2秒ダウン＋連鎖誘爆を発動
/// ・着弾を許すと範囲内の自機へダメージ3＋強カメラシェイクを与える
/// </summary>
class BombProjectileScript : public ScriptComponent {
public:
    /// <summary>
    /// 投擲爆弾のライフサイクル状態
    /// </summary>
    enum class BombState {
        Flying,      // 放物線飛翔中（射撃迎撃可能）
        Detonating,  // 爆発衝撃波フェード演出中
        Finished     // 演出完了・破棄待ち
    };

    static constexpr int kDefaultBombHp = 1;
    static constexpr int kDefaultBlastDamage = 65;
    static constexpr int kDefaultLandingPlayerDamage = 3;
    static constexpr float kDefaultBlastRadius = 8.5f;
    static constexpr float kDefaultLandingDamageRadius = 4.0f;
    static constexpr float kColliderBoxSize = 1.55f;
    static constexpr float kVisualSphereRadius = 0.65f;

    BombProjectileScript();
    ~BombProjectileScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void DrawTransparent() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 開始座標から目標座標へ向かうゆったり放物線弾道で爆弾を射出します。
    /// flightSeconds / arcPeakHeight に 0 以下を指定すると距離に応じて最適な遅め時間・弧度を自動計算します。
    /// </summary>
    void Launch(
        const Vector3& startPos,
        const Vector3& targetPos,
        float flightSeconds = 0.0f,
        float arcPeakHeight = 0.0f);

    /// <summary>
    /// 自機弾命中時のダメージ処理。HPが0以下になると空中迎撃成功として即大爆発します。
    /// </summary>
    void TakeDamage(int amount);

    /// <summary>
    /// 近傍爆弾の爆発に伴う短遅延の連鎖誘爆を予約します。
    /// </summary>
    void ScheduleChainDetonation(int delayFrames = kChainDetonateDelayFrames);

    /// <summary>
    /// 現在射撃・動的ゼロインの迎撃対象として有効であるかを取得します。
    /// </summary>
    bool IsTargetable() const { return state_ == BombState::Flying && hp_ > 0; }

    /// <summary>
    /// 爆弾の現在ライフサイクル状態を取得します。
    /// </summary>
    BombState GetBombState() const { return state_; }

    /// <summary>
    /// 発射から着弾までの飛翔進行度（0.0〜1.0）を取得します。
    /// </summary>
    float GetFlightProgress() const;

    /// <summary>
    /// シーン上に存在するすべての飛翔・爆発中爆弾一覧を取得します。
    /// </summary>
    static const std::vector<BombProjectileScript*>& GetActiveBombs() { return sActiveBombs_; }

    /// <summary>
    /// エリアクリアやフェーズ切替時に飛翔中の全爆弾を即時クリーン消去します。
    /// </summary>
    static void ClearAllBombs();

private:
    /// <summary>
    /// メッシュおよび親切め迎撃用BoxColliderが未付与であれば初期化します。
    /// </summary>
    void EnsurePhysicsAndMesh();

    /// <summary>
    /// 3Dホロ警告リング・着弾予測リング・衝撃波リングを遅延初期化します。
    /// </summary>
    void Ensure3DVisuals();

    /// <summary>
    /// 2D超強調ロックオン枠・緊急クロス閃光・オフスクリーン警告矢印を遅延初期化します。
    /// </summary>
    void Ensure2DVisuals();

    /// <summary>
    /// 爆弾を起爆します（interceptedByPlayer=true で敵への大ダメージ＆強制ダウン、false で自機着弾ダメージ）。
    /// </summary>
    void Detonate(bool interceptedByPlayer);

    /// <summary>
    /// 空中迎撃成功時の範囲ダメージ・強制ダウン・近傍爆弾の連鎖誘爆を適用します。
    /// </summary>
    void ApplyInterceptBlast(const Vector3& blastPos);

    /// <summary>
    /// 着弾爆発時の自機範囲ダメージを適用します。
    /// </summary>
    void ApplyLandingBlast(const Vector3& blastPos);

    /// <summary>
    /// 画面内に爆弾が映っている時のトランスフォーマーアーケード風超強調ロックオン警告枠を描画します。
    /// </summary>
    void DrawOnScreenWarningMarker(float screenX, float screenY, float flightProgress, bool isUrgent);

    /// <summary>
    /// 爆弾が画面外・カメラ後方にある時の画面端オフスクリーン大型警告矢印を描画します。
    /// </summary>
    void DrawOffScreenWarningArrow(float viewX, float viewY, float viewZ, bool isUrgent);

private:
    // 弾道・遅めスピード保証定数
    static constexpr float kTargetFps = 60.0f;
    static constexpr float kDefaultAverageSpeedPerSec = 11.5f;   // 遠距離からゆったり追える基準速度 (m/s)
    static constexpr float kMaxHorizontalSpeedPerFrame = 0.28f;  // 1フレームあたり最大水平移動上限 (m/F)
    static constexpr float kMinFlightSeconds = 3.6f;             // 最小滞空時間（迎撃猶予確保）
    static constexpr float kMaxFlightSeconds = 4.8f;             // 最大滞空時間
    static constexpr int kDefaultFlightFrames = 220;             // デフォルト飛行フレーム数（約3.67秒）
    static constexpr float kMinArcPeakHeight = 5.0f;             // 見やすい最低弧度頂点
    static constexpr float kMaxArcPeakHeight = 7.5f;             // 画面外へ消えにくい最高弧度頂点
    static constexpr float kArcHeightDistRatio = 0.16f;          // 距離に対する弧度係数
    static constexpr float kParabolaPeakFactor = 4.0f;           // 4 * t * (1 - t) 放物線係数

    // 起爆・連鎖・演出定数
    static constexpr int kChainDetonateDelayFrames = 8;          // 連鎖誘爆遅延（約0.13秒）
    static constexpr int kDetonateShockwaveDurationFrames = 22;  // 衝撃波拡散演出時間（約0.37秒）
    static constexpr int kTrailSparkIntervalFrames = 2;          // 飛翔火花トレイル放出間隔
    static constexpr uint32_t kTrailSparkCount = 6;              // 飛翔トレイル火花数
    static constexpr uint32_t kInterceptSparkCount = 85;         // 空中迎撃成功時の大量火花数
    static constexpr uint32_t kLandingSparkCount = 60;           // 着弾爆発時の火花数
    static constexpr float kInterceptExplosionEffectScale = 2.2f;// 空中迎撃時の3D爆発エフェクト倍率
    static constexpr float kLandingExplosionEffectScale = 1.6f;  // 着弾時の3D爆発エフェクト倍率
    static constexpr float kInterceptShakeIntensity = 0.26f;     // 空中迎撃時の爽快カメラシェイク強度
    static constexpr float kInterceptShakeDuration = 0.24f;      // 空中迎撃時のシェイク時間
    static constexpr float kLandingShakeIntensity = 0.36f;       // 着弾被弾時の強カメラシェイク強度
    static constexpr float kLandingShakeDuration = 0.32f;        // 着弾被弾時のシェイク時間

    // 3Dビジュアル定数
    static constexpr uint32_t kRingDivideCount = 32;
    static constexpr float kUnitOuterRadius = 1.0f;
    static constexpr float kOrbitRingInnerRadius = 0.80f;
    static constexpr float kLandingOuterRingInnerRadius = 0.88f;
    static constexpr float kLandingFillRingInnerRadius = 0.0f;
    static constexpr float kShockwaveRingInnerRadius = 0.68f;
    static constexpr float kOrbitRingRadius = 1.05f;
    static constexpr float kLandingRingGroundY = 0.09f;
    static constexpr float kShockwaveStartRadius = 0.85f;
    static constexpr float kSpinSpeedX = 0.07f;
    static constexpr float kSpinSpeedY = 0.11f;
    static constexpr float kOrbitSpinSpeed = 0.14f;
    static constexpr float kCorePulseSpeed = 0.32f;
    static constexpr float kCoreScalePulseAmp = 0.12f;

    // 2D超強調ロックオン枠・オフスクリーン矢印定数
    static constexpr int kDiamondEdgeCount = 4;
    static constexpr int kBracketLineCount = 8;
    static constexpr int kUrgentFlashLineCount = 4;
    static constexpr int kOffscreenArrowLineCount = 2;
    static constexpr int kSnapIntroFrames = 18;                  // 出現スナップイン演出（0.30秒）
    static constexpr float kUrgentProgressThreshold = 0.60f;     // 残り40%で緊急フラッシュ突入
    static constexpr float kOuterDiamondBaseRadius = 36.0f;      // 外側ダイヤ基準半径
    static constexpr float kInnerDiamondBaseRadius = 24.0f;      // 内側逆回転ダイヤ基準半径
    static constexpr float kOuterDiamondUrgentShrink = 0.20f;    // 接近時の引き締め率
    static constexpr float kSnapStartScale = 2.80f;              // 出現直後の大枠倍率
    static constexpr float kSnapStartRotationRad = 0.785398f;    // 45度回転開始
    static constexpr float kOuterDiamondRotSpeed = 0.055f;       // 外側ダイヤ時計回り回転速度
    static constexpr float kInnerDiamondRotSpeed = -0.085f;      // 内側ダイヤ反時計回り回転速度
    static constexpr float kUrgentRotSpeedMul = 1.9f;            // 緊急時の回転加速倍率
    static constexpr float kOuterDiamondThickness = 3.8f;
    static constexpr float kInnerDiamondThickness = 2.8f;
    static constexpr float kBracketThickness = 3.6f;
    static constexpr float kBracketArmLength = 15.0f;
    static constexpr float kBracketRadiusOffset = 10.0f;
    static constexpr float kUrgentFlashPrimaryLen = 46.0f;
    static constexpr float kUrgentFlashDiagLen = 28.0f;
    static constexpr float kUrgentFlashThickness = 3.5f;
    static constexpr float kOffscreenEdgeMargin = 54.0f;         // 画面端クランプ余白
    static constexpr float kOffscreenArrowWingLen = 24.0f;       // 画面外矢印の翼長
    static constexpr float kOffscreenArrowWingAngle = 2.48f;     // 矢印の開き角
    static constexpr float kOffscreenArrowThickness = 5.5f;
    static constexpr float kOffscreenDiamondRadius = 14.0f;
    static constexpr float kOffscreenDiamondBackOffset = 22.0f;

    // 状態・パラメータ
    BombState state_ = BombState::Flying;
    int hp_ = kDefaultBombHp;
    int blastDamage_ = kDefaultBlastDamage;
    int landingPlayerDamage_ = kDefaultLandingPlayerDamage;
    float blastRadius_ = kDefaultBlastRadius;
    float landingDamageRadius_ = kDefaultLandingDamageRadius;

    Vector3 startPos_ = { 0.0f, 0.0f, 0.0f };
    Vector3 targetPos_ = { 0.0f, 0.0f, 0.0f };
    float arcPeakHeight_ = kMinArcPeakHeight;
    int totalFlightFrames_ = kDefaultFlightFrames;
    int elapsedFlightFrames_ = 0;
    int chainDetonateTimer_ = 0;
    int detonateEffectTimer_ = 0;
    bool isLaunched_ = false;
    bool wasInterceptedByPlayer_ = false;

    float animTimer_ = 0.0f;
    float outerDiamondAngle_ = 0.0f;
    float innerDiamondAngle_ = 0.0f;
    int snapIntroFrame_ = 0;

    // 3D半透明描画オブジェクト
    std::unique_ptr<FlatRingObject> orbitRingA_;
    std::unique_ptr<FlatRingObject> orbitRingB_;
    std::unique_ptr<FlatRingObject> landingOuterRing_;
    std::unique_ptr<FlatRingObject> landingFillRing_;
    std::unique_ptr<FlatRingObject> shockwaveRing_;

    // 2D超強調ロックオン＆オフスクリーン警告描画オブジェクト
    std::unique_ptr<Line2DObject> outerDiamondLines_[kDiamondEdgeCount];
    std::unique_ptr<Line2DObject> innerDiamondLines_[kDiamondEdgeCount];
    std::unique_ptr<Line2DObject> lockBrackets_[kBracketLineCount];
    std::unique_ptr<Line2DObject> urgentFlashLines_[kUrgentFlashLineCount];
    std::unique_ptr<Ring2DObject> urgentPulseRing_;
    std::unique_ptr<Line2DObject> offscreenArrowLines_[kOffscreenArrowLineCount];
    std::unique_ptr<Line2DObject> offscreenDiamondLines_[kDiamondEdgeCount];

    static std::vector<BombProjectileScript*> sActiveBombs_;
};
