#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"

class EnemyAIScript;
class EnemyGhostScript;
class EnemyMovementScript;
class GameObject;

/// <summary>
/// 敵キャラクターのHP・ボス属性・部位別クリティカルダメージ・被弾リアクション
/// （被弾フラッシュ・ノックバック・縮みバウンド・攻撃阻止カウンター演出）および撃破遷移を管理するスクリプト
/// </summary>
class EnemyHealthScript : public ScriptComponent {
public:
    static constexpr int kDefaultNormalHp = 15;
    static constexpr int kDefaultFastHp = 8;
    static constexpr int kDefaultShooterHp = 12;
    static constexpr int kDefaultBomberHp = 18;
    static constexpr int kDefaultHeavyHp = 75;
    static constexpr int kDefaultBossHp = 150;
    static constexpr float kEnemyBaseScale = 0.68f;
    static constexpr float kFastEnemyBaseScale = 0.54f;
    static constexpr float kShooterEnemyBaseScale = 0.72f;
    static constexpr float kBomberEnemyBaseScale = 0.88f;
    static constexpr float kHeavyEnemyBaseScale = 1.55f;

    EnemyHealthScript();
    ~EnemyHealthScript() override = default;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 自機弾命中時の被弾ダメージ・被弾リアクション・カウンター阻止・撃破遷移を処理します。
    /// ヘッドショット（isCritical == true）の場合はダメージが2倍となり、鮮烈な赤フラッシュを適用します。
    /// </summary>
    /// <param name="amount">基礎ダメージ量</param>
    /// <param name="isCritical">頭部弱点への命中判定</param>
    void TakeDamage(int amount, bool isCritical = false);

    /// <summary>
    /// 敵の現在HPを取得します。
    /// </summary>
    int GetHp() const { return hp_; }

    /// <summary>
    /// 敵の最大HPを取得します。
    /// </summary>
    int GetMaxHp() const { return maxHp_; }

    /// <summary>
    /// 敵の現在HP割合（0.0〜1.0）を取得します。
    /// </summary>
    float GetHpRatio() const;

    /// <summary>
    /// 敵が完全に消滅（撃破・カリング・成仏）したかを取得します。
    /// </summary>
    bool IsDead() const { return isDead_; }

    /// <summary>
    /// カリング・成仏・ボス撃破時に敵を完全消滅状態へ遷移させます。
    /// </summary>
    void MarkDead(bool hideOwner = true);

    /// <summary>
    /// ボス属性を設定し、最大HPと現在HPを対応する標準値へ更新します。
    /// </summary>
    void SetBoss(bool isBoss);

    /// <summary>
    /// ボス敵であるかを取得します。
    /// </summary>
    bool IsBoss() const { return isBoss_; }

    /// <summary>
    /// 大型・高耐久の重装追跡敵属性を設定し、HP・基準スケール・AIパラメータを重装仕様へ更新します。
    /// </summary>
    void SetHeavy(bool isHeavy);

    /// <summary>
    /// 重装追跡敵（HeavyEnemy）であるかを取得します。
    /// </summary>
    bool IsHeavy() const { return isHeavy_; }

    /// <summary>
    /// 小型・俊足突撃敵属性を設定し、HP・基準スケール・AIパラメータを俊足仕様へ更新します。
    /// </summary>
    void SetFast(bool isFast);

    /// <summary>
    /// 俊足突撃敵（FastEnemy）であるかを取得します。
    /// </summary>
    bool IsFast() const { return isFast_; }

    /// <summary>
    /// 定点狙撃敵属性を設定し、HP・基準スケール・AIパラメータを狙撃仕様へ更新します。
    /// </summary>
    void SetShooter(bool isShooter);

    /// <summary>
    /// 定点狙撃敵（Shooter）であるかを取得します。
    /// </summary>
    bool IsShooter() const { return isShooter_; }

    /// <summary>
    /// 遠距離爆弾投擲敵（BomberEnemy）属性を設定し、HP・基準スケール・AIパラメータを投擲仕様へ更新します。
    /// </summary>
    void SetBomber(bool isBomber);

    /// <summary>
    /// 遠距離爆弾投擲敵（BomberEnemy）であるかを取得します。
    /// </summary>
    bool IsBomber() const { return isBomber_; }

    /// <summary>
    /// ラッシュ専用敵などのカスタム最大HPおよび現在HPを設定します。
    /// </summary>
    void SetCustomMaxHp(int hp);

    /// <summary>
    /// 現在被弾フラッシュ演出中であるかを取得します。
    /// </summary>
    bool IsHitFlashing() const { return hitFlashTimer_ > 0; }

    /// <summary>
    /// 現在被弾時の縮みバウンド演出中であるかを取得します。
    /// </summary>
    bool IsHitSquashing() const { return hitSquashTimer_ > 0; }

    /// <summary>
    /// 出現ドロップ＆スケール展開演出中であるかを取得します。
    /// </summary>
    bool IsSpawnIntroActive() const { return spawnIntroTimer_ > 0; }

    /// <summary>
    /// 出現演出の進行度（0.0 〜 1.0、完了後は 1.0）を取得します。
    /// </summary>
    float GetSpawnIntroProgress() const;

    /// <summary>
    /// 出現ドロップ演出中の現在Y座標を取得します。
    /// </summary>
    float GetCurrentSpawnIntroY() const { return currentSpawnIntroY_; }

    /// <summary>
    /// 新出現敵の脅威レーダー強調アラート期間中であるかを取得します。
    /// </summary>
    bool IsNewlySpawnedAlertActive() const { return spawnAlertTimer_ > 0; }

    /// <summary>
    /// 出現からの経過フレーム数を取得します（3D着地衝撃波リング等の同期用）。
    /// </summary>
    int GetSpawnElapsedFrames() const { return spawnElapsedFrames_; }

    /// <summary>
    /// 退避済みの元のメッシュ基本カラーを取得します。
    /// </summary>
    const Vector4& GetOriginalColor() const { return originalColor_; }

    /// <summary>
    /// 退避済みの基準スケールを取得します。
    /// </summary>
    const Vector3& GetOriginalScale() const { return originalScale_; }

    /// <summary>
    /// 基準スケールの退避が完了しているかを取得します。
    /// </summary>
    bool IsOriginalScaleSaved() const { return isOriginalScaleSaved_; }

    /// <summary>
    /// 基準スケールが未退避であれば標準敵スケールを適用・退避します。
    /// </summary>
    void EnsureOriginalScaleSaved();

    /// <summary>
    /// メッシュカラーを元の基本色へ復帰します（被弾フラッシュ中でない場合のみ）。
    /// </summary>
    void RestoreOriginalColor();

    /// <summary>
    /// オーナーのスケールを基準スケールへ復帰します。
    /// </summary>
    void RestoreOriginalScale();

    /// <summary>
    /// 幽霊状態遷移時などに進行中の被弾点滅・縮みバウンドタイマーをクリアします。
    /// </summary>
    void ClearHitReactions();

private:
    /// <summary>
    /// 同一オーナー上の EnemyAIScript 参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// 被弾ノックバック計算用のプレイヤー GameObject を取得します。
    /// </summary>
    GameObject* FindPlayerObject();

    /// <summary>
    /// 出現時のドロップ着地・オーバーシュート展開・スパーク演出を開始します。
    /// </summary>
    void BeginSpawnIntro();

    /// <summary>
    /// 出現演出および新出現アラートタイマーを毎フレーム更新します。
    /// </summary>
    void UpdateSpawnIntro();

    /// <summary>
    /// 被弾フラッシュおよび縮みバウンドタイマーを更新し、満了時に元の見た目へ復元します。
    /// </summary>
    void UpdateHitReactions();

private:
    static constexpr int kMinHp = 1;
    static constexpr int kCriticalMultiplier = 2;
    static constexpr int kHitFlashDuration = 11;
    static constexpr float kHitKnockbackDist = 0.20f;
    static constexpr float kStunnedKnockbackMultiplier = 0.25f;
    static constexpr float kHeavyKnockbackMultiplier = 0.12f; // 重装敵の強いノックバック耐性
    static constexpr float kPreservePrefabScaleThreshold = 1.05f; // 大型プレハブ本来のスケールを保持する閾値
    static constexpr int kHitKnockbackCooldownFrames = 6; // 高速連射時の過剰ノックバック蓄積を防止
    static constexpr int kDefaultHitSquashDuration = 6;
    static constexpr Vector3 kHitSquashScale = { 1.10f, 0.90f, 1.10f };
    static constexpr float kCancelShakeIntensity = 0.12f;
    static constexpr float kCancelShakeDuration = 0.18f;
    static constexpr float kCancelImpactScale = 0.65f;

    // 出現（登場）ドロップ＆展開演出定数
    static constexpr int kSpawnIntroDurationFrames = 30;          // 0.50秒（60FPS基準）
    static constexpr int kSpawnAlertDurationFrames = 72;          // 1.20秒（脅威レーダー新敵強調期間）
    static constexpr float kSpawnDropHeightNormal = 3.5f;         // 通常敵の上空ドロップ開始オフセット
    static constexpr float kSpawnDropHeightLarge = 5.5f;          // 重装・ボス敵の上空ドロップ開始オフセット
    static constexpr float kSpawnIntroStartScaleRatio = 0.15f;    // 出現開始時の最小スケール倍率
    static constexpr float kSpawnIntroPeakScaleRatio = 1.22f;     // オーバーシュート弾み時の最大スケール倍率
    static constexpr float kSpawnIntroPeakProgress = 0.72f;       // 弾み頂点に到達する進行度
    static constexpr uint32_t kSpawnSparkCountNormal = 18;        // 出現時GPUスパーク数（通常）
    static constexpr uint32_t kSpawnSparkCountLarge = 36;         // 出現時GPUスパーク数（重装・ボス）
    static constexpr uint32_t kSpawnLandingSparkCount = 14;       // 着地完了瞬間の追加スパーク数

    int maxHp_ = kDefaultNormalHp;
    int hp_ = kDefaultNormalHp;
    bool isBoss_ = false;
    bool isHeavy_ = false;
    bool isFast_ = false;
    bool isShooter_ = false;
    bool isBomber_ = false;
    bool isDead_ = false;

    int hitFlashTimer_ = 0;
    int hitSquashTimer_ = 0;
    int hitKnockbackCooldownTimer_ = 0;

    int spawnIntroTimer_ = 0;
    int spawnAlertTimer_ = 0;
    int spawnElapsedFrames_ = 0;
    float spawnDropStartY_ = 0.0f;
    float spawnDropTargetY_ = 0.0f;
    float currentSpawnIntroY_ = 0.0f;
    bool spawnIntroInitialized_ = false;

    Vector4 originalColor_ = { 1.0f, 0.1f, 0.1f, 1.0f };
    Vector3 originalScale_ = { 1.0f, 1.0f, 1.0f };
    bool isOriginalScaleSaved_ = false;

    EnemyAIScript* enemyAI_ = nullptr;
    EnemyGhostScript* ghostScript_ = nullptr;
    EnemyMovementScript* movementScript_ = nullptr;
    GameObject* cachedPlayer_ = nullptr;
};
