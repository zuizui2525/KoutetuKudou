#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Enemy/EnemySpawnZoneVisualScript.h"
#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/PrefabManager.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemySpawnPointScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kDouble = 2.0f;

    // 敵種類別カラーパレット（3Dゾーン＆2Dミニマップ共用）
    constexpr Vector4 kNormalRingEditorColor = { 1.0f, 0.45f, 0.1f, 0.85f };
    constexpr Vector4 kNormalCylinderEditorColor = { 1.0f, 0.45f, 0.1f, 0.28f };
    constexpr Vector4 kNormalDiscEditorColor = { 1.0f, 0.45f, 0.1f, 0.45f };
    constexpr Vector4 kNormalRingPlayColor = { 1.0f, 0.45f, 0.1f, 0.85f };
    constexpr Vector4 kNormalDiscPlayColor = { 1.0f, 0.45f, 0.1f, 0.35f };
    constexpr Vector4 kNormalTextColor = { 1.0f, 0.90f, 0.4f, 1.0f };

    constexpr Vector4 kFastRingEditorColor = { 0.15f, 0.75f, 1.0f, 0.85f };
    constexpr Vector4 kFastCylinderEditorColor = { 0.15f, 0.75f, 1.0f, 0.28f };
    constexpr Vector4 kFastDiscEditorColor = { 0.15f, 0.75f, 1.0f, 0.45f };
    constexpr Vector4 kFastRingPlayColor = { 0.15f, 0.75f, 1.0f, 0.85f };
    constexpr Vector4 kFastDiscPlayColor = { 0.15f, 0.75f, 1.0f, 0.35f };
    constexpr Vector4 kFastTextColor = { 0.4f, 0.9f, 1.0f, 1.0f };

    constexpr Vector4 kShooterRingEditorColor = { 0.15f, 0.95f, 0.45f, 0.85f };
    constexpr Vector4 kShooterCylinderEditorColor = { 0.15f, 0.95f, 0.45f, 0.28f };
    constexpr Vector4 kShooterDiscEditorColor = { 0.15f, 0.95f, 0.45f, 0.45f };
    constexpr Vector4 kShooterRingPlayColor = { 0.15f, 0.95f, 0.45f, 0.85f };
    constexpr Vector4 kShooterDiscPlayColor = { 0.15f, 0.95f, 0.45f, 0.35f };
    constexpr Vector4 kShooterTextColor = { 0.4f, 1.0f, 0.7f, 1.0f };

    constexpr Vector4 kHeavyRingEditorColor = { 0.95f, 0.15f, 0.20f, 0.85f };
    constexpr Vector4 kHeavyCylinderEditorColor = { 0.95f, 0.15f, 0.20f, 0.28f };
    constexpr Vector4 kHeavyDiscEditorColor = { 0.95f, 0.15f, 0.20f, 0.45f };
    constexpr Vector4 kHeavyRingPlayColor = { 0.95f, 0.15f, 0.20f, 0.85f };
    constexpr Vector4 kHeavyDiscPlayColor = { 0.95f, 0.15f, 0.20f, 0.35f };
    constexpr Vector4 kHeavyTextColor = { 1.0f, 0.45f, 0.45f, 1.0f };

    constexpr Vector4 kBomberRingEditorColor = { 1.0f, 0.94f, 0.10f, 0.92f };
    constexpr Vector4 kBomberCylinderEditorColor = { 1.0f, 0.90f, 0.10f, 0.32f };
    constexpr Vector4 kBomberDiscEditorColor = { 1.0f, 0.92f, 0.12f, 0.46f };
    constexpr Vector4 kBomberRingPlayColor = { 1.0f, 0.94f, 0.10f, 0.92f };
    constexpr Vector4 kBomberDiscPlayColor = { 1.0f, 0.92f, 0.12f, 0.38f };
    constexpr Vector4 kBomberTextColor = { 1.0f, 0.98f, 0.42f, 1.0f };

    constexpr Vector4 kBossRingEditorColor = { 0.88f, 0.10f, 0.95f, 0.90f };
    constexpr Vector4 kBossCylinderEditorColor = { 0.82f, 0.05f, 0.90f, 0.35f };
    constexpr Vector4 kBossDiscEditorColor = { 0.88f, 0.10f, 0.95f, 0.50f };
    constexpr Vector4 kBossRingPlayColor = { 0.88f, 0.10f, 0.95f, 0.90f };
    constexpr Vector4 kBossDiscPlayColor = { 0.88f, 0.10f, 0.95f, 0.40f };
    constexpr Vector4 kBossTextColor = { 1.0f, 0.35f, 0.95f, 1.0f };

    // 敵出現瞬間のバーストパーティクル演出定数
    constexpr float kSpawnBurstElevation = 0.16f;
    constexpr float kSpawnBurstRingElevation = 0.08f;
    constexpr float kSpawnBurstRingAlpha = 0.92f;
    constexpr float kSpawnBossOuterRingMul = 1.25f;
    constexpr int kSpawnPerimeterBurstPoints = 14;
    constexpr int kSpawnBossPerimeterBurstPoints = 22;
    constexpr float kSpawnWispBurstScale = 1.65f;
    constexpr float kSpawnBossWispBurstScale = 2.40f;
    constexpr float kSpawnWispBurstRiseVel = 2.80f;
    constexpr float kSpawnBossWispBurstRiseVel = 4.20f;
    constexpr uint32_t kSpawnPerEnemySparkCount = 6;
    constexpr float kSpawnPerEnemySparkScale = 1.15f;
    constexpr float kUnitDepthScale = 1.0f;
}

EnemySpawnPointScript::EnemySpawnPointScript()
    : ScriptComponent("EnemySpawnPointScript") {
}

void EnemySpawnPointScript::Awake() {
    ResetTrigger();

    if (owner_ && autoSyncTriggerZWithPosition_ && triggerZ_ == kZero) {
        float currentZ = owner_->GetPosition().z;
        triggerZ_ = (std::max)(kZero, currentZ - kDefaultTriggerDistanceAhead);
    }
}

void EnemySpawnPointScript::ResetTrigger() {
    hasTriggered_ = false;
    if (owner_) {
        if (auto* visual = owner_->GetComponent<EnemySpawnZoneVisualScript>()) {
            visual->ResetFade();
        }
    }
}

bool EnemySpawnPointScript::IsShowHazardZone() const {
    if (owner_) {
        if (auto* visual = owner_->GetComponent<EnemySpawnZoneVisualScript>()) {
            return visual->IsShowHazardZone();
        }
    }
    return true;
}

void EnemySpawnPointScript::SetShowHazardZone(bool show) {
    if (owner_) {
        if (auto* visual = owner_->GetComponent<EnemySpawnZoneVisualScript>()) {
            visual->SetShowHazardZone(show);
        }
    }
}

EnemySpawnPointScript::HazardZoneColorTheme EnemySpawnPointScript::GetVisualColorTheme() const {
    if (isBoss_ || prefabName_ == kBossEnemyPrefab) {
        return {
            kBossRingEditorColor, kBossCylinderEditorColor, kBossDiscEditorColor,
            kBossRingPlayColor, kBossDiscPlayColor, kBossTextColor
        };
    }
    if (prefabName_.find("Fast") != std::string::npos || prefabName_.find("Rush") != std::string::npos) {
        return {
            kFastRingEditorColor, kFastCylinderEditorColor, kFastDiscEditorColor,
            kFastRingPlayColor, kFastDiscPlayColor, kFastTextColor
        };
    }
    if (prefabName_.find("Shoot") != std::string::npos || prefabName_.find("Range") != std::string::npos) {
        return {
            kShooterRingEditorColor, kShooterCylinderEditorColor, kShooterDiscEditorColor,
            kShooterRingPlayColor, kShooterDiscPlayColor, kShooterTextColor
        };
    }
    if (prefabName_.find("Heavy") != std::string::npos || prefabName_.find("Tank") != std::string::npos) {
        return {
            kHeavyRingEditorColor, kHeavyCylinderEditorColor, kHeavyDiscEditorColor,
            kHeavyRingPlayColor, kHeavyDiscPlayColor, kHeavyTextColor
        };
    }
    if (prefabName_.find("Bomber") != std::string::npos || prefabName_.find("Bomb") != std::string::npos) {
        return {
            kBomberRingEditorColor, kBomberCylinderEditorColor, kBomberDiscEditorColor,
            kBomberRingPlayColor, kBomberDiscPlayColor, kBomberTextColor
        };
    }
    return {
        kNormalRingEditorColor, kNormalCylinderEditorColor, kNormalDiscEditorColor,
        kNormalRingPlayColor, kNormalDiscPlayColor, kNormalTextColor
    };
}

std::string EnemySpawnPointScript::GetSpawnCountLevelText() const {
    if (isBoss_ || prefabName_ == kBossEnemyPrefab) {
        return "[★BOSS]";
    }

    std::string levelStr;
    if (count_ <= kFewCountThreshold) {
        levelStr = "少";
    } else if (count_ <= kMediumCountThreshold) {
        levelStr = "普";
    } else {
        levelStr = "多";
    }

    if (prefabName_ == kDefaultEnemyPrefab) {
        return "敵 [" + levelStr + "]";
    }
    return prefabName_ + " [" + levelStr + "]";
}

void EnemySpawnPointScript::SetBoss(bool boss) {
    isBoss_ = boss;
    prefabName_ = isBoss_ ? kBossEnemyPrefab : kDefaultEnemyPrefab;
    if (isBoss_) {
        count_ = 1;
        targetArea_ = kBossAreaIndex;
    }
}

void EnemySpawnPointScript::SetEnemyType(int type) {
    enemyType_ = std::clamp(type, kEnemyArchetypeMin, kEnemyArchetypeMax);
}

bool EnemySpawnPointScript::CheckAndTrigger(const Vector3& playerPos, int currentArea) {
    if (hasTriggered_ || targetArea_ != currentArea || !owner_) {
        return false;
    }

    if (useCircleRadiusTrigger_) {
        Vector3 centerPos = owner_->GetPosition();
        float dx = playerPos.x - centerPos.x;
        float dz = playerPos.z - centerPos.z;
        float distSq = dx * dx + dz * dz;
        float triggerRadius = GetEffectiveRadius() + triggerMarginRadius_;
        if (distSq <= triggerRadius * triggerRadius) {
            SpawnEnemies();
            hasTriggered_ = true;
            return true;
        }
    } else {
        if (playerPos.z >= triggerZ_) {
            SpawnEnemies();
            hasTriggered_ = true;
            return true;
        }
    }
    return false;
}

bool EnemySpawnPointScript::CheckAndTrigger(float playerPosZ, int currentArea) {
    Vector3 dummyPos = { kZero, kZero, playerPosZ };
    if (owner_) {
        dummyPos.x = owner_->GetPosition().x;
    }
    return CheckAndTrigger(dummyPos, currentArea);
}

std::vector<GameObject*> EnemySpawnPointScript::SpawnEnemies() {
    std::vector<GameObject*> spawnedList;
    if (!owner_) return spawnedList;

    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return spawnedList;

    Vector3 centerPos = owner_->GetPosition();
    Vector3 baseRot = owner_->GetRotate();
    const HazardZoneColorTheme theme = GetVisualColorTheme();

    // トリガー発火瞬間のゾーン出現衝撃波リング＆円周上昇バースト
    if (auto* effectMgr = EffectManager::GetInstance()) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            EffectPlayParam ringParam;
            ringParam.position = { centerPos.x, kSpawnBurstRingElevation, centerPos.z };
            ringParam.scale = { spawnRadius_, spawnRadius_, kUnitDepthScale };
            ringParam.colorOverride = {
                theme.ringEditor.x, theme.ringEditor.y, theme.ringEditor.z, kSpawnBurstRingAlpha
            };
            ringPool->EmitAt(1, ringParam);

            if (isBoss_) {
                const float outerRadius = spawnRadius_ * kSpawnBossOuterRingMul;
                ringParam.scale = { outerRadius, outerRadius, kUnitDepthScale };
                ringParam.colorOverride = {
                    theme.textColor.x, theme.textColor.y, theme.textColor.z, kSpawnBurstRingAlpha
                };
                ringPool->EmitAt(1, ringParam);
            }
        }

        if (auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName)) {
            const int burstPoints = isBoss_ ? kSpawnBossPerimeterBurstPoints : kSpawnPerimeterBurstPoints;
            const float angleStep = (kDouble * std::numbers::pi_v<float>) / static_cast<float>(burstPoints);
            const float wispScale = isBoss_ ? kSpawnBossWispBurstScale : kSpawnWispBurstScale;
            const float riseVel = isBoss_ ? kSpawnBossWispBurstRiseVel : kSpawnWispBurstRiseVel;

            EffectPlayParam wispParam;
            wispParam.scale = { wispScale, wispScale, wispScale };
            wispParam.velocityOverride = { kZero, riseVel, kZero };
            wispParam.colorOverride = {
                theme.textColor.x, theme.textColor.y, theme.textColor.z, kSpawnBurstRingAlpha
            };

            for (int p = 0; p < burstPoints; ++p) {
                const float angle = angleStep * static_cast<float>(p);
                wispParam.position = {
                    centerPos.x + spawnRadius_ * std::cos(angle),
                    kSpawnBurstElevation,
                    centerPos.z + spawnRadius_ * std::sin(angle)
                };
                wispPool->EmitAt(1, wispParam);
            }
        }
    }

    for (int i = 0; i < count_; ++i) {
        Vector3 spawnPos = centerPos;

        if (count_ > 1) {
            float placeRadius = (std::min)(spreadRadius_, spawnRadius_ * kSpreadRadiusMaxRatio);
            float angle = (static_cast<float>(i) / static_cast<float>(count_)) * kDouble * std::numbers::pi_v<float>;
            spawnPos.x += std::cos(angle) * placeRadius;
            spawnPos.z += std::sin(angle) * placeRadius;
        }

        if (auto* effectMgr = EffectManager::GetInstance()) {
            if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
                EffectPlayParam sparkParam;
                sparkParam.position = { spawnPos.x, kSpawnBurstElevation, spawnPos.z };
                sparkParam.scale = { kSpawnPerEnemySparkScale, kSpawnPerEnemySparkScale, kSpawnPerEnemySparkScale };
                sparkParam.colorOverride = {
                    theme.textColor.x, theme.textColor.y, theme.textColor.z, kSpawnBurstRingAlpha
                };
                sparkPool->EmitAt(kSpawnPerEnemySparkCount, sparkParam);
            }
        }

        auto enemyGo = PrefabManager::GetInstance().Instantiate(prefabName_, spawnPos, baseRot);
        if (enemyGo) {
            const bool isHeavyPrefab = (prefabName_ == kHeavySpawnPrefabName || prefabName_.find("Heavy") != std::string::npos);
            const bool isFastPrefab = (prefabName_ == kFastSpawnPrefabName || prefabName_.find("Fast") != std::string::npos);
            const bool isShooterPrefab = (prefabName_ == kShooterSpawnPrefabName || prefabName_.find("Shooter") != std::string::npos);
            const bool isBomberPrefab = (prefabName_ == kBomberSpawnPrefabName || prefabName_.find("Bomber") != std::string::npos);
            if (!isBoss_) {
                if (isHeavyPrefab) {
                    Vector3 heavyPos = enemyGo->GetPosition();
                    heavyPos.y = EnemyHealthScript::kHeavyEnemyBaseScale * kHalf;
                    enemyGo->SetPosition(heavyPos);
                    if (auto* health = enemyGo->GetComponent<EnemyHealthScript>()) {
                        health->SetHeavy(true);
                    }
                    if (auto* movement = enemyGo->GetComponent<EnemyMovementScript>()) {
                        movement->SetEnemyType(EnemyMovementScript::EnemyType::HeavyPursuer);
                    }
                    if (auto* ai = enemyGo->GetComponent<EnemyAIScript>()) {
                        ai->ConfigureForHeavy();
                    }
                } else if (isFastPrefab) {
                    Vector3 fastPos = enemyGo->GetPosition();
                    fastPos.y = EnemyHealthScript::kFastEnemyBaseScale;
                    enemyGo->SetPosition(fastPos);
                    if (auto* health = enemyGo->GetComponent<EnemyHealthScript>()) {
                        health->SetFast(true);
                    }
                    if (auto* movement = enemyGo->GetComponent<EnemyMovementScript>()) {
                        movement->SetEnemyType(EnemyMovementScript::EnemyType::FlyBy);
                    }
                    if (auto* ai = enemyGo->GetComponent<EnemyAIScript>()) {
                        ai->ConfigureForFast();
                    }
                } else if (isShooterPrefab) {
                    if (auto* health = enemyGo->GetComponent<EnemyHealthScript>()) {
                        health->SetShooter(true);
                    }
                    if (auto* movement = enemyGo->GetComponent<EnemyMovementScript>()) {
                        movement->SetEnemyType(EnemyMovementScript::EnemyType::Ambush);
                    }
                    if (auto* ai = enemyGo->GetComponent<EnemyAIScript>()) {
                        ai->ConfigureForShooter();
                    }
                } else if (isBomberPrefab) {
                    Vector3 bomberPos = enemyGo->GetPosition();
                    bomberPos.y = EnemyHealthScript::kBomberEnemyBaseScale;
                    enemyGo->SetPosition(bomberPos);
                    if (auto* health = enemyGo->GetComponent<EnemyHealthScript>()) {
                        health->SetBomber(true);
                    }
                    if (auto* movement = enemyGo->GetComponent<EnemyMovementScript>()) {
                        movement->SetEnemyType(EnemyMovementScript::EnemyType::Bomber);
                    }
                    if (auto* ai = enemyGo->GetComponent<EnemyAIScript>()) {
                        ai->ConfigureForBomber();
                    }
                } else if (auto* movement = enemyGo->GetComponent<EnemyMovementScript>()) {
                    const int clampedType = std::clamp(enemyType_, kEnemyArchetypeMin, kEnemyArchetypeMax);
                    movement->SetEnemyType(static_cast<EnemyMovementScript::EnemyType>(clampedType));
                }
            }
            GameObject* rawPtr = enemyGo.get();
            scene->AddGameObject(std::move(enemyGo));
            spawnedList.push_back(rawPtr);
        }
    }

    return spawnedList;
}

void EnemySpawnPointScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.6f, 0.2f, 1.0f };
    constexpr float kMinMargin = 0.0f;
    constexpr float kMaxMargin = 10.0f;
    constexpr float kMarginDragStep = 0.1f;
    constexpr float kTriggerZDragStep = 1.0f;
    constexpr float kMaxTriggerZ = 1000.0f;
    constexpr float kRadiusDragStep = 0.2f;

    ImGui::TextColored(kHeaderColor, "【敵スポーン地点設定 (Spawn Point)】");
    ImGui::Separator();

    ImGui::Text("出現状態: %s", hasTriggered_ ? "出現済み (Triggered)" : "待機中 (Ready)");
    if (hasTriggered_) {
        ImGui::SameLine();
        if (ImGui::Button("リセット##ResetTrigger")) {
            ResetTrigger();
        }
    }

    if (ImGui::Checkbox("ボス出現ポイント##IsBoss", &isBoss_)) {
        SetBoss(isBoss_);
    }

    const char* displayNames[] = {
        "Enemy (通常敵 - 橙)",
        "FastEnemy (俊足/突撃敵 - 水色)",
        "Shooter (遠距離/射撃敵 - 緑)",
        "HeavyEnemy (大型/重装敵 - 赤)",
        "BomberEnemy (遠距離爆弾投擲敵 - 黄橙)",
        "BossEnemy (ボス敵 - 紫)"
    };
    const char* prefabNames[] = {
        "Enemy",
        "FastEnemy",
        "Shooter",
        "HeavyEnemy",
        "BomberEnemy",
        "BossEnemy"
    };
    constexpr int kOptionCount = static_cast<int>(sizeof(displayNames) / sizeof(displayNames[0]));

    int currentIdx = 0;
    for (int i = 0; i < kOptionCount; ++i) {
        if (prefabName_ == prefabNames[i]) {
            currentIdx = i;
            break;
        }
    }

    if (ImGui::Combo("敵タイプ/プレハブ##PrefabSelect", &currentIdx, displayNames, kOptionCount)) {
        prefabName_ = prefabNames[currentIdx];
        SetBoss(currentIdx == (kOptionCount - 1));
        if (prefabName_ == kHeavySpawnPrefabName) {
            SetEnemyType(kEnemyArchetypeHeavyPursuer);
        } else if (prefabName_ == kFastSpawnPrefabName) {
            SetEnemyType(kEnemyArchetypeFlyBy);
        } else if (prefabName_ == kShooterSpawnPrefabName) {
            SetEnemyType(kEnemyArchetypeAmbush);
        } else if (prefabName_ == kBomberSpawnPrefabName) {
            SetEnemyType(kEnemyArchetypeBomber);
        }
    }

    if (!isBoss_) {
        constexpr const char* kArchetypeLabels[] = {
            "0: ParallelChaser (並走強襲)",
            "1: Ambush (待ち伏せ)",
            "2: FlyBy (突撃すれ違い)",
            "3: RushSurround (包囲ラッシュ)",
            "4: HeavyPursuer (大型重装追跡)",
            "5: Bomber (遠距離爆弾投擲)"
        };
        constexpr int kArchetypeCount = static_cast<int>(sizeof(kArchetypeLabels) / sizeof(kArchetypeLabels[0]));
        int archetypeIdx = std::clamp(enemyType_, kEnemyArchetypeMin, kEnemyArchetypeMax);
        if (ImGui::Combo("行動AIタイプ##EnemyArchetype", &archetypeIdx, kArchetypeLabels, kArchetypeCount)) {
            SetEnemyType(archetypeIdx);
        }
    }

    HazardZoneColorTheme theme = GetVisualColorTheme();
    std::string levelText = GetSpawnCountLevelText();
    ImGui::Text("現在の表示ラベル:");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(theme.textColor.x, theme.textColor.y, theme.textColor.z, theme.textColor.w), "%s", levelText.c_str());

    ImGui::SliderInt("所属エリア##TargetArea", &targetArea_, kMinAreaIndex, kMaxAreaIndex, "Area %d (0~3)");

    ImGui::Checkbox("円形エリア侵入で出現##UseCircleTrigger", &useCircleRadiusTrigger_);
    if (useCircleRadiusTrigger_) {
        ImGui::DragFloat("円感知マージン##TriggerMargin", &triggerMarginRadius_, kMarginDragStep, kMinMargin, kMaxMargin, "%.1f m");
        ImGui::TextDisabled("※自機がエディタ上の円（半径 %.1fm）に入ると敵が出現します", GetEffectiveRadius() + triggerMarginRadius_);
    } else {
        ImGui::DragFloat("出現トリガーZライン##TriggerZ", &triggerZ_, kTriggerZDragStep, kZero, kMaxTriggerZ, "%.1f m");
        if (owner_) {
            float ownerZ = owner_->GetPosition().z;
            ImGui::TextDisabled("配置位置Z: %.1f m (トリガーまで: %.1f m)", ownerZ, ownerZ - triggerZ_);
            if (ImGui::Button("配置位置の25m手前にトリガーを合わせる##AlignTrigger")) {
                triggerZ_ = (std::max)(kZero, ownerZ - kDefaultTriggerDistanceAhead);
            }
        }
    }

    ImGui::DragFloat("出現・感知円の半径##SpawnRadius", &spawnRadius_, kRadiusDragStep, kMinSpawnRadius, kMaxSpawnRadius, "%.1f m");

    if (!isBoss_) {
        ImGui::SliderInt("同時出現数##SpawnCount", &count_, kMinSpawnCount, kMaxSpawnCount, "%d 体");
        ImGui::SameLine();
        const char* levelSummary = (count_ <= kFewCountThreshold) ? "【少】" : (count_ <= kMediumCountThreshold) ? "【普】" : "【多】";
        ImGui::TextDisabled("%s", levelSummary);

        if (count_ > 1) {
            ImGui::DragFloat("分散半径##SpreadRadius", &spreadRadius_, kRadiusDragStep, kMinSpreadRadius, spawnRadius_, "%.1f m");
        }
    }

    ImGui::Separator();
    if (ImGui::Button("▶ この地点の敵をテスト生成##TestSpawnBtn")) {
        SpawnEnemies();
    }
#endif
}
