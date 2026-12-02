#include "Scripts/Stage/MapGimmickDeployer.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Scripts/Stage/RestraintRushSpawnerScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Enemy/EnemySpawnZoneVisualScript.h"
#include "Engine/Component/GameObject.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cstdio>

namespace {
    constexpr float kZero = 0.0f;
    constexpr int kAreaDisplayOffset = 1;
    constexpr size_t kDisplayIndexOffset = 1;
    constexpr size_t kGimmickNameBufSize = 96;
}

void MapGimmickDeployer::DeployFromMapGrid(const MapGrid& mapGrid, const Vector3& mapWorldOrigin, int areaIndex) {
    ClearDeployed();

    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    bool showZones = true;
    if (auto* director = scene->GetDirector()) {
        if (auto* spawnMgr = director->GetScript<EnemySpawnManagerScript>()) {
            showZones = spawnMgr->IsAllHazardZonesVisible();
        }
    }

    char nameBuf[kGimmickNameBufSize];

    // 1. 敵スポーン地点の自動展開
    for (size_t i = 0; i < mapGrid.enemySpawns.size(); ++i) {
        const auto& spData = mapGrid.enemySpawns[i];
        const Vector3 worldPos = {
            mapWorldOrigin.x + spData.localPos.x,
            mapWorldOrigin.y + spData.localPos.y,
            mapWorldOrigin.z + spData.localPos.z
        };

        std::snprintf(nameBuf, sizeof(nameBuf), "MapSpawn_Area%d_%s_%02zu",
            areaIndex + kAreaDisplayOffset,
            spData.isBoss ? "Boss" : "Enemy",
            i + kDisplayIndexOffset);

        auto spawnObj = std::make_unique<GameObject>(nameBuf);
        spawnObj->SetTransient(true);
        spawnObj->SetPosition(worldPos);

        auto* spScript = spawnObj->AddComponent<EnemySpawnPointScript>();
        auto* visualScript = spawnObj->AddComponent<EnemySpawnZoneVisualScript>();
        if (spScript) {
            spScript->SetBoss(spData.isBoss);
            spScript->SetPrefabName(spData.prefabName.empty() ? kDefaultSpawnPrefabName : spData.prefabName);
            spScript->SetTargetArea(areaIndex);
            spScript->SetCount(spData.isBoss ? kMinSpawnEnemyCount : spData.count);
            spScript->SetSpawnRadius(spData.spawnRadius);
            spScript->SetSpreadRadius(spData.spreadRadius);
            spScript->SetUseCircleRadiusTrigger(spData.useCircleTrigger);
            spScript->SetTriggerMarginRadius(spData.triggerMarginRadius);
            spScript->SetTriggerZ((std::max)(kZero, mapWorldOrigin.z + spData.triggerLocalZ));
            spScript->SetEnemyType(spData.enemyType);
        }
        if (visualScript) {
            visualScript->SetShowHazardZone(showZones);
        }

        spawnedGimmickUuids_.push_back(spawnObj->GetUUID());
        scene->AddGameObject(std::move(spawnObj));
    }

    // 2. 拘束停止円・ラッシュトラップの自動展開
    for (size_t i = 0; i < mapGrid.restraintTraps.size(); ++i) {
        const auto& trapData = mapGrid.restraintTraps[i];
        const Vector3 worldPos = {
            mapWorldOrigin.x + trapData.localPos.x,
            mapWorldOrigin.y + trapData.localPos.y,
            mapWorldOrigin.z + trapData.localPos.z
        };

        std::snprintf(nameBuf, sizeof(nameBuf), "MapTrap_Area%d_%02zu",
            areaIndex + kAreaDisplayOffset,
            i + kDisplayIndexOffset);

        auto trapObj = std::make_unique<GameObject>(nameBuf);
        trapObj->SetTransient(true);
        trapObj->SetPosition(worldPos);

        if (auto* rushSpawner = trapObj->AddComponent<RestraintRushSpawnerScript>()) {
            rushSpawner->SetRushEnabled(trapData.triggerRush);
            rushSpawner->SetRushEnemyCount(trapData.rushEnemyCount);
        }
        if (auto* trapScript = trapObj->AddComponent<RestraintTrapScript>()) {
            trapScript->SetTargetArea(areaIndex);
            trapScript->SetTrapRadius(trapData.trapRadius);
            trapScript->SetTriggerRushOnActivate(trapData.triggerRush);
            trapScript->SetRushEnemyCount(trapData.rushEnemyCount);
            trapScript->SetAutoCalcDurationByEnemyCount(trapData.autoCalcDuration);
            trapScript->SetDurationPerEnemySec(trapData.durationPerEnemySec);
            if (!trapData.triggerRush || !trapData.autoCalcDuration) {
                trapScript->SetRestraintDurationSec(trapData.restraintDurationSec);
            }
        }

        spawnedGimmickUuids_.push_back(trapObj->GetUUID());
        scene->AddGameObject(std::move(trapObj));
    }

    NotifySpawnManagerRefresh();
}

void MapGimmickDeployer::ClearDeployed() {
    if (spawnedGimmickUuids_.empty()) return;

    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene) {
        std::vector<GameObject*> toDestroy;
        for (const auto& obj : scene->GetGameObjects()) {
            if (!obj) continue;
            const std::string& uuid = obj->GetUUID();
            if (std::find(spawnedGimmickUuids_.begin(), spawnedGimmickUuids_.end(), uuid) != spawnedGimmickUuids_.end()) {
                toDestroy.push_back(obj.get());
            }
        }
        for (auto* obj : toDestroy) {
            scene->DestroyGameObject(obj);
        }
    }

    spawnedGimmickUuids_.clear();
    NotifySpawnManagerRefresh();
}

void MapGimmickDeployer::NotifySpawnManagerRefresh() const {
    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene && scene->GetDirector()) {
        if (auto* spawnMgr = scene->GetDirector()->GetScript<EnemySpawnManagerScript>()) {
            spawnMgr->RefreshSpawnPoints();
        }
    }
}
