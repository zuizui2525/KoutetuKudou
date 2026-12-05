#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <vector>

class EnemyAIScript;
class EnemyHealthScript;
class GameObject;

/// <summary>
/// 敵キャラクターの6アーキタイプ移動（ParallelChaser / Ambush / FlyBy / RushSurround / HeavyPursuer / Bomber）、
/// 頭上飛び越えジャンプ、扇状3アタックゾーン空中跳躍、BFS壁迂回・押し戻し、速度キャップ、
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
        RushSurround,   // 【拘束ラッシュ包囲型】湧いた方位を保ち360度包囲旋回しながらその場上空へ跳躍攻撃
        HeavyPursuer,   // 【大型重装追跡型】低速だが執拗にプレイヤーを追い続け、高威力攻撃を仕掛ける
        Bomber          // 【遠距離爆弾投擲型】遠距離を保ちつつ山なり爆弾を投擲する支援砲撃役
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

    /// <summary>
    /// 現在の移動アーキタイプ種別を取得します。
    /// </summary>
    EnemyType GetEnemyType() const { return enemyType_; }

    /// <summary>
    /// 移動アーキタイプ種別を設定します。
    /// </summary>
    void SetEnemyType(EnemyType type) { enemyType_ = type; }

    /// <summary>
    /// RushSurround型（360度包囲型）の初期包囲方位角（rad）を設定します。
    /// </summary>
    void SetSurroundAngle(float angleRad) { surroundAngle_ = angleRad; }

    /// <summary>
    /// RushSurround型（360度包囲型）の旋回方向（正: 時計回り / 負: 反時計回り）を設定します。
    /// </summary>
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

    /// <summary>
    /// 現在のY座標が攻撃阻止ダウン時の接地高さに到達しているかを判定します。
    /// </summary>
    bool IsAtDownGroundHeight(float currentY) const;

    /// <summary>
    /// 個体種別（通常敵／俊足敵／ボマー敵／重装敵）に応じた標準接地高さを取得します。
    /// </summary>
    float GetTargetGroundY() const;

    /// <summary>
    /// 個体種別（通常敵／俊足敵／ボマー敵／重装敵）に応じたダウン時接地高さを取得します。
    /// </summary>
    float GetTargetDownGroundY() const;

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

    /// <summary>
    /// 目標地点への直通視線を確認し、ビルが挟まっている場合は BFS 経路ウェイポイントへ自動迂回して移動させます。
    /// </summary>
    bool SteerTowardWithWallAvoidance(
        Vector3& inOutPos,
        const Vector3& goalPos,
        float moveSpeed,
        float bodyRadius,
        bool forceDetour = false);

    /// <summary>
    /// ビル壁押し戻しによって前進が止まっていないか（スタック状態）を更新します。
    /// </summary>
    void UpdateWallStuckState(
        const Vector3& beforeMovePos,
        const Vector3& afterPushoutPos,
        float expectedSpeed,
        float bodyRadius);

    void FinalizeHorizontalMovement(
        Vector3& inOutPos,
        const Vector3& prevPos,
        float expectedSpeed,
        float bodyRadius,
        bool applySpeedClamp);

    void UpdateParallelChaser(
        Vector3& inOutPos,
        const Vector3& playerPos,
        float basePitch,
        float baseYaw,
        int aiStateValue,
        float airbornePulseTimer);

    void UpdateFlyBy(Vector3& inOutPos, const Vector3& playerPos, float bodyRadius);

    void UpdateRushSurround(
        Vector3& inOutPos,
        const Vector3& playerPos,
        float basePitch,
        float baseYaw,
        int aiStateValue,
        float airbornePulseTimer);

    void UpdateAmbush(Vector3& inOutPos, const Vector3& playerPos, float bodyRadius);
    void UpdateHeavyPursuer(Vector3& inOutPos, const Vector3& playerPos, int aiStateValue, float bodyRadius);
    void UpdateBomber(Vector3& inOutPos, const Vector3& playerPos);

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
    static constexpr float kFastGroundYOffset = 0.54f;
    static constexpr float kBomberGroundYOffset = 0.88f;
    static constexpr float kHeavyGroundYOffset = 0.775f;
    static constexpr float kDownGroundYOffset = 0.42f;
    static constexpr float kFastDownGroundYOffset = 0.34f;
    static constexpr float kBomberDownGroundYOffset = 0.50f;
    static constexpr float kHeavyDownGroundYOffset = 0.56f;
    static constexpr float kDownDescendSpeed = 0.030f;
    static constexpr float kHeavyDownDescendSpeed = 0.020f;
    static constexpr float kWakeupRiseSpeed = 0.035f;
    static constexpr float kDownGroundEpsilon = 0.01f;
    static constexpr float kRetreatSideDistanceX = 7.5f;
    static constexpr float kRetreatLerpSpeed = 0.08f;
    static constexpr float kWallCheckMargin = 1.5f;
    static constexpr float kParallelLerpSpeed = 0.05f;
    static constexpr int kDefaultCruiseDuration = 80;
    static constexpr float kEnemyBodyRadius = 0.6f;
    static constexpr float kHeavyBodyRadius = 1.15f;
    static constexpr float kFlyBySpeed = 0.18f;
    static constexpr float kFastFlyBySpeed = 0.24f;
    static constexpr float kFastWeaveFreq = 0.14f;
    static constexpr float kFastWeaveSpeed = 0.09f;

    // HeavyPursuer型（低速・執拗追跡）定数
    static constexpr float kHeavyPursuerSpeed = 0.045f;
    static constexpr float kHeavyChargeSpeedMultiplier = 0.45f;
    static constexpr float kHeavyMinKeepDistance = 10.0f; // 大型機体が画面を圧迫しない適正追跡距離 (m)
    static constexpr float kHeavyMarchBobFreq = 0.14f;
    static constexpr float kHeavyMarchBobAmp = 0.06f;

    // Bomber型（中〜遠距離キープ＆緩やか左右ステップ：自機射程内に収める）定数
    static constexpr float kBomberMinKeepDistZ = 18.0f;      // これより近づかれたら後方へ下がる下限距離
    static constexpr float kBomberMaxKeepDistZ = 30.0f;      // これより遠ければ詰める上限距離（離れすぎ防止）
    static constexpr float kBomberIdealDistZ = 24.0f;        // 壁迂回・再展開時に目指す理想距離
    static constexpr float kBomberMoveSpeedZ = 0.09f;        // 遠距離距離調整の緩やか速度
    static constexpr float kBomberDetourSpeed = 0.14f;       // 壁裏から迂回する際の速度
    static constexpr float kBomberStrafeFreq = 0.032f;       // 左右ステップ周期
    static constexpr float kBomberStrafeSpeed = 0.035f;      // 左右ステップ速度
    static constexpr float kBomberBodyRadius = 0.75f;        // ビル押し出し半径

    // Ambush型（スナイパー：壁遮蔽・離れすぎ時の自動リポジション）定数
    static constexpr float kAmbushMaxHoldDistance = 28.0f;      // これ以上離れたら陣地移動を開始
    static constexpr float kAmbushStopMoveDistance = 22.0f;     // 視線確保かつこの距離内なら定点待機へ復帰
    static constexpr float kAmbushRepositionIdealDist = 20.0f;  // リポジション時に目指す自機前方距離
    static constexpr float kAmbushRepositionSpeed = 0.14f;      // リポジション移動速度
    static constexpr int kAmbushRepositionDelayFrames = 24;     // 遮蔽・離脱を検知してから動き出すまでの猶予 (0.4秒)

    // BFS壁迂回ナビ・スタック検知・緊急脱出定数
    static constexpr int kNavRefreshIntervalFrames = 12;        // BFSウェイポイント再計算間隔 (0.2秒)
    static constexpr float kNavWaypointArrivalDist = 1.6f;      // キャッシュ済みウェイポイント到達判定距離
    static constexpr float kNavLosRadiusRatio = 0.85f;          // 視線チェック時の体格マージン係数
    static constexpr int kWallStuckForceDetourFrames = 10;      // 連続壁詰まりで強制BFS迂回へ切り替える閾値
    static constexpr int kWallStuckEmergencyVaultFrames = 36;   // 軽量敵の緊急頭上飛び越え発動閾値
    static constexpr float kWallStuckMoveRatio = 0.25f;         // 期待速度に対する実移動量のスタック判定比率
    static constexpr float kWallStuckProbeMargin = 0.35f;       // 壁近接判定の追加余裕
    static constexpr float kParallelDetourSpeed = 0.22f;        // ParallelChaser壁迂回速度
    static constexpr float kRushDetourSpeed = 0.20f;            // RushSurround壁迂回速度
    static constexpr float kFastFlyByProbeDist = 3.5f;          // FlyBy前方ビル先読み距離
    static constexpr float kFastFlyByLookaheadZ = 14.0f;        // FlyBy迂回時の前方目標オフセット
    static constexpr float kFastFlyBySideOffset = 4.0f;         // FlyBy迂回時の横オフセット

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
    float fastWeaveTimer_ = 0.0f;

    // RushSurround型状態
    float surroundAngle_ = 0.0f;
    float surroundStrafeDir_ = kPositiveSide;

    // 頭上飛び越えジャンプ状態
    bool isVaulting_ = false;
    int vaultTimer_ = 0;
    float vaultStartX_ = 0.0f;
    float vaultTargetX_ = 0.0f;
    float heavyMarchTimer_ = 0.0f;
    float bomberStrafeTimer_ = 0.0f;

    // BFS壁迂回ナビキャッシュ＆スタック検知状態
    Vector3 cachedNavWaypoint_ = { 0.0f, 0.0f, 0.0f };
    bool hasCachedNavWaypoint_ = false;
    int navRefreshTimer_ = 0;
    int wallStuckFrames_ = 0;
    int ambushLostLosFrames_ = 0;

    static inline int sNextZoneIndex_ = 0;
    static inline std::vector<EnemyMovementScript*> sActiveMovers_;
};
