#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include <algorithm>
#include <cmath>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemyMovementScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr float kPi = 3.1415926535f;
    constexpr float kWallSampleOffsetY = 0.5f;
    constexpr float kSmoothStepThree = 3.0f;
    constexpr float kSmoothStepTwo = 2.0f;
    constexpr float kVaultRollMaxRad = 0.45f;
    constexpr float kNarrowRoadSideOffset = 1.5f;
    constexpr int kZoneCenterAirIndex = 1;
    constexpr int kZoneSideJumpIndex = 2;
    constexpr int kEnemyTypeCount = 4;
}

EnemyMovementScript::EnemyMovementScript()
    : ScriptComponent("EnemyMovementScript") {
}

EnemyMovementScript::~EnemyMovementScript() {
    auto it = std::find(sActiveMovers_.begin(), sActiveMovers_.end(), this);
    if (it != sActiveMovers_.end()) {
        sActiveMovers_.erase(it);
    }
}

void EnemyMovementScript::Awake() {
    parallelCruiseTimer_ = 0;
    flyByInitialized_ = false;
    isVaulting_ = false;
    vaultTimer_ = 0;
    attackZoneIndex_ = (sNextZoneIndex_++) % kAttackZoneCount;
    sideSign_ = kPositiveSide;

    if (std::find(sActiveMovers_.begin(), sActiveMovers_.end(), this) == sActiveMovers_.end()) {
        sActiveMovers_.push_back(this);
    }
}

void EnemyMovementScript::Start() {
    ResolveReferences();

    if (owner_) {
        sideSign_ = (owner_->GetPosition().x >= kZero) ? kPositiveSide : kNegativeSide;
    }
}

void EnemyMovementScript::ResolveReferences() {
    if (!owner_) return;
    if (!enemyAI_) {
        enemyAI_ = owner_->GetComponent<EnemyAIScript>();
    }
    if (!healthScript_) {
        healthScript_ = owner_->GetComponent<EnemyHealthScript>();
    }
}

bool EnemyMovementScript::IsNearBuilding(const Vector3& worldPos, float radius) const {
    Vector3 sample = { worldPos.x, worldPos.y + kWallSampleOffsetY, worldPos.z };
    return MapRendererScript::IsInsideBuilding(sample, radius);
}

void EnemyMovementScript::StartVault(float targetSideSign, const Vector3& playerPos) {
    if (!owner_) return;
    isVaulting_ = true;
    vaultTimer_ = kVaultDuration;
    vaultStartX_ = owner_->GetPosition().x;
    vaultTargetX_ = playerPos.x + targetSideSign * kSideDistanceX;
    sideSign_ = targetSideSign;
}

void EnemyMovementScript::ClampFrameSpeed(Vector3& pos, const Vector3& prevPos) const {
    Vector3 moveDelta = { pos.x - prevPos.x, pos.y - prevPos.y, pos.z - prevPos.z };
    float moveDist = std::sqrt(moveDelta.x * moveDelta.x + moveDelta.y * moveDelta.y + moveDelta.z * moveDelta.z);
    if (moveDist > kMaxEnemyFrameSpeed && moveDist > kEpsilon) {
        float factor = kMaxEnemyFrameSpeed / moveDist;
        pos.x = prevPos.x + moveDelta.x * factor;
        pos.y = prevPos.y + moveDelta.y * factor;
        pos.z = prevPos.z + moveDelta.z * factor;
    }
}

void EnemyMovementScript::ApplyEnemySeparation(Vector3& pos) const {
    float minSepSq = kEnemySeparationDistance * kEnemySeparationDistance;

    for (auto* other : sActiveMovers_) {
        if (!other || other == this || !other->owner_ || !other->owner_->IsVisible()) {
            continue;
        }
        if (other->healthScript_ && other->healthScript_->IsDead()) {
            continue;
        }
        if (other->enemyAI_ && other->enemyAI_->IsGhost()) {
            continue;
        }

        Vector3 otherPos = other->owner_->GetPosition();
        float dx = pos.x - otherPos.x;
        float dz = pos.z - otherPos.z;
        float distSq = dx * dx + dz * dz;

        if (distSq < minSepSq && distSq > kEpsilon) {
            float dist = std::sqrt(distSq);
            float overlap = (kEnemySeparationDistance - dist) * kEnemySeparationPushForce;
            float nx = dx / dist;
            float nz = dz / dist;
            pos.x += nx * overlap;
            pos.z += nz * overlap;
        }
    }
}

void EnemyMovementScript::UpdateMovement(
    Vector3& inOutPos,
    const Vector3& playerPos,
    float basePitch,
    float baseYaw,
    int aiStateValue,
    float airbornePulseTimer) {

    ResolveReferences();
    if (!owner_) return;

    auto aiState = static_cast<EnemyAIScript::AiState>(aiStateValue);

    if (enemyType_ == EnemyType::ParallelChaser) {
        // 1. 壁検知と頭上飛び越え（Overhead Vault Leap）判定
        Vector3 currentSidePos = { playerPos.x + sideSign_ * kSideDistanceX, playerPos.y, playerPos.z + kParallelLeadZ };
        if (IsNearBuilding(currentSidePos, kWallCheckMargin)) {
            Vector3 oppositeSidePos = { playerPos.x - sideSign_ * kSideDistanceX, playerPos.y, playerPos.z + kParallelLeadZ };
            if (!IsNearBuilding(oppositeSidePos, kWallCheckMargin) && !isVaulting_) {
                StartVault(-sideSign_, playerPos);
            }
        }

        // 2. ステート別の目標位置追従
        Vector3 prevPos = inOutPos;
        if (aiState == EnemyAIScript::AiState::Aiming) {
            if (isVaulting_) {
                vaultTimer_--;
                float progress = kOne - static_cast<float>(vaultTimer_) / static_cast<float>(kVaultDuration);
                float smoothT = progress * progress * (kSmoothStepThree - kSmoothStepTwo * progress);
                inOutPos.x = vaultStartX_ + (vaultTargetX_ - vaultStartX_) * smoothT;
                inOutPos.y = kEnemyGroundYOffset + std::sin(progress * kPi) * kVaultApexHeight;
                inOutPos.z += (playerPos.z + kParallelLeadZ - inOutPos.z) * kParallelLerpSpeed;

                float vaultRoll = -sideSign_ * std::sin(progress * kPi) * kVaultRollMaxRad;
                owner_->SetRotate({ basePitch, baseYaw, vaultRoll });

                if (vaultTimer_ <= 0) {
                    isVaulting_ = false;
                }
            } else {
                float sideOffset = (playerPos.z - inOutPos.z > kCatchUpDistanceThreshold)
                    ? (sideSign_ * kNarrowRoadSideOffset)
                    : (sideSign_ * kSideDistanceX);
                Vector3 targetPos = { playerPos.x + sideOffset, kEnemyGroundYOffset, playerPos.z + kParallelLeadZ };

                inOutPos.x += (targetPos.x - inOutPos.x) * kParallelLerpSpeed;
                inOutPos.y += (targetPos.y - inOutPos.y) * kParallelLerpSpeed;
                inOutPos.z += (targetPos.z - inOutPos.z) * kParallelLerpSpeed;

                parallelCruiseTimer_++;
            }
        } else if (aiState == EnemyAIScript::AiState::AttackCharge) {
            float sideOffset = sideSign_ * kChargeSideOffsetX;
            Vector3 targetPos = { playerPos.x + sideOffset, kEnemyGroundYOffset, playerPos.z + kChargeLeadZ };

            inOutPos.x += (targetPos.x - inOutPos.x) * kParallelLerpSpeed;
            inOutPos.y += (targetPos.y - inOutPos.y) * kParallelLerpSpeed;
            inOutPos.z += (targetPos.z - inOutPos.z) * kParallelLerpSpeed;
        } else if (aiState == EnemyAIScript::AiState::PounceStrike) {
            float offsetX = kZone1OffsetX;
            float offsetY = kZone1OffsetY;
            float offsetZ = kZone1OffsetZ;

            if (attackZoneIndex_ == kZoneCenterAirIndex) {
                offsetX = kZone2OffsetX;
                offsetY = kZone2OffsetY;
                offsetZ = kZone2OffsetZ;
            } else if (attackZoneIndex_ == kZoneSideJumpIndex) {
                offsetX = kZone3OffsetX;
                offsetY = kZone3OffsetY;
                offsetZ = kZone3OffsetZ;
            }

            Vector3 targetPos = { playerPos.x + sideSign_ * offsetX, kEnemyGroundYOffset + offsetY, playerPos.z + offsetZ };
            if (IsNearBuilding(targetPos, kWallCheckMargin)) {
                targetPos.x = playerPos.x + sideSign_ * kNarrowRoadSideOffset;
            }

            inOutPos.x += (targetPos.x - inOutPos.x) * kAirborneLeapSpeed;
            inOutPos.y += (targetPos.y - inOutPos.y) * kAirborneLeapSpeed;
            inOutPos.z += (targetPos.z - inOutPos.z) * kAirborneLeapSpeed;

            float hoverY = std::sin(airbornePulseTimer * kAirborneHoverFrequency) * kAirborneHoverAmplitude;
            inOutPos.y += hoverY;

            if (attackZoneIndex_ == kZoneCenterAirIndex) {
                owner_->SetRotate({ basePitch + kAirbornePitchTilt, baseYaw, kZero });
            } else {
                owner_->SetRotate({ basePitch + kAirbornePitchTilt, baseYaw, -sideSign_ * kAirborneRollTilt });
            }
        } else if (aiState == EnemyAIScript::AiState::Cooldown) {
            Vector3 targetPos = { playerPos.x + sideSign_ * kRetreatSideDistanceX, kEnemyGroundYOffset, playerPos.z + kParallelLeadZ };
            inOutPos.x += (targetPos.x - inOutPos.x) * kRetreatLerpSpeed;
            inOutPos.y += (targetPos.y - inOutPos.y) * kRetreatLerpSpeed;
            inOutPos.z += (targetPos.z - inOutPos.z) * kRetreatLerpSpeed;
        }

        // 3. 速度キャップ・敵間分離・建物押し戻し
        ClampFrameSpeed(inOutPos, prevPos);
        ApplyEnemySeparation(inOutPos);
        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, kEnemyBodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;
    } else if (enemyType_ == EnemyType::FlyBy) {
        if (!flyByInitialized_) {
            flyByDir_ = { kZero, kZero, -kFlyBySpeed };
            flyByInitialized_ = true;
        }
        inOutPos.x += flyByDir_.x;
        inOutPos.y += flyByDir_.y;
        inOutPos.z += flyByDir_.z;
    } else if (enemyType_ == EnemyType::RushSurround) {
        Vector3 prevPos = inOutPos;

        if (aiState == EnemyAIScript::AiState::Aiming ||
            aiState == EnemyAIScript::AiState::AttackCharge ||
            aiState == EnemyAIScript::AiState::Cooldown) {
            float nextAngle = surroundAngle_ + kRushSurroundStrafeSpeed * surroundStrafeDir_;
            Vector3 probePos = {
                playerPos.x + std::sin(nextAngle) * kRushSurroundIdealDist,
                kEnemyGroundYOffset,
                playerPos.z + std::cos(nextAngle) * kRushSurroundIdealDist
            };
            if (IsNearBuilding(probePos, kWallCheckMargin)) {
                surroundStrafeDir_ = -surroundStrafeDir_;
            } else {
                surroundAngle_ = nextAngle;
            }
        }

        float targetY = kEnemyGroundYOffset;
        float lerpSpeed = kRushSurroundLerpSpeed;
        if (aiState == EnemyAIScript::AiState::PounceStrike) {
            targetY = kEnemyGroundYOffset + kRushSurroundAirborneHeight;
            lerpSpeed = kAirborneLeapSpeed;
        }

        Vector3 targetPos = {
            playerPos.x + std::sin(surroundAngle_) * kRushSurroundIdealDist,
            targetY,
            playerPos.z + std::cos(surroundAngle_) * kRushSurroundIdealDist
        };

        inOutPos.x += (targetPos.x - inOutPos.x) * lerpSpeed;
        inOutPos.y += (targetPos.y - inOutPos.y) * lerpSpeed;
        inOutPos.z += (targetPos.z - inOutPos.z) * lerpSpeed;

        if (aiState == EnemyAIScript::AiState::PounceStrike) {
            float hoverY = std::sin(airbornePulseTimer * kAirborneHoverFrequency) * kAirborneHoverAmplitude;
            inOutPos.y += hoverY;
            owner_->SetRotate({ basePitch + kAirbornePitchTilt, baseYaw, kZero });
        }

        ClampFrameSpeed(inOutPos, prevPos);
        ApplyEnemySeparation(inOutPos);
        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, kEnemyBodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;
    }
    // Ambush 型は定点待ち伏せのため位置更新なし
}

void EnemyMovementScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.4f, 0.95f, 0.65f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【敵移動・アーキタイプ設定】");
    ImGui::Separator();

    const char* typeNames[] = {
        "横並走＆前方強襲 (ParallelChaser)",
        "定点待ち伏せ (Ambush)",
        "突撃すれ違い (FlyBy)",
        "拘束ラッシュ包囲 (RushSurround)"
    };
    int currentTypeIndex = static_cast<int>(enemyType_);
    if (ImGui::Combo("行動タイプ##EnemyMoveType", &currentTypeIndex, typeNames, kEnemyTypeCount)) {
        enemyType_ = static_cast<EnemyType>(currentTypeIndex);
    }

    const char* zoneNames[] = { "Zone 1 (斜め前方)", "Zone 2 (正面上空)", "Zone 3 (側方ハイジャンプ)" };
    ImGui::Combo("跳躍ゾーン##EnemyMoveAttackZone", &attackZoneIndex_, zoneNames, kAttackZoneCount);
    ImGui::Text("並走サイド: %s | 跳躍中: %s",
        (sideSign_ >= kZero) ? "右 (+)" : "左 (-)",
        isVaulting_ ? "はい" : "いいえ");
#endif
}
