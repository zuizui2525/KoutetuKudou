#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Generic/GenericScene.h"
#include <cstdlib>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemySpawnManagerScript)

namespace {
    constexpr float kPositiveSide = 1.0f;
    constexpr float kNegativeSide = -1.0f;
    constexpr int kEvenParityModulo = 2;
    constexpr int kAreaDisplayOffset = 1;
    constexpr float kEnemyGroundYOffset = 0.68f;
    const std::string kEnemyPrefabName = "Enemy";
    constexpr const char* kPlayerObjectName = "Player";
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

    ImGui::Text("現在エリア: Area %d (1~4) | 敵スポーン: %zu 箇所 | 拘束トラップ: %zu 箇所",
        currentArea_ + kAreaDisplayOffset,
        cachedSpawnPoints_.size(),
        RestraintTrapScript::GetActiveTraps().size());
#endif
}
