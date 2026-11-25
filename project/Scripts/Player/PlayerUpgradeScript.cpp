#include "Scripts/Player/PlayerUpgradeScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/PlayerWeaponScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include <algorithm>
#include <random>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(PlayerUpgradeScript)

PlayerUpgradeScript::PlayerUpgradeScript()
    : ScriptComponent("PlayerUpgradeScript") {
}

void PlayerUpgradeScript::Awake() {
    playerLevel_ = kInitialPlayerLevel;
    currentExp_ = 0;
    expToNextLevel_ = kInitialExpToNextLevel;
    pendingExpToAdd_ = 0;
    pendingLevelUps_ = 0;
    bulletDamage_ = kDefaultBulletDamage;
    multiShotCount_ = kDefaultMultiShotCount;
    bulletPierceCount_ = kDefaultPierceCount;
    vacuumSpeedMultiplier_ = kInitialVacuumSpeedMultiplier;
    vacuumRangeBonus_ = kInitialVacuumRangeBonus;
    vacuumConeCosBonus_ = kInitialVacuumConeCosBonus;
    upgradeLevels_.fill(0);
    ownedUpgradeOrder_.clear();
}

void PlayerUpgradeScript::Start() {
}

void PlayerUpgradeScript::OnUpdate() {
    if (!owner_) {
        return;
    }

    // 自機が死亡または溶解演出中の場合はEXP処理を停止
    if (auto* healthScript = owner_->GetComponent<PlayerHealthScript>()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) {
            return;
        }
    }

    // レベルアップ3択選択中はEXPゲージ加算を一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // 獲得済みEXPを毎フレーム1ずつゲージへ滑らかに加算（満タン到達でレベルアップ予約）
    ProcessExpTick();
}

void PlayerUpgradeScript::GainExp(int amount) {
    if (amount <= 0) return;

    // 一気に増やさず待機キューへ積み、毎フレーム1ずつゲージへ加算する
    pendingExpToAdd_ += amount;
}

void PlayerUpgradeScript::ProcessExpTick() {
    if (pendingExpToAdd_ <= 0 || pendingLevelUps_ > 0) {
        return;
    }

    int addStep = (std::min)(pendingExpToAdd_, kExpTickAddPerFrame);
    currentExp_ += addStep;
    pendingExpToAdd_ -= addStep;

    if (currentExp_ >= expToNextLevel_) {
        currentExp_ -= expToNextLevel_;
        playerLevel_++;
        if (expToNextLevel_ <= kMaxExpToNextLevel / kExpNextLevelMultiplier) {
            expToNextLevel_ *= kExpNextLevelMultiplier;
        } else {
            expToNextLevel_ = kMaxExpToNextLevel;
        }
        pendingLevelUps_++;
    }
}

int PlayerUpgradeScript::GetUpgradeLevel(UpgradeType type) const {
    int idx = static_cast<int>(type);
    if (idx < 0 || idx >= kUpgradeTypeCount) return 0;
    return upgradeLevels_[idx];
}

int PlayerUpgradeScript::GetUpgradeMaxLevel(UpgradeType type) const {
    switch (type) {
    case UpgradeType::MultiShot:       return kMaxLvMultiShot;
    case UpgradeType::PiercingLaser:   return kMaxLvPiercing;
    case UpgradeType::HighPower:       return kMaxLvHighPower;
    case UpgradeType::RapidFire:       return kMaxLvRapidFire;
    case UpgradeType::ExtendedMag:     return kMaxLvExtendedMag;
    case UpgradeType::QuickReload:     return kMaxLvQuickReload;
    case UpgradeType::ArmorRepair:     return kMaxLvArmorRepair;
    case UpgradeType::SoulVacuumBoost: return kMaxLvSoulVacuum;
    default:                           return kFallbackMaxLevel;
    }
}

PlayerUpgradeScript::UpgradeCardInfo PlayerUpgradeScript::GetUpgradeCardInfo(UpgradeType type) const {
    constexpr Vector4 kWeaponGold   = { 1.00f, 0.82f, 0.22f, 1.0f };
    constexpr Vector4 kPowerRed     = { 1.00f, 0.30f, 0.26f, 1.0f };
    constexpr Vector4 kRapidOrange  = { 1.00f, 0.58f, 0.16f, 1.0f };
    constexpr Vector4 kHandleCyan   = { 0.22f, 0.88f, 1.00f, 1.0f };
    constexpr Vector4 kSurviveGreen = { 0.26f, 0.94f, 0.48f, 1.0f };
    constexpr Vector4 kVacuumPurple = { 0.82f, 0.36f, 1.00f, 1.0f };

    UpgradeCardInfo info{};
    info.type = type;
    info.currentLevel = GetUpgradeLevel(type);
    info.maxLevel = GetUpgradeMaxLevel(type);

    switch (type) {
    case UpgradeType::MultiShot:
        info.title = "マルチショット";
        info.categoryLabel = "武器変化";
        info.description = "同時発射弾数 +1 発\n扇状レーザーショットへ進化";
        info.themeColor = kWeaponGold;
        break;
    case UpgradeType::PiercingLaser:
        info.title = "貫通レーザー";
        info.categoryLabel = "武器変化";
        info.description = "敵貫通回数 +1\n命中しても奥の敵まで連続貫通";
        info.themeColor = kWeaponGold;
        break;
    case UpgradeType::HighPower:
        info.title = "ハイパワー弾";
        info.categoryLabel = "火力強化";
        info.description = "弾丸ダメージ +1 (HS2倍)\n高出力レーザーへ強化";
        info.themeColor = kPowerRed;
        break;
    case UpgradeType::RapidFire:
        info.title = "ラピッドファイア";
        info.categoryLabel = "連射強化";
        info.description = "連射速度UP ＆ 弾速 +15%\n超高速レーザーシャワー化";
        info.themeColor = kRapidOrange;
        break;
    case UpgradeType::ExtendedMag:
        info.title = "拡張マガジン";
        info.categoryLabel = "取り回し";
        info.description = "最大装弾数 +20 発\nさらに即座に全弾フル装填";
        info.themeColor = kHandleCyan;
        break;
    case UpgradeType::QuickReload:
        info.title = "クイックリロード";
        info.categoryLabel = "取り回し";
        info.description = "リロード時間 -22% 短縮\n停止リスクを大幅に軽減";
        info.themeColor = kHandleCyan;
        break;
    case UpgradeType::ArmorRepair:
        info.title = "アーマー＆リペア";
        info.categoryLabel = "生存強化";
        info.description = "最大HP +3 ＆ HP +5 回復\n耐久力を上げて即戦線復帰";
        info.themeColor = kSurviveGreen;
        break;
    case UpgradeType::SoulVacuumBoost:
        info.title = "ソウルバキューム改";
        info.categoryLabel = "吸引特化";
        info.description = "幽霊吸引速度 +45% ＆ 射程拡大\n除霊とEXP回収を一気に加速";
        info.themeColor = kVacuumPurple;
        break;
    default:
        break;
    }
    return info;
}

std::vector<PlayerUpgradeScript::UpgradeType> PlayerUpgradeScript::RollUpgradeChoices() const {
    std::vector<UpgradeType> candidates;
    candidates.reserve(kUpgradeTypeCount);
    for (int i = 0; i < kUpgradeTypeCount; ++i) {
        UpgradeType t = static_cast<UpgradeType>(i);
        if (GetUpgradeLevel(t) < GetUpgradeMaxLevel(t)) {
            candidates.push_back(t);
        }
    }

    // すべてMAXレベル到達済みの場合のフォールバック（繰り返し回復・火力枠）
    if (candidates.empty()) {
        candidates = { UpgradeType::ArmorRepair, UpgradeType::HighPower, UpgradeType::ExtendedMag };
    }

    static std::mt19937 sRng(std::random_device{}());
    std::shuffle(candidates.begin(), candidates.end(), sRng);

    if (static_cast<int>(candidates.size()) > kUpgradeChoiceCount) {
        candidates.resize(kUpgradeChoiceCount);
    }
    return candidates;
}

void PlayerUpgradeScript::ApplyUpgradeChoice(UpgradeType type) {
    if (pendingLevelUps_ > 0) {
        pendingLevelUps_--;
    }

    int idx = static_cast<int>(type);
    if (idx < 0 || idx >= kUpgradeTypeCount) return;

    int maxLv = GetUpgradeMaxLevel(type);
    if (upgradeLevels_[idx] == 0) {
        ownedUpgradeOrder_.push_back(type);
    }
    if (upgradeLevels_[idx] < maxLv) {
        upgradeLevels_[idx]++;
    }

    PlayerWeaponScript* weaponScript = owner_ ? owner_->GetComponent<PlayerWeaponScript>() : nullptr;

    switch (type) {
    case UpgradeType::MultiShot:
        multiShotCount_ = kDefaultMultiShotCount + upgradeLevels_[idx];
        break;
    case UpgradeType::PiercingLaser:
        bulletPierceCount_ = kDefaultPierceCount + upgradeLevels_[idx];
        break;
    case UpgradeType::HighPower:
        bulletDamage_ = kDefaultBulletDamage + upgradeLevels_[idx];
        break;
    case UpgradeType::RapidFire:
        if (weaponScript) {
            weaponScript->ApplyRapidFireUpgrade(upgradeLevels_[idx], kMinShotIntervalFrames, kRapidFireBulletSpeedBoost);
        }
        break;
    case UpgradeType::ExtendedMag:
        if (weaponScript) {
            weaponScript->ApplyExtendedMagUpgrade(kExtendedMagBonusAmmo);
        }
        break;
    case UpgradeType::QuickReload:
        if (weaponScript) {
            weaponScript->ApplyQuickReloadUpgrade(kQuickReloadTimeFactor, kMinReloadDurationFrames);
        }
        break;
    case UpgradeType::ArmorRepair:
        if (auto* healthScript = owner_ ? owner_->GetComponent<PlayerHealthScript>() : nullptr) {
            healthScript->ApplyArmorRepairUpgrade(kArmorRepairMaxHpBonus, kArmorRepairHealAmount);
        }
        break;
    case UpgradeType::SoulVacuumBoost:
        vacuumSpeedMultiplier_ = kInitialVacuumSpeedMultiplier + static_cast<float>(upgradeLevels_[idx]) * kVacuumSpeedBoostStep;
        vacuumRangeBonus_ = static_cast<float>(upgradeLevels_[idx]) * kVacuumRangeBoostStep;
        vacuumConeCosBonus_ = static_cast<float>(upgradeLevels_[idx]) * kVacuumConeCosReductionStep;
        break;
    default:
        break;
    }
}

void PlayerUpgradeScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.82f, 0.25f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【自機成長・アップグレード設定】");
    ImGui::Separator();

    ImGui::Text("LV.%d | EXP: %d / %d (待機加算: %d / 保留強化: %d)",
        playerLevel_, currentExp_, expToNextLevel_, pendingExpToAdd_, pendingLevelUps_);
    ImGui::Text("火力:%d | 同時発射:%d | 貫通:%d | 吸引倍率:%.2fx",
        bulletDamage_, multiShotCount_, bulletPierceCount_, vacuumSpeedMultiplier_);

    if (ImGui::Button("テスト: +40 EXP##TestGainExp40")) {
        GainExp(kExpPerGhostAbsorb);
    }
    ImGui::SameLine();
    if (ImGui::Button("テスト: 即レベルアップ##TestLevelUp")) {
        GainExp(expToNextLevel_);
    }
#endif
}
