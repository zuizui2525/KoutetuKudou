#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <array>
#include <string>
#include <vector>

/// <summary>
/// 自機の経験値（EXP）蓄積、レベルアップ予約、および全8種アップグレードの抽選・適用・強化パラメータを管理するスクリプトコンポーネント
/// </summary>
class PlayerUpgradeScript : public ScriptComponent {
public:
    /// <summary>
    /// ダダサバイバー風 3択アップグレード種別（全8種）
    /// </summary>
    enum class UpgradeType {
        MultiShot = 0,       // 武器変化: 同時発射弾数 +1（扇状レーザー）
        PiercingLaser = 1,   // 武器変化: 敵貫通回数 +1
        HighPower = 2,       // 火力強化: 弾丸威力 +1
        RapidFire = 3,       // 連射強化: 連射間隔短縮＆弾速UP
        ExtendedMag = 4,     // 取り回し: 最大装弾数 +20＆即フル装填
        QuickReload = 5,     // 取り回し: リロード時間 -22%短縮
        ArmorRepair = 6,     // 生存強化: 最大HP +3＆HP +5回復
        SoulVacuumBoost = 7, // 吸引特化: 幽霊吸引速度 +45%＆射程拡大
        Count = 8
    };

    static constexpr int kUpgradeTypeCount = static_cast<int>(UpgradeType::Count);
    static constexpr int kUpgradeChoiceCount = 3;
    static constexpr int kExpPerGhostAbsorb = 40; // 幽霊1体吸収時の獲得EXP

    /// <summary>
    /// 3択アップグレード選択カードおよびバフ一覧に表示する強化項目メタ情報
    /// </summary>
    struct UpgradeCardInfo {
        UpgradeType type = UpgradeType::MultiShot;
        std::string title;
        std::string categoryLabel;
        std::string description;
        Vector4 themeColor = { 1.0f, 1.0f, 1.0f, 1.0f };
        int currentLevel = 0;
        int maxLevel = 3;
    };

    PlayerUpgradeScript();
    ~PlayerUpgradeScript() override = default;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 経験値（EXP）を待機キューへ加算し、毎フレーム1ずつゲージへ反映します。
    /// 必要値に到達した場合はレベルアップと3択強化権利を予約します。
    /// </summary>
    void GainExp(int amount);

    /// <summary>
    /// 現在のプレイヤーレベルを取得します。
    /// </summary>
    int GetPlayerLevel() const { return playerLevel_; }

    /// <summary>
    /// 現在レベル内の蓄積済みEXPを取得します。
    /// </summary>
    int GetCurrentExp() const { return currentExp_; }

    /// <summary>
    /// 次のレベルアップに必要なEXP総量を取得します。
    /// </summary>
    int GetExpToNextLevel() const { return expToNextLevel_; }

    /// <summary>
    /// ゲージ加算待ちキューに残っている未反映EXP量を取得します。
    /// </summary>
    int GetPendingExpToAdd() const { return pendingExpToAdd_; }

    /// <summary>
    /// 未消化のレベルアップ3択権利が1回以上残っているかを取得します。
    /// </summary>
    bool HasPendingLevelUp() const { return pendingLevelUps_ > 0; }

    /// <summary>
    /// 未消化のレベルアップ3択権利の残回数を取得します。
    /// </summary>
    int GetPendingLevelUpCount() const { return pendingLevelUps_; }

    /// <summary>
    /// 指定した強化種別の現在レベルを取得します。
    /// </summary>
    int GetUpgradeLevel(UpgradeType type) const;

    /// <summary>
    /// 指定した強化種別の最大レベルを取得します。
    /// </summary>
    int GetUpgradeMaxLevel(UpgradeType type) const;

    /// <summary>
    /// 指定した強化種別のカード表示用メタ情報（タイトル・説明・現在/最大Lv・テーマ色）を取得します。
    /// </summary>
    UpgradeCardInfo GetUpgradeCardInfo(UpgradeType type) const;

    /// <summary>
    /// 未カンスト強化の中から重複なしで最大3種のアップグレード候補をランダム抽選します。
    /// </summary>
    std::vector<UpgradeType> RollUpgradeChoices() const;

    /// <summary>
    /// 選択された強化種別を自機（武器・HP・吸引等）へ適用し、レベルアップ権利を1消費します。
    /// </summary>
    void ApplyUpgradeChoice(UpgradeType type);

    /// <summary>
    /// 強化反映済みの自機弾1発あたり基礎ダメージ量を取得します。
    /// </summary>
    int GetBulletDamage() const { return bulletDamage_; }

    /// <summary>
    /// 強化反映済みの同時発射弾数（マルチショット数）を取得します。
    /// </summary>
    int GetMultiShotCount() const { return multiShotCount_; }

    /// <summary>
    /// 強化反映済みの自機弾の敵貫通回数を取得します。
    /// </summary>
    int GetBulletPierceCount() const { return bulletPierceCount_; }

    /// <summary>
    /// 強化反映済みの幽霊吸引ゲージ蓄積速度倍率を取得します。
    /// </summary>
    float GetVacuumSpeedMultiplier() const { return vacuumSpeedMultiplier_; }

    /// <summary>
    /// 強化反映済みの幽霊吸引射程の加算距離（m）を取得します。
    /// </summary>
    float GetVacuumRangeBonus() const { return vacuumRangeBonus_; }

    /// <summary>
    /// 強化反映済みの幽霊吸引コーン角コサイン緩和量を取得します。
    /// </summary>
    float GetVacuumConeCosBonus() const { return vacuumConeCosBonus_; }

    /// <summary>
    /// 取得済みのアップグレード種別一覧を取得順（バフスロット表示順）で取得します。
    /// </summary>
    const std::vector<UpgradeType>& GetOwnedUpgradeOrder() const { return ownedUpgradeOrder_; }

private:
    /// <summary>
    /// 待機キューに積まれたEXPを毎フレーム1ずつゲージへ加算し、必要値到達でレベルアップを予約します。
    /// </summary>
    void ProcessExpTick();

private:
    // アップグレード強化・レベル計算定数
    static constexpr int kInitialPlayerLevel = 1;               // 初期プレイヤーレベル
    static constexpr int kInitialExpToNextLevel = 100;          // Lv1->2 必要経験値 (以降レベルアップごとに2倍)
    static constexpr int kExpNextLevelMultiplier = 2;           // レベルアップごとの必要経験値倍率 (100 -> 200 -> 400 -> 800...)
    static constexpr int kMaxExpToNextLevel = 1000000;          // 必要経験値の安全上限キャップ
    static constexpr int kExpTickAddPerFrame = 1;               // 1フレームあたりにゲージへ加算するEXP量
    static constexpr int kDefaultBulletDamage = 1;              // 初期弾丸威力
    static constexpr int kDefaultMultiShotCount = 1;            // 初期同時発射数
    static constexpr int kDefaultPierceCount = 0;               // 初期敵貫通数
    static constexpr int kExtendedMagBonusAmmo = 20;            // 拡張マガジン1Lvあたりの最大装弾数加算
    static constexpr float kQuickReloadTimeFactor = 0.78f;      // クイックリロード1Lvあたりのリロード時間倍率 (-22%)
    static constexpr int kMinReloadDurationFrames = 21;         // リロード時間の下限フレーム数 (約0.35秒)
    static constexpr int kMinShotIntervalFrames = 1;            // 連射間隔の下限フレーム数（ラピッドファイア最大強化で毎フレーム連射）
    static constexpr float kRapidFireBulletSpeedBoost = 1.15f;  // ラピッドファイア1Lvあたりの弾速上昇倍率
    static constexpr int kArmorRepairMaxHpBonus = 3;            // アーマー＆リペア1Lvあたりの最大HP加算
    static constexpr int kArmorRepairHealAmount = 5;            // アーマー＆リペア取得時のHP回復量
    static constexpr float kInitialVacuumSpeedMultiplier = 1.0f;// 初期吸引速度倍率
    static constexpr float kInitialVacuumRangeBonus = 0.0f;     // 初期吸引射程加算
    static constexpr float kInitialVacuumConeCosBonus = 0.0f;   // 初期吸引コーン角拡大加算
    static constexpr float kVacuumSpeedBoostStep = 0.45f;       // ソウルバキューム改1Lvあたりの吸引速度加算 (+45%)
    static constexpr float kVacuumRangeBoostStep = 3.0f;        // ソウルバキューム改1Lvあたりの射程延長 (m)
    static constexpr float kVacuumConeCosReductionStep = 0.06f; // ソウルバキューム改1Lvあたりのコーン角拡大
    static constexpr int kFallbackMaxLevel = 1;                 // 未定義強化種別時のフォールバック最大レベル

    static constexpr int kMaxLvMultiShot = 3;
    static constexpr int kMaxLvPiercing = 3;
    static constexpr int kMaxLvHighPower = 5;
    static constexpr int kMaxLvRapidFire = 3;
    static constexpr int kMaxLvExtendedMag = 5;
    static constexpr int kMaxLvQuickReload = 4;
    static constexpr int kMaxLvArmorRepair = 5;
    static constexpr int kMaxLvSoulVacuum = 3;

    // メンバ変数
    int playerLevel_ = kInitialPlayerLevel;
    int currentExp_ = 0;
    int expToNextLevel_ = kInitialExpToNextLevel;
    int pendingExpToAdd_ = 0;
    int pendingLevelUps_ = 0;
    int bulletDamage_ = kDefaultBulletDamage;
    int multiShotCount_ = kDefaultMultiShotCount;
    int bulletPierceCount_ = kDefaultPierceCount;
    float vacuumSpeedMultiplier_ = kInitialVacuumSpeedMultiplier;
    float vacuumRangeBonus_ = kInitialVacuumRangeBonus;
    float vacuumConeCosBonus_ = kInitialVacuumConeCosBonus;
    std::array<int, kUpgradeTypeCount> upgradeLevels_{};
    std::vector<UpgradeType> ownedUpgradeOrder_;
};
