#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"

class EnemyHealthScript;
class EnemyMovementScript;

/// <summary>
/// 敵キャラクターの戦闘AIステートマシン（Aiming → AttackCharge → PounceStrike → UnavoidableAttack → Cooldown / Stun / Ghost）、
/// 射線遮蔽判定、攻撃チャージ演出、および敵弾発射を統括するコアAIスクリプト
/// </summary>
class EnemyAIScript : public ScriptComponent {
public:
    enum class AiState {
        Aiming,            // 照準・ロックオン（自機へ視線を同期）
        AttackCharge,      // 攻撃チャージ予兆（収束リング・点滅）
        PounceStrike,      // 溜め位置からの空中跳躍切り込み＆空中隙露出（カウンター絶好のチャンス）
        UnavoidableAttack, // 弾丸発射
        Cooldown,          // 攻撃後クールタイム
        Stun,              // 攻撃阻止スタン
        Ghost              // 撃破後の幽霊状態（視界妨害・右クリ吸収へ接続）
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
    /// 追跡対象（プレイヤー）の GameObject ポインタを取得します。
    /// </summary>
    GameObject* GetTargetObject() const { return targetObject_; }

    AiState GetAiState() const { return aiState_; }
    void SetAiState(AiState state) { aiState_ = state; }

    /// <summary>
    /// 地上溜め（AttackCharge）から空中浮遊（PounceStrike）を経て攻撃発射に至るまでの統合攻撃進行度（0.0 〜 1.0）を取得します。
    /// </summary>
    float GetOverallAttackProgress() const;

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

    /// <summary>
    /// 自機座標へ向けて敵弾（Bulletプレハブ）を射出します。
    /// </summary>
    void FireBullet();

    /// <summary>
    /// 自機との間に遮蔽物（建物）があるかをレイキャストサンプリングで判定します。
    /// </summary>
    bool HasLineOfSightToPlayer() const;

private:
    // 戦闘ステート＆攻撃定数
    static constexpr float kAttackGaugeSpeed = 0.016f;
    static constexpr float kChargePhaseRatio = 0.20f;
    static constexpr int kDefaultCooldownDuration = 120;
    static constexpr int kAirborneVulnerableDuration = 300;
    static constexpr int kStunDuration = 45;
    static constexpr int kRushSurroundAimDelayFrames = 24;
    static constexpr int kEnemyBulletDamage = 1;
    static constexpr float kCullDistanceBack = 40.0f;
    static constexpr float kAmbushPerceptionRange = 40.0f;
    static constexpr float kBulletSpawnOffsetZ = -1.0f;
    static constexpr float kEnemyBulletSpeed = 0.35f;
    static constexpr float kChargeShakeIntensity = 0.05f;
    static constexpr float kAirbornePulseScaleDelta = 0.08f;
    static constexpr float kAirborneScalePulseFrequency = 6.0f;
    static constexpr float kAirbornePulseStep = 0.08f;

    // 依存コンポーネント参照
    mutable EnemyHealthScript* healthScript_ = nullptr;
    mutable EnemyMovementScript* movementScript_ = nullptr;

    // 戦闘ステート変数
    AiState aiState_ = AiState::Aiming;
    float attackGauge_ = 0.0f;
    int cooldownTimer_ = 0;
    int cooldownDuration_ = kDefaultCooldownDuration;
    int strikeVulnerableTimer_ = 0;
    int rushAimDelayTimer_ = 0;
    int bulletDamage_ = kEnemyBulletDamage;
    int stunTimer_ = 0;
    float airbornePulseTimer_ = 0.0f;
};
