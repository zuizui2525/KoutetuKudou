#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <vector>

class EnemyAIScript;
class EnemyHealthScript;
class GameObject;

/// <summary>
/// 敵キャラクターの4アーキタイプ移動（ParallelChaser / Ambush / FlyBy / RushSurround）、
/// 頭上飛び越えジャンプ、扇状3アタックゾーン空中跳躍、壁回避・押し戻し、速度キャップ、
/// および敵同士の重なり分離（Boids Separation）を担当するスクリプト
/// </summary>
class EnemyMovementScript : public ScriptComponent {
public:
    /// <summary>
    /// 敵のアーキタイプ種別（レールシューターの役割分担）
    /// </summary>
    enum class EnemyType {
        ParallelChaser, // 【横並走＆前方強襲型】自機の横を並走し、攻撃時は前に飛び出す（壁自動回避対応）
        Ambush,         // 【定点・待ち伏せ型】物陰や指定位置に陣取り、自機を迎撃
        FlyBy,          // 【突撃・すれ違い型】一定速度ですれ違いざまに攻撃して後方へ離脱
        RushSurround    // 【拘束ラッシュ包囲型】湧いた方位を保ち360度包囲旋回しながらその場上空へ跳躍攻撃
    };

    EnemyMovementScript();
    ~EnemyMovementScript() override;

    void Awake() override;
    void Start() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 現在のAIステートおよびプレイヤー座標に基づき、アーキタイプ別移動・壁回避・重なり分離を実行します。
    /// </summary>
    void UpdateMovement(
        Vector3& inOutPos,
        const Vector3& playerPos,
        float basePitch,
        float baseYaw,
        int aiStateValue,
        float airbornePulseTimer);

    EnemyType GetEnemyType() const { return enemyType_; }
    void SetEnemyType(EnemyType type) { enemyType_ = type; }

    /// <summary>
    /// RushSurround型（360度包囲型）の包囲方位角（rad）および旋回方向を設定します。
    /// </summary>
    void SetSurroundAngle(float angleRad) { surroundAngle_ = angleRad; }
    void SetSurroundStrafeDir(float dirSign) { surroundStrafeDir_ = (dirSign >= 0.0f) ? kPositiveSide : kNegativeSide; }

    /// <summary>
    /// 頭上飛び越えジャンプ中であれば即座に解除します（被弾・幽霊化時）。
    /// </summary>
    void CancelVault() { isVaulting_ = false; }

    /// <summary>
    /// ParallelChaser型の並走タイマーが攻撃移行条件を満たしているかを取得します。
    /// </summary>
    bool IsParallelCruiseReady() const { return !isVaulting_ && parallelCruiseTimer_ >= kDefaultCruiseDuration; }

    /// <summary>
    /// ParallelChaser型の並走タイマーをリセットします。
    /// </summary>
    void ResetParallelCruiseTimer() { parallelCruiseTimer_ = 0; }

private:
    /// <summary>
    /// 同一オーナー上の参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// 指定座標の近傍にビル壁が存在するかをサンプリング判定します。
    /// </summary>
    bool IsNearBuilding(const Vector3& worldPos, float radius = kWallCheckMargin) const;

    /// <summary>
    /// 逆サイドへの頭上飛び越えオーバーヘッドジャンプを開始します。
    /// </summary>
    void StartVault(float targetSideSign, const Vector3& playerPos);

    /// <summary>
    /// 1フレームあたりの移動距離を最大速度キャップ以内に制限します。
    /// </summary>
    void ClampFrameSpeed(Vector3& pos, const Vector3& prevPos) const;

    /// <summary>
    /// 生存している他の敵との重なりを解消する分離斥力を適用します。
    /// </summary>
    void ApplyEnemySeparation(Vector3& pos) const;

private:
    static constexpr float kPositiveSide = 1.0f;
    static constexpr float kNegativeSide = -1.0f;
    static constexpr int kAttackZoneCount = 3;

    // 横並走＆空中跳躍切り込み・壁回避定数
    static constexpr float kSideDistanceX = 6.8f;
    static constexpr float kParallelLeadZ = 10.0f;
    static constexpr float kChargeLeadZ = 15.0f;
    static constexpr float kChargeSideOffsetX = 5.2f;

    // 扇状3アタックゾーン定数
    static constexpr float kZone1OffsetX = 4.2f;
    static constexpr float kZone1OffsetZ = 13.5f;
    static constexpr float kZone1OffsetY = 1.5f;

    static constexpr float kZone2OffsetX = 0.8f;
    static constexpr float kZone2OffsetZ = 16.0f;
    static constexpr float kZone2OffsetY = 2.0f;

    static constexpr float kZone3OffsetX = 5.0f;
    static constexpr float kZone3OffsetZ = 11.0f;
    static constexpr float kZone3OffsetY = 1.3f;

    static constexpr float kAirborneLeapSpeed = 0.16f;
    static constexpr float kAirborneHoverFrequency = 8.0f;
    static constexpr float kAirborneHoverAmplitude = 0.08f;
    static constexpr float kAirbornePitchTilt = 0.22f;
    static constexpr float kAirborneRollTilt = 0.16f;
    static constexpr float kEnemyGroundYOffset = 0.68f;
    static constexpr float kRetreatSideDistanceX = 7.5f;
    static constexpr float kRetreatLerpSpeed = 0.08f;
    static constexpr float kWallCheckMargin = 1.5f;
    static constexpr float kParallelLerpSpeed = 0.05f;
    static constexpr int kDefaultCruiseDuration = 80;
    static constexpr float kEnemyBodyRadius = 0.6f;
    static constexpr float kFlyBySpeed = 0.32f;

    // ワープ防止＆敵同士重なり防止定数
    static constexpr float kMaxEnemyFrameSpeed = 0.35f;
    static constexpr float kCatchUpDistanceThreshold = 8.0f;
    static constexpr float kEnemySeparationDistance = 2.2f;
    static constexpr float kEnemySeparationPushForce = 0.5f;

    // 頭上飛び越えジャンプ定数
    static constexpr int kVaultDuration = 45;
    static constexpr float kVaultApexHeight = 3.4f;

    // RushSurround型定数
    static constexpr float kRushSurroundIdealDist = 10.5f;
    static constexpr float kRushSurroundLerpSpeed = 0.08f;
    static constexpr float kRushSurroundAirborneHeight = 1.5f;
    static constexpr float kRushSurroundStrafeSpeed = 0.012f;

    // 依存参照
    EnemyAIScript* enemyAI_ = nullptr;
    EnemyHealthScript* healthScript_ = nullptr;

    // 移動状態変数
    EnemyType enemyType_ = EnemyType::ParallelChaser;
    int parallelCruiseTimer_ = 0;
    int attackZoneIndex_ = 0;
    float sideSign_ = kPositiveSide;

    // FlyBy型状態
    Vector3 flyByDir_ = { 0.0f, 0.0f, -1.0f };
    bool flyByInitialized_ = false;

    // RushSurround型状態
    float surroundAngle_ = 0.0f;
    float surroundStrafeDir_ = kPositiveSide;

    // 頭上飛び越えジャンプ状態
    bool isVaulting_ = false;
    int vaultTimer_ = 0;
    float vaultStartX_ = 0.0f;
    float vaultTargetX_ = 0.0f;

    static inline int sNextZoneIndex_ = 0;
    static inline std::vector<EnemyMovementScript*> sActiveMovers_;
};
