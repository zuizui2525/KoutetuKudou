#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Enemy/EnemySpawnZoneVisualScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Scripts/Stage/RestraintRushSpawnerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemySpawnManagerScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kPositiveSide = 1.0f;
    constexpr float kNegativeSide = -1.0f;
    constexpr int kEvenParityModulo = 2;
    constexpr int kNameBufSize = 64;
    constexpr int kMinAreaIndex = 0;
    constexpr int kAreaDisplayOffset = 1;
    constexpr float kEnemyGroundYOffset = 0.68f;
    constexpr float kDefaultTriggerZDistance = 25.0f;
    const std::string kEnemyPrefabName = "Enemy";
    const std::string kSpawnPointPrefix = "SpawnPoint_";
    const std::string kRestraintTrapPrefix = "RestraintTrap_";
    constexpr const char* kPlayerObjectName = "Player";

    struct WavePresetDef {
        Vector3 position;
        int areaIndex;
        float triggerZ;
        int count;
        float spreadRadius;
        bool isBoss;
    };

    struct TrapPresetDef {
        const char* name;
        Vector3 position;
        int areaIndex;
        float radius;
        int rushCount;
    };
}

EnemySpawnManagerScript::EnemySpawnManagerScript()
    : ScriptComponent("EnemySpawnManagerScript") {
}

void EnemySpawnManagerScript::Awake() {
    ResetSpawns();
}

void EnemySpawnManagerScript::Start() {
    // ギミック配置は各エリアの MapRendererScript がマップ JSON から自動展開するため、
    // 起動時のハードコード仮配置（SetupStage1Preset）自動生成は廃止し、シーン上の展開済みポイントを捕捉する
    RefreshSpawnPoints();
}

void EnemySpawnManagerScript::ResetSpawns(float startZ) {
    lastSpawnZ_ = startZ;

    RefreshSpawnPoints();
    for (auto* sp : cachedSpawnPoints_) {
        if (sp) {
            sp->ResetTrigger();
        }
    }
}

void EnemySpawnManagerScript::RefreshSpawnPoints() {
    cachedSpawnPoints_.clear();

    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj) continue;
        if (auto* sp = obj->GetComponent<EnemySpawnPointScript>()) {
            cachedSpawnPoints_.push_back(sp);
        }
    }
}

void EnemySpawnManagerScript::OnUpdate() {
    if (!enableSpawning_) return;

    GamePhaseControllerScript* phaseCtrl = GamePhaseControllerScript::GetInstance();
    if (!phaseCtrl && owner_) {
        phaseCtrl = owner_->GetComponent<GamePhaseControllerScript>();
    }
    if (!phaseCtrl) {
        auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
        if (scene && scene->GetDirector()) {
            phaseCtrl = scene->GetDirector()->GetScript<GamePhaseControllerScript>();
        }
    }
    if (phaseCtrl && phaseCtrl->GetCurrentPhase() != GamePhaseControllerScript::Phase::Play) {
        return;
    }

    if (!targetObject_) {
        auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
        if (scene) {
            for (const auto& obj : scene->GetGameObjects()) {
                if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                    targetObject_ = obj.get();
                    targetUUID_ = obj->GetUUID();
                    break;
                }
            }
        }
    }

    if (!targetObject_) return;

    Vector3 playerPos = targetObject_->GetPosition();
    CheckSpawnPoints(playerPos);

    if (enablePeriodicFallback_) {
        CheckPeriodicFallback(playerPos);
    }
}

void EnemySpawnManagerScript::CheckSpawnPoints(const Vector3& playerPos) {
    if (cachedSpawnPoints_.empty()) {
        RefreshSpawnPoints();
    }

    for (auto* sp : cachedSpawnPoints_) {
        if (sp && !sp->HasTriggered()) {
            sp->CheckAndTrigger(playerPos, currentArea_);
        }
    }
}

void EnemySpawnManagerScript::CheckPeriodicFallback(const Vector3& playerPos) {
    if (playerPos.z - lastSpawnZ_ >= spawnIntervalZ_) {
        lastSpawnZ_ = playerPos.z;

        float sideSign = (std::rand() % kEvenParityModulo == 0) ? kPositiveSide : kNegativeSide;
        Vector3 spawnPos = {
            playerPos.x + sideSign * kSpawnOffsetSide,
            kEnemyGroundYOffset,
            playerPos.z + kSpawnOffsetBack
        };

        ScriptComponent::Instantiate(kEnemyPrefabName, spawnPos);
    }
}

GameObject* EnemySpawnManagerScript::CreateSpawnPoint(const Vector3& spawnPos, int areaIndex, bool isBoss) {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return nullptr;

    auto newObj = std::make_unique<GameObject>();
    char nameBuf[kNameBufSize];
    snprintf(nameBuf, sizeof(nameBuf), "%sArea%d_%s_%02zu",
        kSpawnPointPrefix.c_str(),
        areaIndex + 1,
        isBoss ? "Boss" : "Enemy",
        cachedSpawnPoints_.size() + 1);
    newObj->SetName(nameBuf);
    newObj->SetPosition(spawnPos);

    auto* spScript = newObj->AddComponent<EnemySpawnPointScript>();
    auto* visualScript = newObj->AddComponent<EnemySpawnZoneVisualScript>();
    if (spScript) {
        spScript->SetTargetArea(areaIndex);
        spScript->SetBoss(isBoss);
        spScript->SetTriggerZ((std::max)(kZero, spawnPos.z - kDefaultTriggerZDistance));
    }
    if (visualScript) {
        visualScript->SetShowHazardZone(showAllHazardZones_);
    }

    GameObject* rawPtr = newObj.get();
    scene->AddGameObject(std::move(newObj));
    RefreshSpawnPoints();

    return rawPtr;
}

GameObject* EnemySpawnManagerScript::CreateRestraintTrap(
    const Vector3& spawnPos,
    int areaIndex,
    float trapRadius,
    bool enableRush,
    int rushEnemyCount,
    const std::string& customName) {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return nullptr;

    const int clampedArea = (std::clamp)(areaIndex, kMinAreaIndex, kAreaCount - 1);
    const float clampedRadius = (std::clamp)(trapRadius, kMinTrapRadius, kMaxTrapRadius);
    const int clampedRushCount = (std::clamp)(rushEnemyCount, kMinTrapRushCount, kMaxTrapRushCount);

    std::string trapName = customName;
    if (trapName.empty()) {
        size_t nextNumber = 1;
        for (const auto* existingTrap : RestraintTrapScript::GetActiveTraps()) {
            if (existingTrap && existingTrap->GetTargetArea() == clampedArea) {
                ++nextNumber;
            }
        }

        char nameBuf[kNameBufSize];
        while (true) {
            snprintf(nameBuf, sizeof(nameBuf), "%sArea%d_%02zu",
                kRestraintTrapPrefix.c_str(),
                clampedArea + kAreaDisplayOffset,
                nextNumber);

            bool duplicateFound = false;
            for (const auto& obj : scene->GetGameObjects()) {
                if (obj && obj->GetName() == nameBuf) {
                    duplicateFound = true;
                    break;
                }
            }
            if (!duplicateFound) {
                trapName = nameBuf;
                break;
            }
            ++nextNumber;
        }
    }

    auto trapObj = std::make_unique<GameObject>();
    trapObj->SetName(trapName);
    trapObj->SetPosition(spawnPos);

    if (auto* rushSpawner = trapObj->AddComponent<RestraintRushSpawnerScript>()) {
        rushSpawner->SetRushEnabled(enableRush);
        rushSpawner->SetRushEnemyCount(clampedRushCount);
    }
    if (auto* trapScript = trapObj->AddComponent<RestraintTrapScript>()) {
        trapScript->SetTargetArea(clampedArea);
        trapScript->SetTrapRadius(clampedRadius);
        trapScript->SetTriggerRushOnActivate(enableRush);
        trapScript->SetRushEnemyCount(clampedRushCount);
    }

    GameObject* rawPtr = trapObj.get();
    scene->AddGameObject(std::move(trapObj));
    return rawPtr;
}

void EnemySpawnManagerScript::PreviewAllSpawns() {
    RefreshSpawnPoints();
    for (auto* sp : cachedSpawnPoints_) {
        if (sp) {
            sp->SpawnEnemies();
        }
    }
}

void EnemySpawnManagerScript::ClearPreviewEnemies() {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    std::vector<GameObject*> toDestroy;
    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj) continue;
        if (obj->GetComponent<EnemyAIScript>()) {
            obj->SetVisible(false);
            toDestroy.push_back(obj.get());
        }
    }

    for (auto* obj : toDestroy) {
        scene->DestroyGameObject(obj);
    }
}

void EnemySpawnManagerScript::SetupStage1Preset() {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    RefreshSpawnPoints();
    bool hasArea[kAreaCount] = { false, false, false, false };
    for (auto* sp : cachedSpawnPoints_) {
        if (!sp) continue;
        int a = sp->GetTargetArea();
        if (a >= 0 && a < kAreaCount) {
            hasArea[a] = true;
        }
    }

    // ステージ1（全4エリア: Area 0〜3）Wave 1〜16 仮配置プリセット定義
    static constexpr WavePresetDef kWavePresets[] = {
        // Area 0 (0m ~ 120m)
        { { 3.5f, 0.0f, 25.0f },   0, 0.0f,   1, 3.0f, false },
        { { 0.0f, 0.0f, 50.0f },   0, 25.0f,  2, 4.0f, false },
        { { 0.0f, 0.0f, 80.0f },   0, 55.0f,  3, 5.0f, false },
        { { -2.0f, 0.0f, 105.0f }, 0, 80.0f,  2, 3.5f, false },
        // Area 1 (120m ~ 240m)
        { { 12.0f, 0.0f, 145.0f },  1, 125.0f, 2, 3.0f, false },
        { { -10.0f, 0.0f, 175.0f }, 1, 155.0f, 3, 4.0f, false },
        { { 0.0f, 0.0f, 205.0f },   1, 185.0f, 3, 4.5f, false },
        { { -2.0f, 0.0f, 225.0f },  1, 205.0f, 2, 3.5f, false },
        // Area 2 (240m ~ 360m)
        { { 0.0f, 0.0f, 265.0f },   2, 245.0f, 2, 4.0f, false },
        { { -18.0f, 0.0f, 295.0f }, 2, 275.0f, 3, 3.5f, false },
        { { 18.0f, 0.0f, 295.0f },  2, 275.0f, 3, 3.5f, false },
        { { 0.0f, 0.0f, 345.0f },   2, 325.0f, 3, 5.0f, false },
        // Area 3 (360m ~ 480m)
        { { 0.0f, 0.0f, 385.0f },   3, 365.0f, 3, 4.0f, false },
        { { 0.0f, 0.0f, 415.0f },   3, 395.0f, 3, 3.0f, false },
        { { -6.0f, 0.0f, 445.0f },  3, 425.0f, 4, 4.5f, false },
        { { 0.0f, 0.0f, 465.0f },   3, 445.0f, 5, 6.0f, true  }
    };

    for (const auto& wave : kWavePresets) {
        if (wave.areaIndex < 0 || wave.areaIndex >= kAreaCount || hasArea[wave.areaIndex]) {
            continue;
        }
        if (GameObject* go = CreateSpawnPoint(wave.position, wave.areaIndex, wave.isBoss)) {
            if (auto* sp = go->GetComponent<EnemySpawnPointScript>()) {
                sp->SetTriggerZ(wave.triggerZ);
                sp->SetCount(wave.count);
                sp->SetSpreadRadius(wave.spreadRadius);
            }
        }
    }

    // 拘束停止円トラップ（Restraint Circle）戦略配置プリセット
    if (RestraintTrapScript::GetActiveTraps().empty()) {
        static constexpr TrapPresetDef kTrapPresets[] = {
            { "RestraintTrap_Area1_01", { -2.0f,  0.0f, 74.0f },  0, 4.5f, 3 },
            { "RestraintTrap_Area2_01", { 6.0f,   0.0f, 166.0f }, 1, 4.5f, 3 },
            { "RestraintTrap_Area2_02", { -12.0f, 0.0f, 206.0f }, 1, 4.2f, 4 },
            { "RestraintTrap_Area3_01", { -24.0f, 0.0f, 302.0f }, 2, 4.5f, 4 },
            { "RestraintTrap_Area3_02", { 0.0f,   0.0f, 326.0f }, 2, 4.8f, 5 },
            { "RestraintTrap_Area4_01", { 0.0f,   0.0f, 446.0f }, 3, 4.5f, 4 }
        };

        for (const auto& preset : kTrapPresets) {
            CreateRestraintTrap(
                preset.position,
                preset.areaIndex,
                preset.radius,
                true,
                preset.rushCount,
                preset.name);
        }
    }

    RefreshSpawnPoints();
}

void EnemySpawnManagerScript::SetAllHazardZonesVisible(bool visible) {
    showAllHazardZones_ = visible;
    RefreshSpawnPoints();
    for (auto* sp : cachedSpawnPoints_) {
        if (sp) {
            sp->SetShowHazardZone(visible);
        }
    }
}

void EnemySpawnManagerScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.8f, 0.4f, 1.0f, 1.0f };
    ImGui::TextColored(kHeaderColor, "【敵スポーン管理 (Runtime)】");
    ImGui::Separator();

    ImGui::Checkbox("スポーン処理有効##EnableSpawning", &enableSpawning_);
    ImGui::SameLine();
    ImGui::Checkbox("自動定期湧き(フォールバック)##EnableFallback", &enablePeriodicFallback_);

    ImGui::Text("現在エリア: Area %d (0~3) | 敵スポーン: %zu 箇所 | 拘束トラップ: %zu 箇所",
        currentArea_ + kAreaDisplayOffset,
        cachedSpawnPoints_.size(),
        RestraintTrapScript::GetActiveTraps().size());
#endif
}
