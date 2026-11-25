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
    static constexpr int kDefaultBossHp = 150;
    static constexpr float kEnemyBaseScale = 0.68f;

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

    int GetHp() const { return hp_; }
    int GetMaxHp() const { return maxHp_; }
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
    bool IsBoss() const { return isBoss_; }

    /// <summary>
    /// ラッシュ専用敵などのカスタム最大HPおよび現在HPを設定します。
    /// </summary>
    void SetCustomMaxHp(int hp);

    bool IsHitFlashing() const { return hitFlashTimer_ > 0; }

    const Vector4& GetOriginalColor() const { return originalColor_; }
    const Vector3& GetOriginalScale() const { return originalScale_; }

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
    /// 被弾フラッシュおよび縮みバウンドタイマーを更新し、満了時に元の見た目へ復元します。
    /// </summary>
    void UpdateHitReactions();

private:
    static constexpr int kMinHp = 1;
    static constexpr int kCriticalMultiplier = 2;
    static constexpr int kHitFlashDuration = 11;
    static constexpr float kHitKnockbackDist = 0.20f;
    static constexpr int kDefaultHitSquashDuration = 6;
    static constexpr Vector3 kHitSquashScale = { 1.12f, 0.86f, 1.12f };
    static constexpr float kCancelShakeIntensity = 0.12f;
    static constexpr float kCancelShakeDuration = 0.18f;
    static constexpr float kCancelImpactScale = 0.65f;

    int maxHp_ = kDefaultNormalHp;
    int hp_ = kDefaultNormalHp;
    bool isBoss_ = false;
    bool isDead_ = false;

    int hitFlashTimer_ = 0;
    int hitSquashTimer_ = 0;

    Vector4 originalColor_ = { 1.0f, 0.1f, 0.1f, 1.0f };
    Vector3 originalScale_ = { 1.0f, 1.0f, 1.0f };
    bool isOriginalScaleSaved_ = false;

    EnemyAIScript* enemyAI_ = nullptr;
    EnemyGhostScript* ghostScript_ = nullptr;
    EnemyMovementScript* movementScript_ = nullptr;
    GameObject* cachedPlayer_ = nullptr;
};
