#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemyMovementScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kWallSampleOffsetY = 0.5f;
    constexpr float kSmoothStepThree = 3.0f;
    constexpr float kSmoothStepTwo = 2.0f;
    constexpr float kVaultRollMaxRad = 0.45f;
    constexpr float kNarrowRoadSideOffset = 1.5f;
    constexpr int kZoneCenterAirIndex = 1;
    constexpr int kZoneSideJumpIndex = 2;
    constexpr int kEnemyTypeCount = 6;
    constexpr int kStuckDecayStep = 2;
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
    fastWeaveTimer_ = kZero;
    isVaulting_ = false;
    vaultTimer_ = 0;
    heavyMarchTimer_ = kZero;
    bomberStrafeTimer_ = kZero;
    cachedNavWaypoint_ = { kZero, kZero, kZero };
    hasCachedNavWaypoint_ = false;
    navRefreshTimer_ = 0;
    wallStuckFrames_ = 0;
    ambushLostLosFrames_ = 0;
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

bool EnemyMovementScript::SteerTowardWithWallAvoidance(
    Vector3& inOutPos,
    const Vector3& goalPos,
    float moveSpeed,
    float bodyRadius,
    bool forceDetour) {
    const float dxGoal = goalPos.x - inOutPos.x;
    const float dzGoal = goalPos.z - inOutPos.z;
    const float distGoal = std::sqrt(dxGoal * dxGoal + dzGoal * dzGoal);
    if (distGoal <= kEpsilon || moveSpeed <= kZero) {
        return false;
    }

    if (navRefreshTimer_ > 0) {
        navRefreshTimer_--;
    }

    const float losRadius = bodyRadius * kNavLosRadiusRatio;
    const bool useDirect = !forceDetour &&
                           (wallStuckFrames_ < kWallStuckForceDetourFrames) &&
                           MapRendererScript::HasLineOfSightXZ(inOutPos, goalPos, losRadius);

    Vector3 moveTarget = goalPos;
    if (useDirect) {
        hasCachedNavWaypoint_ = false;
    } else {
        bool needRefresh = !hasCachedNavWaypoint_ || (navRefreshTimer_ <= 0);
        if (!needRefresh) {
            const float dxWp = cachedNavWaypoint_.x - inOutPos.x;
            const float dzWp = cachedNavWaypoint_.z - inOutPos.z;
            if ((dxWp * dxWp + dzWp * dzWp) <= (kNavWaypointArrivalDist * kNavWaypointArrivalDist)) {
                needRefresh = true;
            }
        }
        if (needRefresh) {
            Vector3 nextWp{};
            if (MapRendererScript::TryGetNextNavigationWaypoint(inOutPos, goalPos, nextWp)) {
                cachedNavWaypoint_ = nextWp;
                hasCachedNavWaypoint_ = true;
            } else {
                hasCachedNavWaypoint_ = false;
            }
            navRefreshTimer_ = kNavRefreshIntervalFrames;
        }
        if (hasCachedNavWaypoint_) {
            moveTarget = cachedNavWaypoint_;
        }
    }

    const float dx = moveTarget.x - inOutPos.x;
    const float dz = moveTarget.z - inOutPos.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist <= kEpsilon) {
        return false;
    }

    const float step = (std::min)(moveSpeed, dist);
    inOutPos.x += (dx / dist) * step;
    inOutPos.z += (dz / dist) * step;
    return true;
}

void EnemyMovementScript::UpdateWallStuckState(
    const Vector3& beforeMovePos,
    const Vector3& afterPushoutPos,
    float expectedSpeed,
    float bodyRadius) {
    const float dx = afterPushoutPos.x - beforeMovePos.x;
    const float dz = afterPushoutPos.z - beforeMovePos.z;
    const float actualDist = std::sqrt(dx * dx + dz * dz);

    if (expectedSpeed > kEpsilon &&
        actualDist < (expectedSpeed * kWallStuckMoveRatio) &&
        IsNearBuilding(afterPushoutPos, bodyRadius + kWallStuckProbeMargin)) {
        wallStuckFrames_++;
    } else if (wallStuckFrames_ > 0) {
        wallStuckFrames_ = (std::max)(0, wallStuckFrames_ - kStuckDecayStep);
    }
}

float EnemyMovementScript::GetTargetGroundY() const {
    const EnemyHealthScript* health = healthScript_ ? healthScript_ : (owner_ ? owner_->GetComponent<EnemyHealthScript>() : nullptr);
    const bool isHeavy = (enemyType_ == EnemyType::HeavyPursuer) || (health != nullptr && health->IsHeavy());
    if (isHeavy) {
        return kHeavyGroundYOffset;
    }
    const bool isBomber = (enemyType_ == EnemyType::Bomber) || (health != nullptr && health->IsBomber());
    if (isBomber) {
        return kBomberGroundYOffset;
    }
    if (health != nullptr && health->IsFast()) {
        return kFastGroundYOffset;
    }
    return kEnemyGroundYOffset;
}

float EnemyMovementScript::GetTargetDownGroundY() const {
    const EnemyHealthScript* health = healthScript_ ? healthScript_ : (owner_ ? owner_->GetComponent<EnemyHealthScript>() : nullptr);
    const bool isHeavy = (enemyType_ == EnemyType::HeavyPursuer) || (health != nullptr && health->IsHeavy());
    if (isHeavy) {
        return kHeavyDownGroundYOffset;
    }
    const bool isBomber = (enemyType_ == EnemyType::Bomber) || (health != nullptr && health->IsBomber());
    if (isBomber) {
        return kBomberDownGroundYOffset;
    }
    if (health != nullptr && health->IsFast()) {
        return kFastDownGroundYOffset;
    }
    return kDownGroundYOffset;
}

bool EnemyMovementScript::IsAtDownGroundHeight(float currentY) const {
    return currentY <= GetTargetDownGroundY() + kDownGroundEpsilon;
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
    const bool isHeavy = (enemyType_ == EnemyType::HeavyPursuer) || (healthScript_ != nullptr && healthScript_->IsHeavy());
    const float bodyRadius = isHeavy ? kHeavyBodyRadius : kEnemyBodyRadius;

    // 攻撃阻止スタン・ダウン中は全アーキタイプ共通で水平移動を停止し、地面ダウン高さへゆっくり降下させる
    if (aiState == EnemyAIScript::AiState::Stun) {
        const float targetDownY = GetTargetDownGroundY();
        const float descendSpeed = isHeavy ? kHeavyDownDescendSpeed : kDownDescendSpeed;
        if (inOutPos.y > targetDownY) {
            inOutPos.y = (std::max)(targetDownY, inOutPos.y - descendSpeed);
        } else if (inOutPos.y < targetDownY) {
            inOutPos.y = (std::min)(targetDownY, inOutPos.y + descendSpeed);
        }

        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, bodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;
        return;
    }

    // 出現（登場）ドロップ着地演出中は垂直降下を優先し、ビル押し戻しのみ安全に適用
    if (healthScript_ && healthScript_->IsSpawnIntroActive()) {
        inOutPos.y = healthScript_->GetCurrentSpawnIntroY();
        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, bodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;
        return;
    }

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

                const bool blockedToTarget = !MapRendererScript::HasLineOfSightXZ(
                    inOutPos, targetPos, kEnemyBodyRadius * kNavLosRadiusRatio);
                if (blockedToTarget || wallStuckFrames_ >= kWallStuckForceDetourFrames) {
                    SteerTowardWithWallAvoidance(inOutPos, targetPos, kParallelDetourSpeed, kEnemyBodyRadius, blockedToTarget);
                    inOutPos.y += (kEnemyGroundYOffset - inOutPos.y) * kParallelLerpSpeed;
                } else {
                    inOutPos.x += (targetPos.x - inOutPos.x) * kParallelLerpSpeed;
                    inOutPos.y += (targetPos.y - inOutPos.y) * kParallelLerpSpeed;
                    inOutPos.z += (targetPos.z - inOutPos.z) * kParallelLerpSpeed;
                }

                parallelCruiseTimer_++;
            }
        } else if (aiState == EnemyAIScript::AiState::AttackCharge) {
            float sideOffset = sideSign_ * kChargeSideOffsetX;
            Vector3 targetPos = { playerPos.x + sideOffset, kEnemyGroundYOffset, playerPos.z + kChargeLeadZ };

            const bool blockedToTarget = !MapRendererScript::HasLineOfSightXZ(inOutPos, targetPos, kEnemyBodyRadius * kNavLosRadiusRatio);
            if (blockedToTarget || wallStuckFrames_ >= kWallStuckForceDetourFrames) {
                SteerTowardWithWallAvoidance(inOutPos, targetPos, kParallelDetourSpeed, kEnemyBodyRadius, blockedToTarget);
                inOutPos.y += (kEnemyGroundYOffset - inOutPos.y) * kParallelLerpSpeed;
            } else {
                inOutPos.x += (targetPos.x - inOutPos.x) * kParallelLerpSpeed;
                inOutPos.y += (targetPos.y - inOutPos.y) * kParallelLerpSpeed;
                inOutPos.z += (targetPos.z - inOutPos.z) * kParallelLerpSpeed;
            }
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

        // 3. 速度キャップ・敵間分離・建物押し戻し＆スタック緊急脱出
        ClampFrameSpeed(inOutPos, prevPos);
        ApplyEnemySeparation(inOutPos);
        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, kEnemyBodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;

        UpdateWallStuckState(prevPos, inOutPos, kParallelDetourSpeed, kEnemyBodyRadius);
        if (wallStuckFrames_ >= kWallStuckEmergencyVaultFrames && !isVaulting_ && aiState == EnemyAIScript::AiState::Aiming) {
            wallStuckFrames_ = 0;
            StartVault(-sideSign_, playerPos);
        }
    } else if (enemyType_ == EnemyType::FlyBy) {
        Vector3 prevPos = inOutPos;
        const bool isFast = (healthScript_ != nullptr && healthScript_->IsFast());
        const float flySpeed = isFast ? kFastFlyBySpeed : kFlyBySpeed;
        if (!flyByInitialized_) {
            flyByDir_ = { kZero, kZero, -flySpeed };
            flyByInitialized_ = true;
        }

        const Vector3 probeAhead = { inOutPos.x, GetTargetGroundY(), inOutPos.z - kFastFlyByProbeDist };
        const bool wallAhead = IsNearBuilding(probeAhead, bodyRadius) || (wallStuckFrames_ >= kWallStuckForceDetourFrames);
        if (wallAhead) {
            const Vector3 bypassGoal = {
                playerPos.x + sideSign_ * kFastFlyBySideOffset,
                GetTargetGroundY(),
                (std::min)(inOutPos.z - kFastFlyByLookaheadZ, playerPos.z - kFastFlyByLookaheadZ)
            };
            SteerTowardWithWallAvoidance(inOutPos, bypassGoal, flySpeed, bodyRadius, true);
        } else {
            inOutPos.x += flyByDir_.x;
            inOutPos.y += flyByDir_.y;
            inOutPos.z += flyByDir_.z;

            if (isFast) {
                fastWeaveTimer_ += kFastWeaveFreq;
                inOutPos.x += std::sin(fastWeaveTimer_) * kFastWeaveSpeed * sideSign_;
            }
        }

        const float targetY = GetTargetGroundY();
        if (inOutPos.y < targetY) {
            inOutPos.y = (std::min)(targetY, inOutPos.y + kWakeupRiseSpeed);
        }

        ApplyEnemySeparation(inOutPos);
        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, bodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;
        UpdateWallStuckState(prevPos, inOutPos, flySpeed, bodyRadius);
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

        const bool blockedToTarget = !MapRendererScript::HasLineOfSightXZ(inOutPos, targetPos, kEnemyBodyRadius * kNavLosRadiusRatio);
        if (blockedToTarget || wallStuckFrames_ >= kWallStuckForceDetourFrames) {
            SteerTowardWithWallAvoidance(inOutPos, targetPos, kRushDetourSpeed, kEnemyBodyRadius, blockedToTarget);
            inOutPos.y += (targetY - inOutPos.y) * lerpSpeed;
        } else {
            inOutPos.x += (targetPos.x - inOutPos.x) * lerpSpeed;
            inOutPos.y += (targetPos.y - inOutPos.y) * lerpSpeed;
            inOutPos.z += (targetPos.z - inOutPos.z) * lerpSpeed;
        }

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
        UpdateWallStuckState(prevPos, inOutPos, kRushDetourSpeed, kEnemyBodyRadius);
    } else if (enemyType_ == EnemyType::Ambush) {
        // Ambush型（スナイパー等）：見通し＆適正距離内は定点狙撃し、壁遮蔽や離れすぎ時はBFS迂回で顔を出す
        Vector3 prevPos = inOutPos;
        const float dx = playerPos.x - inOutPos.x;
        const float dz = playerPos.z - inOutPos.z;
        const float horizDist = std::sqrt(dx * dx + dz * dz);
        const bool hasLos = MapRendererScript::HasLineOfSightXZ(inOutPos, playerPos, bodyRadius * kNavLosRadiusRatio);

        if (!hasLos || horizDist > kAmbushMaxHoldDistance) {
            ambushLostLosFrames_++;
        } else if (horizDist <= kAmbushStopMoveDistance) {
            ambushLostLosFrames_ = 0;
        }

        if (ambushLostLosFrames_ >= kAmbushRepositionDelayFrames) {
            const Vector3 repositionGoal = {
                playerPos.x + sideSign_ * kNarrowRoadSideOffset,
                GetTargetGroundY(),
                playerPos.z + kAmbushRepositionIdealDist
            };
            SteerTowardWithWallAvoidance(inOutPos, repositionGoal, kAmbushRepositionSpeed, bodyRadius, !hasLos);
            ClampFrameSpeed(inOutPos, prevPos);
            ApplyEnemySeparation(inOutPos);
            Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, bodyRadius);
            inOutPos.x += pushout.x;
            inOutPos.z += pushout.z;
            UpdateWallStuckState(prevPos, inOutPos, kAmbushRepositionSpeed, bodyRadius);
        }

        const float targetY = GetTargetGroundY();
        if (inOutPos.y < targetY) {
            inOutPos.y = (std::min)(targetY, inOutPos.y + kWakeupRiseSpeed);
        }
    } else if (enemyType_ == EnemyType::HeavyPursuer) {
        // 重装追跡型：壁を挟んでもBFS経路でビルの角を回り込み、プレイヤーへ向かって執拗に地上前進する
        Vector3 prevPos = inOutPos;
        const float dx = playerPos.x - inOutPos.x;
        const float dz = playerPos.z - inOutPos.z;
        const float horizDist = std::sqrt(dx * dx + dz * dz);

        const bool isCharging = (aiState == EnemyAIScript::AiState::AttackCharge ||
                                 aiState == EnemyAIScript::AiState::PounceStrike);
        const float moveSpeed = isCharging
            ? (kHeavyPursuerSpeed * kHeavyChargeSpeedMultiplier)
            : kHeavyPursuerSpeed;

        const bool hasLosToPlayer = MapRendererScript::HasLineOfSightXZ(inOutPos, playerPos, bodyRadius * kNavLosRadiusRatio);
        if (horizDist > kHeavyMinKeepDistance || !hasLosToPlayer) {
            if (SteerTowardWithWallAvoidance(inOutPos, playerPos, moveSpeed, bodyRadius, !hasLosToPlayer)) {
                heavyMarchTimer_ += kHeavyMarchBobFreq;
            }
        }

        // 重装敵は空中へ飛ばず、重量感のある足踏み上下揺れのみで地上を這う
        const float baseGroundY = GetTargetGroundY();
        const float marchBob = std::abs(std::sin(heavyMarchTimer_)) * kHeavyMarchBobAmp;
        const float desiredY = baseGroundY + marchBob;
        if (inOutPos.y < desiredY) {
            inOutPos.y = (std::min)(desiredY, inOutPos.y + kWakeupRiseSpeed);
        } else {
            inOutPos.y = (std::max)(desiredY, inOutPos.y - kWakeupRiseSpeed);
        }

        ClampFrameSpeed(inOutPos, prevPos);
        ApplyEnemySeparation(inOutPos);
        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, bodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;
        UpdateWallStuckState(prevPos, inOutPos, moveSpeed, bodyRadius);
    } else if (enemyType_ == EnemyType::Bomber) {
        // 遠距離爆弾投擲型：壁を挟まず自機前方18〜30mの射程内ポジションへBFS迂回しながら位置取り
        Vector3 prevPos = inOutPos;
        const float dx = playerPos.x - inOutPos.x;
        const float dz = playerPos.z - inOutPos.z;
        const float horizDist = std::sqrt(dx * dx + dz * dz);
        const float relZ = inOutPos.z - playerPos.z;
        const bool hasLos = MapRendererScript::HasLineOfSightXZ(inOutPos, playerPos, kBomberBodyRadius * kNavLosRadiusRatio);

        if (!hasLos || horizDist > kBomberMaxKeepDistZ || relZ < kBomberMinKeepDistZ) {
            const Vector3 desiredPos = {
                playerPos.x + sideSign_ * kFastFlyBySideOffset,
                GetTargetGroundY(),
                playerPos.z + kBomberIdealDistZ
            };
            const float speed = hasLos ? kBomberMoveSpeedZ : kBomberDetourSpeed;
            SteerTowardWithWallAvoidance(inOutPos, desiredPos, speed, kBomberBodyRadius, !hasLos);
        } else {
            bomberStrafeTimer_ += kBomberStrafeFreq;
            const float stepX = std::sin(bomberStrafeTimer_) * kBomberStrafeSpeed * sideSign_;
            Vector3 probePos = { inOutPos.x + stepX, GetTargetGroundY(), inOutPos.z };
            if (!IsNearBuilding(probePos, kBomberBodyRadius)) {
                inOutPos.x += stepX;
            } else {
                sideSign_ = -sideSign_;
            }
        }

        const float targetY = GetTargetGroundY();
        if (inOutPos.y < targetY) {
            inOutPos.y = (std::min)(targetY, inOutPos.y + kWakeupRiseSpeed);
        } else if (inOutPos.y > targetY) {
            inOutPos.y = (std::max)(targetY, inOutPos.y - kWakeupRiseSpeed);
        }

        ClampFrameSpeed(inOutPos, prevPos);
        ApplyEnemySeparation(inOutPos);
        Vector3 pushout = MapRendererScript::GetBuildingPushout(inOutPos, kBomberBodyRadius);
        inOutPos.x += pushout.x;
        inOutPos.z += pushout.z;
        UpdateWallStuckState(prevPos, inOutPos, kBomberMoveSpeedZ, kBomberBodyRadius);
    }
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
        "拘束ラッシュ包囲 (RushSurround)",
        "大型重装追跡 (HeavyPursuer)",
        "遠距離爆弾投擲 (Bomber)"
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
