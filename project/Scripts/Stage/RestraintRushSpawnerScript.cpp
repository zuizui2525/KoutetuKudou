#include "Scripts/Stage/RestraintRushSpawnerScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(RestraintRushSpawnerScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kPositiveSide = 1.0f;
    constexpr float kNegativeSide = -1.0f;
    constexpr int kEvenParityModulo = 2;
    constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;
    constexpr float kDirEpsilon = 0.0001f;
    const std::string kRushEnemyPrefabName = "Enemy";

    // ラッシュ敵転送出現 足元限定リング定数（視界を遮らない地面リングのみ）
    constexpr float kRushRingElevation = 0.08f;
    constexpr float kRushRingRadius = 2.2f;
    constexpr float kRushUnitDepth = 1.0f;
    constexpr Vector4 kRushSpawnRingColor = { 1.0f, 0.20f, 0.55f, 0.80f };

    // 360度包囲配列（前方右→前方左→背後右死角→側方左死角→正面奥→右真横→左真横→真後ろ）
    constexpr float kRushRelativeAnglesDeg[] = {
        35.0f, -40.0f, 135.0f, -120.0f, 0.0f, 90.0f, -90.0f, 180.0f
    };
    constexpr size_t kRushAnglePatternCount = sizeof(kRushRelativeAnglesDeg) / sizeof(kRushRelativeAnglesDeg[0]);

    // 建物回避用の角度探索オフセット (度)
    constexpr float kSafeAngleOffsetsDeg[] = {
        0.0f, 25.0f, -25.0f, 50.0f, -50.0f, 80.0f, -80.0f, 115.0f, -115.0f
    };
}

RestraintRushSpawnerScript::RestraintRushSpawnerScript()
    : ScriptComponent("RestraintRushSpawnerScript") {
}

void RestraintRushSpawnerScript::Awake() {
    ResetRush();
}

void RestraintRushSpawnerScript::ResetRush() {
    rushSpawnedCount_ = 0;
    rushSpawnCooldown_ = 0;
    rushBaseForwardYaw_ = kZero;
}

void RestraintRushSpawnerScript::SetRushEnemyCount(int count) {
    rushEnemyCount_ = std::clamp(count, kMinRushEnemyCount, kMaxRushEnemyCount);
}

void RestraintRushSpawnerScript::BeginRush(GameObject* playerObj) {
    ResetRush();
    if (!triggerRushOnActivate_ || !playerObj) {
        return;
    }

    if (auto* playerScript = playerObj->GetComponent<PlayerControllerScript>()) {
        Vector3 fwd = playerScript->GetDirection();
        if (std::abs(fwd.x) > kDirEpsilon || std::abs(fwd.z) > kDirEpsilon) {
            rushBaseForwardYaw_ = std::atan2(fwd.x, fwd.z);
        }
    }

    if (rushEnemyCount_ > 0) {
        SpawnSingleRushEnemy(rushSpawnedCount_, playerObj);
        rushSpawnedCount_++;
        rushSpawnCooldown_ = kRushSpawnIntervalFrames;
    }
}

void RestraintRushSpawnerScript::UpdateRushWave(GameObject* playerObj) {
    if (!triggerRushOnActivate_ || !playerObj) {
        return;
    }
    if (rushSpawnedCount_ >= rushEnemyCount_) {
        return;
    }

    if (rushSpawnCooldown_ > 0) {
        rushSpawnCooldown_--;
        return;
    }

    SpawnSingleRushEnemy(rushSpawnedCount_, playerObj);
    rushSpawnedCount_++;
    rushSpawnCooldown_ = kRushSpawnIntervalFrames;
}

bool RestraintRushSpawnerScript::FindSafeRushSpawnPosition(
    const Vector3& playerPos,
    float desiredAngleRad,
    Vector3& outPos,
    float& outAngleRad) const {

    const float candidateDistances[] = { kRushSpawnDistanceFar, kRushSpawnDistanceNear };

    for (float dist : candidateDistances) {
        for (float offsetDeg : kSafeAngleOffsetsDeg) {
            float testAngle = desiredAngleRad + offsetDeg * kDegToRad;
            Vector3 candidate = {
                playerPos.x + std::sin(testAngle) * dist,
                kRushEnemyGroundY,
                playerPos.z + std::cos(testAngle) * dist
            };

            if (MapRendererScript::IsInsideBuilding(candidate, kRushBuildingSafeMargin)) {
                continue;
            }

            bool hasLos = true;
            for (int s = 1; s < kRushLosSampleSteps; ++s) {
                float t = static_cast<float>(s) / static_cast<float>(kRushLosSampleSteps);
                Vector3 samplePt = {
                    playerPos.x + (candidate.x - playerPos.x) * t,
                    kRushEnemyGroundY,
                    playerPos.z + (candidate.z - playerPos.z) * t
                };
                if (MapRendererScript::IsInsideBuilding(samplePt, kRushLosCheckRadius)) {
                    hasLos = false;
                    break;
                }
            }

            if (hasLos) {
                outPos = candidate;
                outAngleRad = testAngle;
                return true;
            }
        }
    }

    // 狭い空間フォールバック（壁押し戻し適用）
    Vector3 fallback = {
        playerPos.x + std::sin(desiredAngleRad) * kRushSpawnDistanceNear,
        kRushEnemyGroundY,
        playerPos.z + std::cos(desiredAngleRad) * kRushSpawnDistanceNear
    };
    Vector3 pushout = MapRendererScript::GetBuildingPushout(fallback, kRushBuildingSafeMargin);
    fallback.x += pushout.x;
    fallback.z += pushout.z;
    outPos = fallback;
    outAngleRad = desiredAngleRad;
    return false;
}

void RestraintRushSpawnerScript::SpawnSingleRushEnemy(int waveIndex, GameObject* playerObj) {
    if (!playerObj) return;

    Vector3 playerPos = playerObj->GetPosition();
    size_t angleIdx = static_cast<size_t>(waveIndex) % kRushAnglePatternCount;
    float desiredAngle = rushBaseForwardYaw_ + kRushRelativeAnglesDeg[angleIdx] * kDegToRad;

    Vector3 spawnPos{};
    float finalAngle = desiredAngle;
    FindSafeRushSpawnPosition(playerPos, desiredAngle, spawnPos, finalAngle);

    GameObject* enemyGo = ScriptComponent::Instantiate(kRushEnemyPrefabName, spawnPos);
    if (enemyGo) {
        if (auto* enemyHealth = enemyGo->GetComponent<EnemyHealthScript>()) {
            enemyHealth->SetCustomMaxHp(kRushEnemyHp);
        }
        if (auto* enemyMove = enemyGo->GetComponent<EnemyMovementScript>()) {
            enemyMove->SetEnemyType(EnemyMovementScript::EnemyType::RushSurround);
            enemyMove->SetSurroundAngle(finalAngle);
            enemyMove->SetSurroundStrafeDir((waveIndex % kEvenParityModulo == 0) ? kPositiveSide : kNegativeSide);
        }
    }

    if (auto* effectMgr = EffectManager::GetInstance()) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            EffectPlayParam ringParam;
            ringParam.position = { spawnPos.x, kRushRingElevation, spawnPos.z };
            ringParam.scale = { kRushRingRadius, kRushRingRadius, kRushUnitDepth };
            ringParam.colorOverride = kRushSpawnRingColor;
            ringPool->EmitAt(1, ringParam);
        }
    }
}

void RestraintRushSpawnerScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.35f, 0.72f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【拘束連動エネミーラッシュ設定】");
    ImGui::Separator();
    ImGui::Checkbox("発動時にエネミーラッシュ連動##RushEnable", &triggerRushOnActivate_);
    if (triggerRushOnActivate_) {
        if (ImGui::SliderInt("ラッシュ連続湧き数##RushCount", &rushEnemyCount_, kMinRushEnemyCount, kMaxRushEnemyCount)) {
            SetRushEnemyCount(rushEnemyCount_);
        }
        ImGui::Text("出現進捗: %d / %d 体", rushSpawnedCount_, rushEnemyCount_);
    }
#endif
}
