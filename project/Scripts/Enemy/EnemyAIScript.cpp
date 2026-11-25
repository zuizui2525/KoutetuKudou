#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Player/BulletScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemyAIScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr int kLosSampleCount = 8;
    constexpr float kLosCheckRadius = 0.5f;

    // チャージ・空中脈動・スタン演出定数
    constexpr float kChargeDecayMul = 0.5f;
    constexpr float kChargeShakeFreqMul = 50.0f;
    constexpr float kChargeCriticalThreshold = 0.8f;
    constexpr float kChargeWarningThreshold = 0.4f;
    constexpr float kChargeBlinkFreqMul = 30.0f;
    constexpr int kBlinkModulo = 2;
    constexpr int kPounceBlinkPeriod = 4;
    constexpr int kPounceBlinkHalf = 2;
    constexpr float kStunRecoilPitchRad = -0.35f;

    constexpr Vector4 kDefaultEnemyColor = { 1.0f, 0.1f, 0.1f, 1.0f };
    constexpr Vector4 kMarkerYellowColor = { 255.0f / 255.0f, 200.0f / 255.0f, 30.0f / 255.0f, 0.95f };
    constexpr Vector4 kMarkerRedColor = { 255.0f / 255.0f, 40.0f / 255.0f, 30.0f / 255.0f, 1.0f };
    constexpr Vector4 kMarkerWhiteFlash = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector3 kDefaultFireDir = { 0.0f, 0.0f, -1.0f };

    constexpr const char* kPlayerObjectName = "Player";
    constexpr const char* kBulletPrefabName = "Bullet";
}

EnemyAIScript::EnemyAIScript()
    : ScriptComponent("EnemyAIScript") {
}

EnemyHealthScript* EnemyAIScript::ResolveHealthScript() const {
    if (!healthScript_ && owner_) {
        healthScript_ = owner_->GetComponent<EnemyHealthScript>();
    }
    return healthScript_;
}

EnemyMovementScript* EnemyAIScript::ResolveMovementScript() const {
    if (!movementScript_ && owner_) {
        movementScript_ = owner_->GetComponent<EnemyMovementScript>();
    }
    return movementScript_;
}

bool EnemyAIScript::IsDead() const {
    auto* health = ResolveHealthScript();
    return health ? health->IsDead() : false;
}

bool EnemyAIScript::TryInterruptAttack() {
    if (aiState_ == AiState::AttackCharge || aiState_ == AiState::PounceStrike) {
        attackGauge_ = kZero;
        strikeVulnerableTimer_ = 0;
        aiState_ = AiState::Stun;
        stunTimer_ = kStunDuration;
        return true;
    }
    return false;
}

void EnemyAIScript::NotifyEnterGhostState() {
    aiState_ = AiState::Ghost;
    attackGauge_ = kZero;
    strikeVulnerableTimer_ = 0;
    if (auto* move = ResolveMovementScript()) {
        move->CancelVault();
    }
}

float EnemyAIScript::GetOverallAttackProgress() const {
    if (aiState_ == AiState::AttackCharge) {
        return std::clamp(attackGauge_, kZero, kOne) * kChargePhaseRatio;
    } else if (aiState_ == AiState::PounceStrike) {
        float t = kOne;
        if (kAirborneVulnerableDuration > 0) {
            t = kOne - static_cast<float>(strikeVulnerableTimer_) / static_cast<float>(kAirborneVulnerableDuration);
            t = std::clamp(t, kZero, kOne);
        }
        return kChargePhaseRatio + t * (kOne - kChargePhaseRatio);
    }
    return kZero;
}

bool EnemyAIScript::HasLineOfSightToPlayer() const {
    if (!owner_ || !targetObject_) return false;

    Vector3 startPos = owner_->GetPosition();
    Vector3 endPos = targetObject_->GetPosition();

    for (int i = 1; i < kLosSampleCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kLosSampleCount);
        Vector3 samplePoint = {
            startPos.x + (endPos.x - startPos.x) * t,
            startPos.y + (endPos.y - startPos.y) * t,
            startPos.z + (endPos.z - startPos.z) * t
        };

        if (MapRendererScript::IsInsideBuilding(samplePoint, kLosCheckRadius)) {
            return false;
        }
    }
    return true;
}

void EnemyAIScript::Awake() {
    aiState_ = AiState::Aiming;
    attackGauge_ = kZero;
    cooldownTimer_ = 0;
    stunTimer_ = 0;
    strikeVulnerableTimer_ = 0;
    rushAimDelayTimer_ = 0;
    airbornePulseTimer_ = kZero;
}

void EnemyAIScript::Start() {
    ResolveHealthScript();
    ResolveMovementScript();
}

void EnemyAIScript::OnUpdate() {
    if (IsDead() || !owner_) {
        return;
    }

    // レベルアップ3択選択中は敵AI・攻撃チャージを完全一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // プレイヤーの自動検索（未設定の場合）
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

    UpdateAI();
}

void EnemyAIScript::UpdateAI() {
    if (!targetObject_) return;

    auto* health = ResolveHealthScript();
    auto* movement = ResolveMovementScript();
    if (health) {
        health->EnsureOriginalScaleSaved();
    }

    // 自機が走行戦闘中でない場合はAI行動を停止
    auto* playerScript = targetObject_->GetComponent<PlayerControllerScript>();
    if (!playerScript || !playerScript->IsAutoMoving()) {
        return;
    }

    // 幽霊化中は EnemyGhostScript 側で更新するためAI行動はスキップ
    if (IsGhost()) {
        return;
    }

    Vector3 pos = owner_->GetPosition();
    Vector3 playerPos = targetObject_->GetPosition();

    // 1. カリング判定（自機より後方 kCullDistanceBack に置き去りにされたら消滅）
    if (playerPos.z - pos.z > kCullDistanceBack) {
        if (health) {
            health->MarkDead(true);
        } else {
            owner_->SetVisible(false);
        }
        return;
    }

    // 2. プレイヤー方向への視線同期（ヨー・ピッチ回転）
    Vector3 toPlayer = { playerPos.x - pos.x, playerPos.y - pos.y, playerPos.z - pos.z };
    float distXZ = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);
    float yaw = std::atan2(toPlayer.x, toPlayer.z);
    float pitch = -std::atan2(toPlayer.y, distXZ > kEpsilon ? distXZ : kEpsilon);
    owner_->SetRotate({ pitch, yaw, kZero });

    float distToPlayer = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y + toPlayer.z * toPlayer.z);
    airbornePulseTimer_ += kAirbornePulseStep;

    // 3. アーキタイプ別移動・壁回避・重なり分離を EnemyMovementScript へ委譲
    if (movement) {
        movement->UpdateMovement(pos, playerPos, pitch, yaw, static_cast<int>(aiState_), airbornePulseTimer_);
    }

    // 4. 戦闘ステートマシン（Aiming → AttackCharge → PounceStrike → UnavoidableAttack → Cooldown）
    auto enemyType = movement ? movement->GetEnemyType() : EnemyMovementScript::EnemyType::Ambush;
    switch (aiState_) {
    case AiState::Aiming: {
        bool readyToCharge = false;
        if (enemyType == EnemyMovementScript::EnemyType::ParallelChaser) {
            if (movement && movement->IsParallelCruiseReady()) {
                readyToCharge = true;
            }
        } else if (enemyType == EnemyMovementScript::EnemyType::RushSurround) {
            rushAimDelayTimer_++;
            readyToCharge = (rushAimDelayTimer_ >= kRushSurroundAimDelayFrames);
        } else {
            readyToCharge = true;
        }

        if (readyToCharge && distToPlayer <= kAmbushPerceptionRange && HasLineOfSightToPlayer()) {
            aiState_ = AiState::AttackCharge;
            attackGauge_ = kZero;
            if (movement && enemyType == EnemyMovementScript::EnemyType::ParallelChaser) {
                movement->ResetParallelCruiseTimer();
            }
        }
        break;
    }
    case AiState::AttackCharge: {
        if (!HasLineOfSightToPlayer()) {
            attackGauge_ = (std::max)(kZero, attackGauge_ - kAttackGaugeSpeed * kChargeDecayMul);
            if (attackGauge_ <= kZero) {
                aiState_ = AiState::Aiming;
            }
            break;
        }

        attackGauge_ += kAttackGaugeSpeed;

        // 予備動作 1: 高周波震動
        float shakeAngle = attackGauge_ * kChargeShakeFreqMul;
        float shakeOffset = std::sin(shakeAngle) * (kChargeShakeIntensity * attackGauge_);
        pos.x += shakeOffset;

        // 予備動作 2: チャージ発光（黄 → 赤白点滅）
        bool isHitFlashing = (health != nullptr && health->IsHitFlashing());
        if (owner_ && !isHitFlashing) {
            if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
                Vector4 chargeColor = health ? health->GetOriginalColor() : kDefaultEnemyColor;
                if (attackGauge_ >= kChargeCriticalThreshold) {
                    bool blink = (static_cast<int>(attackGauge_ * kChargeBlinkFreqMul) % kBlinkModulo) == 0;
                    chargeColor = blink ? kMarkerWhiteFlash : kMarkerRedColor;
                } else if (attackGauge_ >= kChargeWarningThreshold) {
                    chargeColor = kMarkerYellowColor;
                }
                mr->SetColor(chargeColor);
            }
        }

        if (attackGauge_ >= kOne) {
            aiState_ = AiState::PounceStrike;
            strikeVulnerableTimer_ = kAirborneVulnerableDuration;
        }
        break;
    }
    case AiState::PounceStrike: {
        if (owner_) {
            Vector3 baseScale = health
                ? health->GetOriginalScale()
                : Vector3{ EnemyHealthScript::kEnemyBaseScale, EnemyHealthScript::kEnemyBaseScale, EnemyHealthScript::kEnemyBaseScale };
            float pulse = kHalf + kHalf * std::sin(airbornePulseTimer_ * kAirborneScalePulseFrequency);
            float scaleMultiplier = kAirborneBaseScaleMultiplier + pulse * kAirbornePulseScaleDelta;
            owner_->SetScale({
                baseScale.x * scaleMultiplier,
                baseScale.y * scaleMultiplier,
                baseScale.z * scaleMultiplier
            });
        }

        bool isHitFlashing = (health != nullptr && health->IsHitFlashing());
        if (owner_ && !isHitFlashing) {
            if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
                bool blink = (strikeVulnerableTimer_ % kPounceBlinkPeriod) < kPounceBlinkHalf;
                mr->SetColor(blink ? kMarkerWhiteFlash : kMarkerRedColor);
            }
        }

        if (strikeVulnerableTimer_ > 0) {
            strikeVulnerableTimer_--;
            if (strikeVulnerableTimer_ == 0) {
                aiState_ = AiState::UnavoidableAttack;
            }
        }
        break;
    }
    case AiState::UnavoidableAttack: {
        if (health) {
            health->RestoreOriginalScale();
        }

        FireBullet();
        aiState_ = AiState::Cooldown;
        cooldownTimer_ = cooldownDuration_;
        if (health) {
            health->RestoreOriginalColor();
        }
        break;
    }
    case AiState::Cooldown: {
        if (health) {
            health->RestoreOriginalScale();
        }

        if (cooldownTimer_ > 0) {
            cooldownTimer_--;
            if (cooldownTimer_ == 0) {
                aiState_ = AiState::Aiming;
                attackGauge_ = kZero;
            }
        }
        break;
    }
    case AiState::Stun: {
        if (health) {
            health->RestoreOriginalScale();
        }

        Vector3 rot = owner_->GetRotate();
        rot.x = kStunRecoilPitchRad;
        owner_->SetRotate(rot);

        if (stunTimer_ > 0) {
            stunTimer_--;
            if (stunTimer_ == 0) {
                aiState_ = AiState::Aiming;
                attackGauge_ = kZero;
                if (health) {
                    health->RestoreOriginalColor();
                }
            }
        }
        break;
    }
    case AiState::Ghost:
        break;
    }

    owner_->SetPosition(pos);
}

void EnemyAIScript::FireBullet() {
    if (!owner_ || !targetObject_) return;

    Vector3 pos = owner_->GetPosition();
    Vector3 playerPos = targetObject_->GetPosition();

    Vector3 spawnPos = { pos.x, pos.y, pos.z + kBulletSpawnOffsetZ };
    Vector3 diff = { playerPos.x - spawnPos.x, playerPos.y - spawnPos.y, playerPos.z - spawnPos.z };
    float lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    Vector3 dir = kDefaultFireDir;
    if (lenSq > kEpsilon) {
        float invLen = kOne / std::sqrt(lenSq);
        dir = { diff.x * invLen, diff.y * invLen, diff.z * invLen };
    }

    GameObject* bulletObj = ScriptComponent::Instantiate(kBulletPrefabName, spawnPos);
    if (bulletObj) {
        if (auto* bulletScript = bulletObj->GetComponent<BulletScript>()) {
            bulletScript->SetDirection(dir);
            bulletScript->SetSpeed(kEnemyBulletSpeed);
            bulletScript->SetDamage(bulletDamage_);
            bulletScript->SetIsPlayerBullet(false);
        }
    }
}

void EnemyAIScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.3f, 0.3f, 1.0f };
    constexpr int kAiStateCount = 7;
    constexpr int kCooldownDragStep = 5;
    constexpr int kMinCooldownDuration = 10;
    constexpr int kMaxCooldownDuration = 300;
    constexpr int kDamageDragStep = 1;
    constexpr int kMinBulletDamage = 1;
    constexpr int kMaxBulletDamage = 10;

    ImGui::TextColored(kHeaderColor, "【敵AI戦闘ステート設定】");
    ImGui::Separator();

    const char* stateNames[] = { "Aiming", "AttackCharge", "PounceStrike", "UnavoidableAttack", "Cooldown", "Stun", "Ghost" };
    int currentStateIndex = static_cast<int>(aiState_);
    ImGui::Text("AIステート: %s", (currentStateIndex >= 0 && currentStateIndex < kAiStateCount) ? stateNames[currentStateIndex] : "Unknown");

    ImGui::ProgressBar(attackGauge_, ImVec2(kZero, kZero), "Attack Gauge");
    if (aiState_ == AiState::Cooldown && cooldownDuration_ > 0) {
        float cdProgress = static_cast<float>(cooldownTimer_) / static_cast<float>(cooldownDuration_);
        ImGui::ProgressBar(cdProgress, ImVec2(kZero, kZero), ("Cooldown: " + std::to_string(cooldownTimer_)).c_str());
    }

    ImGui::Separator();
    ImGui::DragInt("クールタイム(F)##CooldownDuration", &cooldownDuration_, kCooldownDragStep, kMinCooldownDuration, kMaxCooldownDuration);
    ImGui::DragInt("敵弾攻撃力##EnemyDamage", &bulletDamage_, kDamageDragStep, kMinBulletDamage, kMaxBulletDamage);
#endif
}
