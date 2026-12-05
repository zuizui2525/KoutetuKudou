#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>

class EnemyHealthScript;
class EnemyMovementScript;

/// <summary>
/// 敵キャラクターの戦闘AIステートマシン（Aiming → AttackCharge → PounceStrike → UnavoidableAttack → Cooldown / Stun / Ghost）、
/// 射線遮蔽判定、攻撃チャージ演出、および敵弾発射を統括するコアAIスクリプト
/// </summary>
class EnemyAIScript : public ScriptComponent {
public:
    /// <summary>
    /// 敵キャラクターの戦闘AI行動ステート
    /// </summary>
    enum class AiState {
        Aiming,            // 照準・ロックオン（自機へ視線を同期）
        AttackCharge,      // 攻撃チャージ予兆（収束リング・点滅）
        PounceStrike,      // 溜め位置からの空中跳躍切り込み＆空中隙露出（カウンター絶好のチャンス）
        UnavoidableAttack, // 弾丸発射
        Cooldown,          // 攻撃後クールタイム
        Stun,              // 攻撃阻止後の緩降下＆2秒ダウン
        Ghost              // 撃破後の幽霊状態（視界妨害・右クリ吸収へ接続）
    };

    /// <summary>
    /// 攻撃阻止スタン中の詳細フェーズ（ゆっくり下降 → 地上2秒ダウン）
    /// </summary>
    enum class StunPhase {
        None,       // スタン中でない通常状態
        Descending, // 地面へ向けてゆっくり降下・崩れ落ち中
        Downed      // 地面で2秒間完全ダウン中
    };

    static constexpr float kAirborneBaseScaleMultiplier = 1.15f;

    EnemyAIScript();
    ~EnemyAIScript() override = default;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 敵が完全に消滅したかを EnemyHealthScript 経由で取得します。
    /// </summary>
    bool IsDead() const;

    /// <summary>
    /// 敵が幽霊状態（視界妨害・右クリ吸収可能）であるかを取得します。
    /// </summary>
    bool IsGhost() const { return aiState_ == AiState::Ghost && !IsDead(); }

    /// <summary>
    /// EnemyGhostScript からゴースト化遷移時に呼ばれ、AIステートを Ghost へ切り替え進行中攻撃を停止します。
    /// </summary>
    void NotifyEnterGhostState();

    /// <summary>
    /// 攻撃チャージ中・空中跳躍中の被弾によるカウンター阻止（スタン遷移）を試みます。
    /// 阻止が成立した場合は true を返します。
    /// </summary>
    bool TryInterruptAttack();

    /// <summary>
    /// 空中迎撃爆弾の爆風などにより、チャージ状態に関わらず敵を強制的に緩降下＆2秒ダウン状態へ移行します。
    /// </summary>
    bool ForceDown();

    /// <summary>
    /// 重装追跡敵（HeavyEnemy）用の高威力・長待機・長チャージ戦闘パラメータを一括適用します。
    /// </summary>
    void ConfigureForHeavy();

    /// <summary>
    /// 俊足突撃敵（FastEnemy）用の軽快チャージ・短クールタイム戦闘パラメータを適用します。
    /// </summary>
    void ConfigureForFast();

    /// <summary>
    /// 定点狙撃敵（Shooter）用の長射程・安定狙撃戦闘パラメータを適用します。
    /// </summary>
    void ConfigureForShooter();

    /// <summary>
    /// 遠距離爆弾投擲敵（BomberEnemy）用の超長射程・放物線爆弾投擲パラメータを適用します。
    /// </summary>
    void ConfigureForBomber();

    /// <summary>
    /// 追跡対象（プレイヤー）の GameObject ポインタを取得します。
    /// </summary>
    GameObject* GetTargetObject() const { return targetObject_; }

    /// <summary>
    /// 現在の戦闘AIステートを取得します。
    /// </summary>
    AiState GetAiState() const { return aiState_; }

    /// <summary>
    /// 戦闘AIステートを設定します。
    /// </summary>
    void SetAiState(AiState state) { aiState_ = state; }

    /// <summary>
    /// スタン状態中の詳細フェーズ（降下中／地上ダウン中）を取得します。
    /// </summary>
    StunPhase GetStunPhase() const { return stunPhase_; }

    /// <summary>
    /// 現在スタンまたはダウン状態（AiState::Stun）であるかを取得します。
    /// </summary>
    bool IsStunnedOrDowned() const { return aiState_ == AiState::Stun; }

    /// <summary>
    /// 現在地上での2秒完全ダウンフェーズ中であるかを取得します。
    /// </summary>
    bool IsDowned() const { return aiState_ == AiState::Stun && stunPhase_ == StunPhase::Downed; }

    /// <summary>
    /// 地上溜め（AttackCharge）から空中浮遊（PounceStrike）を経て攻撃発射に至るまでの統合攻撃進行度（0.0 〜 1.0）を実時間リニアに取得します。
    /// </summary>
    float GetOverallAttackProgress() const;

    /// <summary>
    /// 攻撃発射の直前フェーズ（クロス閃光・緊急警告タイミング）であるかを取得します。
    /// </summary>
    bool IsAttackImminent() const;

    /// <summary>
    /// 発射直前フェーズ内の進行度（0.0 〜 1.0、発射瞬間に 1.0）を取得します。
    /// </summary>
    float GetAttackImminentRatio() const;

private:
    /// <summary>
    /// 同一オーナー上の EnemyHealthScript / EnemyMovementScript 参照を解決します。
    /// </summary>
    EnemyHealthScript* ResolveHealthScript() const;
    EnemyMovementScript* ResolveMovementScript() const;

    /// <summary>
    /// カリング・視線同期・移動委譲・戦闘ステートマシン更新を実行します。
    /// </summary>
    void UpdateAI();
    void UpdateAimingState(
        const Vector3& pos,
        const Vector3& playerPos,
        float distToPlayer,
        EnemyMovementScript* movement,
        bool isHeavy,
        bool isShooter,
        bool isBomber);
    void UpdateAttackChargeState(Vector3& pos, EnemyHealthScript* health, bool isBomber);
    void UpdatePounceStrikeState(EnemyHealthScript* health, bool isHeavy);
    void UpdateUnavoidableAttackState(EnemyHealthScript* health, bool isBomber);
    void UpdateCooldownState(EnemyHealthScript* health);
    void UpdateStunState(const Vector3& pos, EnemyHealthScript* health, EnemyMovementScript* movement);

    /// <summary>
    /// 自機座標へ向けて敵弾（Bulletプレハブ）を射出します。
    /// </summary>
    void FireBullet();

    /// <summary>
    /// 遠距離ボマー敵用：自機の進行方向を軽く先読みした地点へゆったり放物線の空中迎撃爆弾を投擲します。
    /// </summary>
    void ThrowBomb();

    /// <summary>
    /// 自機との間に遮蔽物（建物）があるかをレイキャストサンプリングで判定します。
    /// </summary>
    bool HasLineOfSightToPlayer() const;

private:
    // 戦闘ステート＆攻撃定数
    static constexpr float kAttackGaugeSpeed = 0.016f;
    static constexpr float kFastAttackGaugeSpeed = 0.022f;     // 俊足敵: 素早いチャージ開始
    static constexpr float kBomberAttackGaugeSpeed = 0.014f;   // 遠距離ボマー: 約1.2秒溜め
    static constexpr float kHeavyAttackGaugeSpeed = 0.00833f;  // 重装敵: 約2.0秒の重厚チャージ
    static constexpr int kDefaultCooldownDuration = 120;
    static constexpr int kFastCooldownDuration = 90;           // 俊足敵: 1.5秒クールタイム
    static constexpr int kShooterCooldownDuration = 135;       // 狙撃敵: 2.25秒クールタイム
    static constexpr int kBomberCooldownDuration = 252;        // 遠距離ボマー: 4.2秒クールタイム（1発ずつ狙える間隔）
    static constexpr int kHeavyCooldownDuration = 300;         // 重装敵: 攻撃後クールタイム 5.0秒
    static constexpr int kAirborneVulnerableDuration = 300;
    static constexpr int kFastStrikeVulnerableDuration = 210;  // 俊足敵: 発射カウント 3.5秒
    static constexpr int kBomberStrikeVulnerableDuration = 140;// 遠距離ボマー: 投擲構え約2.3秒（計約3.5秒）
    static constexpr int kHeavyStrikeVulnerableDuration = 330; // 重装敵: 発射カウント 5.5秒（計約7.5秒）
    static constexpr int kAttackImminentFrames = 36;           // 発射直前0.6秒（60FPS基準）
    static constexpr int kDownDurationFrames = 120;            // 地上ダウン維持時間 2.0秒（60FPS基準）
    static constexpr int kGroundCollapseFrames = 18;           // 地上チャージ中断時の崩れ落ち移行時間 0.3秒
    static constexpr int kPostDownCooldownFrames = 60;         // ダウン復帰後の行動再開猶予 1.0秒
    static constexpr int kHeavyPostDownCooldownFrames = 180;   // 重装敵: ダウン復帰後猶予 3.0秒
    static constexpr int kDownWakeupBlinkFrames = 24;          // ダウン復帰直前の予兆点滅時間 0.4秒
    static constexpr int kRushSurroundAimDelayFrames = 24;
    static constexpr int kHeavyAimDelayFrames = 300;           // 重装敵: 攻撃モーション開始前の追跡準備 5.0秒

    // 同種敵の一斉攻撃を防ぐ個体別ランダムタイミングゆらぎ定数
    static constexpr int kNormalInitJitterMin = 0;
    static constexpr int kNormalInitJitterMax = 75;            // 通常敵初回ゆらぎ 0.0〜1.25秒
    static constexpr int kFastInitJitterMin = 0;
    static constexpr int kFastInitJitterMax = 45;              // 俊足敵初回ゆらぎ 0.0〜0.75秒
    static constexpr int kShooterInitJitterMin = 20;
    static constexpr int kShooterInitJitterMax = 110;          // 狙撃敵初回ゆらぎ 0.33〜1.83秒
    static constexpr int kHeavyInitJitterMin = 0;
    static constexpr int kHeavyInitJitterMax = 90;             // 重装敵初回ゆらぎ 0.0〜1.50秒
    static constexpr int kBomberInitJitterMin = 36;
    static constexpr int kBomberInitJitterMax = 108;           // ボマー初回ゆらぎ 0.60〜1.80秒
    static constexpr float kCooldownJitterRatio = 0.25f;       // 攻撃後・復帰後クールタイム ±25% 乱数ゆらぎ
    static constexpr int kMinJitteredCooldownFrames = 15;

    static constexpr int kEnemyBulletDamage = 1;
    static constexpr int kHeavyBulletDamage = 5;               // 重装敵: 自機HPの半分を削る高威力一撃
    static constexpr float kCullDistanceBack = 28.0f;          // 後方カリング消滅距離（振り返り視認しやすい距離）
    static constexpr float kHeavyCullDistanceBack = 45.0f;     // 重装敵: 後方追跡後に霧内で爆散消滅する距離
    static constexpr float kAmbushPerceptionRange = 40.0f;
    static constexpr float kShooterPerceptionRange = 42.0f;    // 狙撃敵: 自機が視認・反撃しやすい適正長射程
    static constexpr float kHeavyPerceptionRange = 65.0f;      // 重装敵: 遠距離からプレイヤーを捕捉
    static constexpr float kBomberPerceptionRange = 48.0f;     // 遠距離ボマー: 自機射程内で視認しやすい投擲レンジ
    static constexpr int kEnemyBulletMaxLifeTime = 180;        // 敵弾の最大生存フレーム数（途中消滅を防止）
    static constexpr float kBomberLaunchHeightOffset = 1.25f;  // ボマー頭上からの投擲開始高さオフセット
    static constexpr float kBomberLeadTimeRatio = 0.72f;       // 自機走行に対する着弾先読み係数
    static constexpr float kBomberMaxLeadDistance = 26.0f;     // 先読み最大距離キャップ (m)
    static constexpr float kBomberTargetLandingY = 0.65f;      // 着弾目標の基準高さ (m)
    static constexpr float kBomberBuildingPushRadius = 1.4f;   // 着弾点がビル内にめり込まない押し出し半径
    static constexpr float kBomberFrontAllowedBackOffset = 6.0f; // ボマーが自機の少し後ろまで投擲を許可する猶予
    static constexpr uint32_t kBomberLaunchSparkCount = 24;    // 投擲瞬間の頭上スパーク演出数
    static constexpr float kBulletSpawnOffsetZ = -1.0f;
    static constexpr float kHeavyBulletSpawnForwardOffset = 1.15f;
    static constexpr float kEnemyBulletSpeed = 0.35f;
    static constexpr float kHeavyBulletSpeed = 0.28f;
    static constexpr Vector3 kHeavyBulletVisualScale = { 0.42f, 0.42f, 0.90f };
    static constexpr float kHeavyBulletCollisionRadius = 0.36f;
    static constexpr float kChargeShakeIntensity = 0.05f;
    static constexpr float kAirbornePulseScaleDelta = 0.08f;
    static constexpr float kAirborneScalePulseFrequency = 6.0f;
    static constexpr float kAirbornePulseStep = 0.08f;

    // 依存コンポーネント参照
    mutable EnemyHealthScript* healthScript_ = nullptr;
    mutable EnemyMovementScript* movementScript_ = nullptr;

    // 戦闘ステート変数
    AiState aiState_ = AiState::Aiming;
    StunPhase stunPhase_ = StunPhase::None;
    float attackGauge_ = 0.0f;
    float attackGaugeSpeed_ = kAttackGaugeSpeed;
    int cooldownTimer_ = 0;
    int cooldownDuration_ = kDefaultCooldownDuration;
    int postDownCooldownFrames_ = kPostDownCooldownFrames;
    int strikeDurationFrames_ = kAirborneVulnerableDuration;
    int strikeVulnerableTimer_ = 0;
    int rushAimDelayTimer_ = 0;
    int heavyAimDelayFrames_ = kHeavyAimDelayFrames;
    int heavyAimDelayTimer_ = 0;
    int initialAttackJitterTimer_ = 0;
    int bulletDamage_ = kEnemyBulletDamage;
    int stunTimer_ = 0;
    int downCollapseTimer_ = 0;
    float stunAnimTimer_ = 0.0f;
    float currentDownPoseRatio_ = 0.0f;
    float downYawLock_ = 0.0f;
    float downRollSign_ = 1.0f;
    float airbornePulseTimer_ = 0.0f;
};
