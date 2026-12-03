#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>

class SpriteObject;

/// <summary>
/// 自機のHP管理、被弾後無敵時間＆点滅、画面被弾演出（赤フラッシュ・ダメージビネット）、
/// および撃墜時の死亡溶解アニメーションを制御するスクリプトコンポーネント
/// </summary>
class PlayerHealthScript : public ScriptComponent {
public:
    PlayerHealthScript();
    ~PlayerHealthScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 敵弾・建物接触等から被弾した際のダメージ処理を実行します。
    /// HPが0以下になった場合に死亡フラグ（isDead_）と溶解演出（isMelting_）を開始します。
    /// </summary>
    /// <param name="amount">受けるダメージ量</param>
    void TakeDamage(int amount);

    /// <summary>
    /// アップグレード「アーマー＆リペア」による最大HP加算およびHP回復を適用します。
    /// </summary>
    void ApplyArmorRepairUpgrade(int maxHpBonus, int healAmount);

    /// <summary>
    /// 自機の現在HPを取得します。
    /// </summary>
    int GetHp() const { return hp_; }

    /// <summary>
    /// 自機の最大HPを取得します。
    /// </summary>
    int GetMaxHp() const { return maxHp_; }

    /// <summary>
    /// 自機の死亡状態（撃墜済みか）を取得します。
    /// </summary>
    bool IsDead() const { return isDead_; }

    /// <summary>
    /// 死亡溶解演出が進行中であるかを取得します。
    /// </summary>
    bool IsMelting() const { return isMelting_; }

    /// <summary>
    /// 死亡演出が完全に終了したか（シーン遷移許可フラグ）を取得します。
    /// </summary>
    bool IsDeathAnimationFinished() const { return isDead_ && !isMelting_; }

    /// <summary>
    /// 被弾後の無敵時間中であるかを取得します。
    /// </summary>
    bool IsInvincible() const { return invincibilityTimer_ > 0; }

private:
    /// <summary>
    /// 被弾演出用スプライト（赤フラッシュ・ダメージビネット）を遅延初期化します。
    /// </summary>
    void EnsureDamageVisuals();

    /// <summary>
    /// 敵に撃墜された際の「とけるような死亡演出」を更新します。
    /// </summary>
    void UpdateDeathMeltAnimation();

private:
    // HP・無敵・点滅定数 (マジックナンバー排除)
    static constexpr int kDefaultMaxHp = 10;
    static constexpr int kMinHpLimit = 1;
    static constexpr int kMaxHpLimit = 100;
    static constexpr int kDefaultInvincibilityDuration = 45; // 被弾後の無敵フレーム数 (約0.75秒)
    static constexpr int kDamageFlashCycle = 6;              // 被弾点滅の周期フレーム数
    static constexpr int kFlashParityDivisor = 2;
    static constexpr Vector4 kDefaultOriginalColor = { 0.0f, 0.3f, 1.0f, 1.0f };
    static constexpr Vector4 kInvincibleFlashColor = { 1.0f, 0.2f, 0.2f, 0.5f };

    // 死亡溶解演出定数 (マジックナンバー排除)
    static constexpr int kDeathMeltDuration = 100;              // 死亡演出全体フレーム数 (約1.67秒)
    static constexpr int kCameraAlignFrames = 22;               // カメラ正面回り込み待機フレーム数 (約0.36秒)
    static constexpr float kMeltHorizontalSpreadFactor = 2.0f;  // 溶解時の横方向液状化拡大率
    static constexpr float kMeltVerticalCollapseFactor = 0.95f; // 溶解時の縦方向圧縮率
    static constexpr float kDeathShakeIntensity = 0.04f;        // 正面カメラ移動中の被弾微震動強度
    static constexpr float kRandOffsetCenter = 0.5f;
    static constexpr float kMeltSinkSpeed = 0.015f;
    static constexpr int kBubbleInterval = 10;
    static constexpr uint32_t kHitSmokeCount = 30;
    static constexpr uint32_t kMeltBurstCount = 80;
    static constexpr uint32_t kMeltStepCount = 20;
    static constexpr float kMinSinkGroundY = 0.05f;
    static constexpr float kMeltSmokeMaxProgress = 0.85f;
    static constexpr float kMeltColorRedWeight = 0.3f;
    static constexpr float kMeltColorBlueWeight = 0.4f;
    static constexpr float kMeltColorTargetRed = 0.15f;
    static constexpr float kMeltColorTargetBlue = 0.25f;
    static constexpr float kMeltColorGreen = 0.02f;
    static constexpr Vector4 kMeltAlignFlashColor = { 1.0f, 0.3f, 0.3f, 1.0f };

    // 被弾ダメージビネット（画面外周の赤い靄）＆ 瞬間赤フラッシュ定数 (マジックナンバー排除)
    static constexpr float kDamageVignetteInitialAlpha = 0.85f; // 被弾瞬間の靄の最大濃度
    static constexpr float kDamageVignetteFadeSpeed = 0.022f;   // 靄の減衰速度（約38フレーム＝約0.63秒）
    static constexpr float kDamageFlashInitialAlpha = 0.18f;    // 被弾瞬間の全画面赤フラッシュ濃度
    static constexpr float kDamageFlashFadeSpeed = 0.015f;      // フラッシュの減衰速度
    static constexpr float kMinVisibleAlpha = 0.005f;           // 描画打ち切り最小アルファ閾値
    static constexpr Vector4 kDamageVignetteColor = { 1.0f, 0.2f, 0.2f, 1.0f }; // 鮮烈な血煙レッド
    static constexpr Vector4 kDamageFlashColor = { 1.0f, 0.1f, 0.1f, 1.0f };    // 被弾フラッシュレッド

    // メンバ変数
    int maxHp_ = kDefaultMaxHp;
    int hp_ = kDefaultMaxHp;
    int invincibilityTimer_ = 0;
    Vector4 originalColor_ = kDefaultOriginalColor;
    bool isOriginalColorSaved_ = false;
    bool isDead_ = false;

    // 死亡溶解演出状態
    bool isMelting_ = false;
    int meltTimer_ = 0;
    Vector3 initialScale_ = { 1.0f, 1.0f, 1.0f };
    bool isInitialScaleSaved_ = false;
    Vector3 initialPos_ = { 0.0f, 0.0f, 0.0f };
    bool isInitialPosSaved_ = false;

    // 2D被弾演出スプライト
    std::unique_ptr<SpriteObject> damageVignetteSprite_;
    std::unique_ptr<SpriteObject> damageFlashSprite_;
    float damageVignetteAlpha_ = 0.0f;
    float damageFlashAlpha_ = 0.0f;
};
