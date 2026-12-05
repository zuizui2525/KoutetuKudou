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
    /// <summary>
    /// 撃破崩壊演出のトリガー要因（プレイヤー撃破か、プレイヤー後方離脱によるカリング消滅か）
    /// </summary>
    enum class DefeatCause {
        KilledByPlayer, // プレイヤー攻撃でHP0になった通常撃破（通常敵は演出後に幽霊化）
        BackCull        // プレイヤー後方へ離脱したカリング消滅（撃破演出のみ・幽霊化／EXP／シェイクなし）
    };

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
    /// 敵が撃破・崩壊演出シーケンス再生中であるかを取得します。
    /// </summary>
    bool IsDying() const { return isDying_; }

    /// <summary>
    /// 共通の撃破崩壊演出を開始します（通常撃破・ボス撃破・プレイヤー後方カリング消滅で共用）。
    /// </summary>
    /// <param name="cause">撃破要因（BackCull 指定時は幽霊化・カメラシェイクを行わない）</param>
    void BeginDefeatSequence(DefeatCause cause);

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
    /// 出現這い上がり演出中であるかを取得します。
    /// </summary>
    bool IsSpawnIntroActive() const { return spawnIntroTimer_ > 0; }

    /// <summary>
    /// 出現演出の進行度（0.0 〜 1.0、完了後は 1.0）を取得します。
    /// </summary>
    float GetSpawnIntroProgress() const;

    /// <summary>
    /// 出現這い上がり演出中の現在Y座標を取得します。
    /// </summary>
    float GetCurrentSpawnIntroY() const { return currentSpawnIntroY_; }

    /// <summary>
    /// 出現這い上がり演出中の前傾ピッチ補正角（ラジアン）を取得します。
    /// </summary>
    float GetSpawnIntroPitchOffset() const;

    /// <summary>
    /// 出現這い上がり演出中の左右もがきロール補正角（ラジアン）を取得します。
    /// </summary>
    float GetSpawnIntroRollOffset() const;

    /// <summary>
    /// 敵種別に応じたテーマカラー（パーティクル・出現／撃破演出共用）を取得します。
    /// </summary>
    Vector4 GetArchetypeAccentColor() const;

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
    /// 地面下からのゾンビ風這い上がり・パーティクル・発光演出を開始します。
    /// </summary>
    void BeginSpawnIntro();

    /// <summary>
    /// 出現這い上がり演出中の足元土埃・霊気・火花パーティクルを放出します。
    /// </summary>
    void EmitSpawnCrawlParticles(const Vector3& basePos, bool isBurstStage) const;

    /// <summary>
    /// 出現演出および新出現アラートタイマーを毎フレーム更新します。
    /// </summary>
    void UpdateSpawnIntro();

    /// <summary>
    /// 撃破・崩壊演出シーケンスを毎フレーム更新し、完了時に幽霊化または完全消滅へ遷移します。
    /// </summary>
    void UpdateDefeatSequence();

    /// <summary>
    /// 撃破崩壊時の放射火花・残滓ウィスプ・衝撃波リング・GPUスパークを放出します。
    /// </summary>
    void EmitDefeatBurstParticles(const Vector3& burstPos, bool isBossBurst, bool isInitialBurst) const;

    /// <summary>
    /// 被弾フラッシュおよび縮みバウンドタイマーを更新し、満了時に元の見た目へ復元します。
    /// </summary>
    void UpdateHitReactions();

private:
    static constexpr int kMinHp = 1;
    static constexpr int kCriticalMultiplier = 2;
    static constexpr int kHitFlashDuration = 6;
    static constexpr float kHitKnockbackDist = 0.20f;
    static constexpr float kStunnedKnockbackMultiplier = 0.25f;
    static constexpr float kHeavyKnockbackMultiplier = 0.12f; // 重装敵の強いノックバック耐性
    static constexpr float kPreservePrefabScaleThreshold = 1.05f; // 大型プレハブ本来のスケールを保持する閾値
    static constexpr int kHitKnockbackCooldownFrames = 6; // 高速連射時の過剰ノックバック蓄積を防止
    static constexpr int kDefaultHitSquashDuration = 6;
    static constexpr Vector3 kHitSquashScale = { 1.10f, 0.90f, 1.10f };
    static constexpr float kCancelShakeIntensity = 0.10f;
    static constexpr float kCancelShakeDuration = 0.15f;
    static constexpr uint32_t kCancelSparkCount = 7;
    static constexpr uint32_t kCancelGpuSparkCount = 6;
    static constexpr float kCancelSparkScale = 0.56f;
    static constexpr float kCancelRingScaleMul = 1.95f;

    // 出現（登場）地面這い上がり演出定数
    static constexpr int kSpawnIntroDurationFrames = 42;          // 0.70秒（通常敵の這い上がり時間）
    static constexpr int kSpawnIntroLargeDurationFrames = 56;     // 0.93秒（重装・ボス敵の重厚這い上がり時間）
    static constexpr int kSpawnAlertDurationFrames = 72;          // 1.20秒（脅威レーダー新敵強調期間）
    static constexpr int kSpawnCrawlEmitIntervalFrames = 4;       // 這い上がり中の連続土埃・霊気放出間隔
    static constexpr float kSpawnEmergeDepthScaleMul = 1.15f;     // 地中開始深さ（本体スケール倍率）
    static constexpr float kSpawnCrawlPulseFreqCycles = 2.0f;     // もがき引き上げ脈動の周期回数
    static constexpr float kSpawnCrawlPulseAmp = 0.045f;          // もがき引き上げ上下脈動の振幅
    static constexpr float kSpawnCrawlPitchMaxRad = 0.48f;        // 這い上がり中の最大前傾角
    static constexpr float kSpawnCrawlRollAmpRad = 0.24f;         // 這い上がり中の左右もがきロール振幅
    static constexpr float kSpawnCrawlRollCycles = 2.5f;          // 左右もがきロールの振動回数
    static constexpr float kSpawnIntroStartWidthRatio = 0.72f;    // 這い上がり開始時の横幅スケール倍率
    static constexpr float kSpawnIntroStartHeightRatio = 1.12f;   // 這い上がり開始時の縦伸びスケール倍率
    static constexpr float kSpawnIntroPeakScaleRatio = 1.14f;     // 完全浮上時のオーバーシュート倍率
    static constexpr float kSpawnIntroPeakProgress = 0.80f;       // オーバーシュート頂点到達進行度
    static constexpr uint32_t kSpawnSparkCountNormal = 14;        // 出現開始GPUスパーク数（通常）
    static constexpr uint32_t kSpawnSparkCountLarge = 28;         // 出現開始GPUスパーク数（重装・ボス）
    static constexpr uint32_t kSpawnLandingSparkCount = 12;       // 這い上がり完了時の追加GPUスパーク数

    // 撃破・崩壊演出定数（通常撃破・ボス撃破・プレイヤー後方カリング消滅で共用）
    static constexpr int kDeathAnimNormalFrames = 16;             // 0.27秒（通常敵・後方消滅のキレのある爆散）
    static constexpr int kDeathAnimBossFrames = 38;               // 0.63秒（ボス敵の大型多段爆散）
    static constexpr int kBossMidBurstFrameA = 26;                // ボス多段爆散 途中破裂1
    static constexpr int kBossMidBurstFrameB = 14;                // ボス多段爆散 途中破裂2
    static constexpr float kDeathSwellEndRatio = 0.25f;           // 破裂前の急膨張フェーズ終端
    static constexpr float kDeathSwellPeakNormal = 1.32f;         // 通常敵の破裂膨張ピーク倍率
    static constexpr float kDeathSwellPeakBoss = 1.46f;           // ボス敵の破裂膨張ピーク倍率
    static constexpr float kDeathShrinkMinScale = 0.04f;          // 崩壊終端の最小スケール倍率
    static constexpr float kDeathSpinSpeedYaw = 0.42f;            // 崩壊中の高速スピン角速度（Yaw）
    static constexpr float kDeathSpinSpeedRoll = 0.26f;           // 崩壊中の傾き回転角速度（Roll）
    static constexpr float kDeathNormalShakeIntensity = 0.06f;    // 通常撃破時の軽カメラシェイク振幅
    static constexpr float kDeathNormalShakeDuration = 0.11f;     // 通常撃破時の軽カメラシェイク時間
    static constexpr float kDeathHeavyShakeIntensity = 0.13f;     // 重装撃破時の中カメラシェイク振幅
    static constexpr float kDeathHeavyShakeDuration = 0.22f;      // 重装撃破時の中カメラシェイク時間
    static constexpr float kDeathBossShakeIntensity = 0.24f;      // ボス撃破時の強カメラシェイク振幅
    static constexpr float kDeathBossShakeDuration = 0.42f;       // ボス撃破時の強カメラシェイク時間
    static constexpr int kDefaultLightingMode = 2;                // 標準 Half-Lambert ライティングモード

    int maxHp_ = kDefaultNormalHp;
    int hp_ = kDefaultNormalHp;
    bool isBoss_ = false;
    bool isHeavy_ = false;
    bool isFast_ = false;
    bool isShooter_ = false;
    bool isBomber_ = false;
    bool isDead_ = false;
    bool isDying_ = false;

    int hitFlashTimer_ = 0;
    int hitSquashTimer_ = 0;
    int hitKnockbackCooldownTimer_ = 0;

    int spawnIntroTimer_ = 0;
    int spawnIntroDuration_ = kSpawnIntroDurationFrames;
    int spawnAlertTimer_ = 0;
    int spawnElapsedFrames_ = 0;
    float spawnStartY_ = 0.0f;
    float spawnTargetY_ = 0.0f;
    float currentSpawnIntroY_ = 0.0f;
    float spawnCrawlRollSign_ = 1.0f;
    bool spawnIntroInitialized_ = false;

    int deathAnimTimer_ = 0;
    int deathAnimDuration_ = kDeathAnimNormalFrames;
    DefeatCause defeatCause_ = DefeatCause::KilledByPlayer;
    Vector3 deathOriginPos_ = { 0.0f, 0.0f, 0.0f };
    Vector3 deathBaseRot_ = { 0.0f, 0.0f, 0.0f };
    int originalLightingMode_ = kDefaultLightingMode;

    Vector4 originalColor_ = { 1.0f, 0.1f, 0.1f, 1.0f };
    Vector3 originalScale_ = { 1.0f, 1.0f, 1.0f };
    bool isOriginalScaleSaved_ = false;

    EnemyAIScript* enemyAI_ = nullptr;
    EnemyGhostScript* ghostScript_ = nullptr;
    EnemyMovementScript* movementScript_ = nullptr;
    GameObject* cachedPlayer_ = nullptr;
};
