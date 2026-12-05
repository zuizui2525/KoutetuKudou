#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Enemy/BombProjectileScript.h"
#include "Scripts/Player/BulletScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#include <random>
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
    constexpr float kDownPitchRad = 0.58f;
    constexpr float kDownRollRad = 0.28f;
    constexpr float kDescendWobbleFreq = 0.35f;
    constexpr float kDescendWobbleRollAmp = 0.14f;
    constexpr float kDownPoseLerpSpeed = 0.10f;
    constexpr float kPositiveRollSign = 1.0f;
    constexpr float kNegativeRollSign = -1.0f;
    constexpr int kDownWakeupBlinkPeriod = 6;
    constexpr int kDownWakeupBlinkHalf = 3;
    constexpr float kFramesPerSecond = 60.0f;

    constexpr Vector4 kDefaultEnemyColor = { 1.0f, 0.1f, 0.1f, 1.0f };
    constexpr Vector4 kDownedBodyColor = { 0.38f, 0.44f, 0.58f, 1.0f };
    constexpr Vector4 kDownWakeupFlashColor = { 0.85f, 0.88f, 0.95f, 1.0f };
    constexpr Vector4 kHeavyBulletColor = { 1.0f, 0.14f, 0.08f, 1.0f };
    constexpr float kHeavyPounceScaleMultiplier = 1.08f;
    constexpr float kHeavyPouncePulseDelta = 0.04f;
    constexpr Vector4 kMarkerYellowColor = { 255.0f / 255.0f, 200.0f / 255.0f, 30.0f / 255.0f, 0.95f };
    constexpr Vector4 kMarkerRedColor = { 255.0f / 255.0f, 40.0f / 255.0f, 30.0f / 255.0f, 1.0f };
    constexpr Vector4 kMarkerWhiteFlash = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector3 kDefaultFireDir = { 0.0f, 0.0f, -1.0f };

    constexpr const char* kPlayerObjectName = "Player";

    int RollRandomInt(int minVal, int maxVal) {
        if (maxVal <= minVal) {
            return minVal;
        }
        static std::mt19937 sRng(std::random_device{}());
        std::uniform_int_distribution<int> dist(minVal, maxVal);
        return dist(sRng);
    }

    int ApplyCooldownRandomJitter(int baseFrames, float jitterRatio, int minFrames) {
        const int halfSpan = static_cast<int>(static_cast<float>(baseFrames) * jitterRatio);
        const int offset = RollRandomInt(-halfSpan, halfSpan);
        return (std::max)(minFrames, baseFrames + offset);
    }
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
        return ForceDown();
    }
    return false;
}

bool EnemyAIScript::ForceDown() {
    auto* health = ResolveHealthScript();
    if (IsDead() || IsGhost() || (health != nullptr && health->IsDying())) {
        return false;
    }

    attackGauge_ = kZero;
    strikeVulnerableTimer_ = 0;
    aiState_ = AiState::Stun;
    stunPhase_ = StunPhase::Descending;
    stunTimer_ = kDownDurationFrames;
    downCollapseTimer_ = kGroundCollapseFrames;
    stunAnimTimer_ = kZero;
    currentDownPoseRatio_ = kZero;
    if (owner_) {
        downYawLock_ = owner_->GetRotate().y;
        downRollSign_ = (owner_->GetPosition().x >= kZero) ? kPositiveRollSign : kNegativeRollSign;
    }
    if (auto* move = ResolveMovementScript()) {
        move->CancelVault();
    }
    return true;
}

void EnemyAIScript::ConfigureForHeavy() {
    bulletDamage_ = kHeavyBulletDamage;
    cooldownDuration_ = kHeavyCooldownDuration;
    postDownCooldownFrames_ = kHeavyPostDownCooldownFrames;
    attackGaugeSpeed_ = kHeavyAttackGaugeSpeed;
    strikeDurationFrames_ = kHeavyStrikeVulnerableDuration;
    heavyAimDelayFrames_ = kHeavyAimDelayFrames;
    heavyAimDelayTimer_ = 0;
    initialAttackJitterTimer_ = RollRandomInt(kHeavyInitJitterMin, kHeavyInitJitterMax);

    if (auto* move = ResolveMovementScript()) {
        move->SetEnemyType(EnemyMovementScript::EnemyType::HeavyPursuer);
    }
}

void EnemyAIScript::ConfigureForFast() {
    bulletDamage_ = kEnemyBulletDamage;
    cooldownDuration_ = kFastCooldownDuration;
    postDownCooldownFrames_ = kPostDownCooldownFrames;
    attackGaugeSpeed_ = kFastAttackGaugeSpeed;
    strikeDurationFrames_ = kFastStrikeVulnerableDuration;
    initialAttackJitterTimer_ = RollRandomInt(kFastInitJitterMin, kFastInitJitterMax);

    if (auto* move = ResolveMovementScript()) {
        move->SetEnemyType(EnemyMovementScript::EnemyType::FlyBy);
    }
}

void EnemyAIScript::ConfigureForShooter() {
    bulletDamage_ = kEnemyBulletDamage;
    cooldownDuration_ = kShooterCooldownDuration;
    postDownCooldownFrames_ = kPostDownCooldownFrames;
    attackGaugeSpeed_ = kAttackGaugeSpeed;
    strikeDurationFrames_ = kAirborneVulnerableDuration;
    initialAttackJitterTimer_ = RollRandomInt(kShooterInitJitterMin, kShooterInitJitterMax);

    if (auto* move = ResolveMovementScript()) {
        move->SetEnemyType(EnemyMovementScript::EnemyType::Ambush);
    }
}

void EnemyAIScript::ConfigureForBomber() {
    bulletDamage_ = kEnemyBulletDamage;
    cooldownDuration_ = kBomberCooldownDuration;
    postDownCooldownFrames_ = kPostDownCooldownFrames;
    attackGaugeSpeed_ = kBomberAttackGaugeSpeed;
    strikeDurationFrames_ = kBomberStrikeVulnerableDuration;
    initialAttackJitterTimer_ = RollRandomInt(kBomberInitJitterMin, kBomberInitJitterMax);

    if (auto* move = ResolveMovementScript()) {
        move->SetEnemyType(EnemyMovementScript::EnemyType::Bomber);
    }
}

void EnemyAIScript::NotifyEnterGhostState() {
    aiState_ = AiState::Ghost;
    stunPhase_ = StunPhase::None;
    attackGauge_ = kZero;
    strikeVulnerableTimer_ = 0;
    stunTimer_ = 0;
    downCollapseTimer_ = 0;
    stunAnimTimer_ = kZero;
    currentDownPoseRatio_ = kZero;
    if (auto* move = ResolveMovementScript()) {
        move->CancelVault();
    }
}

float EnemyAIScript::GetOverallAttackProgress() const {
    const float effectiveGaugeSpeed = (attackGaugeSpeed_ > kEpsilon) ? attackGaugeSpeed_ : kAttackGaugeSpeed;
    const float chargeTotalFrames = kOne / effectiveGaugeSpeed;
    const float pounceTotalFrames = static_cast<float>((std::max)(1, strikeDurationFrames_));
    const float totalAttackFrames = chargeTotalFrames + pounceTotalFrames;

    if (totalAttackFrames <= kEpsilon) {
        return kZero;
    }

    if (aiState_ == AiState::AttackCharge) {
        float elapsedFrames = std::clamp(attackGauge_, kZero, kOne) * chargeTotalFrames;
        return std::clamp(elapsedFrames / totalAttackFrames, kZero, kOne);
    } else if (aiState_ == AiState::PounceStrike) {
        float pounceElapsed = static_cast<float>(strikeDurationFrames_ - strikeVulnerableTimer_);
        float elapsedFrames = chargeTotalFrames + std::clamp(pounceElapsed, kZero, pounceTotalFrames);
        return std::clamp(elapsedFrames / totalAttackFrames, kZero, kOne);
    }
    return kZero;
}

bool EnemyAIScript::IsAttackImminent() const {
    return aiState_ == AiState::PounceStrike && strikeVulnerableTimer_ <= kAttackImminentFrames;
}

float EnemyAIScript::GetAttackImminentRatio() const {
    if (!IsAttackImminent() || kAttackImminentFrames <= 0) {
        return kZero;
    }
    float ratio = kOne - static_cast<float>(strikeVulnerableTimer_) / static_cast<float>(kAttackImminentFrames);
    return std::clamp(ratio, kZero, kOne);
}

bool EnemyAIScript::HasLineOfSightToPlayer() const {
    if (!owner_ || !targetObject_) return false;
    return MapRendererScript::HasLineOfSightXZ(owner_->GetPosition(), targetObject_->GetPosition(), kLosCheckRadius);
}

void EnemyAIScript::Awake() {
    aiState_ = AiState::Aiming;
    stunPhase_ = StunPhase::None;
    attackGauge_ = kZero;
    attackGaugeSpeed_ = kAttackGaugeSpeed;
    cooldownTimer_ = 0;
    cooldownDuration_ = kDefaultCooldownDuration;
    postDownCooldownFrames_ = kPostDownCooldownFrames;
    strikeDurationFrames_ = kAirborneVulnerableDuration;
    stunTimer_ = 0;
    downCollapseTimer_ = 0;
    stunAnimTimer_ = kZero;
    currentDownPoseRatio_ = kZero;
    downYawLock_ = kZero;
    downRollSign_ = kPositiveRollSign;
    strikeVulnerableTimer_ = 0;
    rushAimDelayTimer_ = 0;
    heavyAimDelayFrames_ = kHeavyAimDelayFrames;
    heavyAimDelayTimer_ = 0;
    initialAttackJitterTimer_ = RollRandomInt(kNormalInitJitterMin, kNormalInitJitterMax);
    bulletDamage_ = kEnemyBulletDamage;
    airbornePulseTimer_ = kZero;
}

void EnemyAIScript::Start() {
    auto* health = ResolveHealthScript();
    ResolveMovementScript();
    if (health) {
        if (health->IsHeavy()) {
            ConfigureForHeavy();
        } else if (health->IsFast()) {
            ConfigureForFast();
        } else if (health->IsShooter()) {
            ConfigureForShooter();
        } else if (health->IsBomber()) {
            ConfigureForBomber();
        }
    }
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

    // 撃破崩壊演出中および幽霊化中はAI行動をスキップ
    if (IsGhost() || (health != nullptr && health->IsDying())) {
        return;
    }

    Vector3 pos = owner_->GetPosition();
    Vector3 playerPos = targetObject_->GetPosition();

    const bool isHeavy = (health != nullptr && health->IsHeavy()) ||
                         (movement != nullptr && movement->GetEnemyType() == EnemyMovementScript::EnemyType::HeavyPursuer);
    const bool isShooter = (health != nullptr && health->IsShooter());
    const bool isBomber = (health != nullptr && health->IsBomber()) ||
                          (movement != nullptr && movement->GetEnemyType() == EnemyMovementScript::EnemyType::Bomber);

    // 1. カリング判定（プレイヤー後方へ離脱した際も幽霊化・シェイク無しの共通撃破演出で消滅）
    const float cullDistanceBack = isHeavy ? kHeavyCullDistanceBack : kCullDistanceBack;
    if (playerPos.z - pos.z > cullDistanceBack) {
        if (health) {
            health->BeginDefeatSequence(EnemyHealthScript::DefeatCause::BackCull);
        } else {
            owner_->SetVisible(false);
        }
        return;
    }

    // 2. プレイヤー方向への視線同期（這い上がり中は前傾＋もがきロール補正、スタン中は姿勢演出に委ねる）
    Vector3 toPlayer = { playerPos.x - pos.x, playerPos.y - pos.y, playerPos.z - pos.z };
    float distXZ = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);
    float yaw = std::atan2(toPlayer.x, toPlayer.z);
    float pitch = -std::atan2(toPlayer.y, distXZ > kEpsilon ? distXZ : kEpsilon);
    const bool isSpawnIntroActive = (health != nullptr && health->IsSpawnIntroActive());
    if (aiState_ != AiState::Stun) {
        const float crawlPitch = isSpawnIntroActive ? health->GetSpawnIntroPitchOffset() : kZero;
        const float crawlRoll = isSpawnIntroActive ? health->GetSpawnIntroRollOffset() : kZero;
        owner_->SetRotate({ pitch + crawlPitch, yaw, crawlRoll });
    }

    float distToPlayer = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y + toPlayer.z * toPlayer.z);
    airbornePulseTimer_ += kAirbornePulseStep;

    // 3. アーキタイプ別移動・壁回避・重なり分離を EnemyMovementScript へ委譲
    if (movement) {
        movement->UpdateMovement(pos, playerPos, pitch, yaw, static_cast<int>(aiState_), airbornePulseTimer_);
    }

    // 這い上がり登場演出中は攻撃ステートの進行を待機し、地上へ出切ってから戦闘開始する
    if (isSpawnIntroActive) {
        owner_->SetPosition(pos);
        return;
    }

    // 4. 戦闘ステートマシン（Aiming → AttackCharge → PounceStrike → UnavoidableAttack → Cooldown）
    switch (aiState_) {
    case AiState::Aiming:
        UpdateAimingState(pos, playerPos, distToPlayer, movement, isHeavy, isShooter, isBomber);
        break;
    case AiState::AttackCharge:
        UpdateAttackChargeState(pos, health, isBomber);
        break;
    case AiState::PounceStrike:
        UpdatePounceStrikeState(health, isHeavy);
        break;
    case AiState::UnavoidableAttack:
        UpdateUnavoidableAttackState(health, isBomber);
        break;
    case AiState::Cooldown:
        UpdateCooldownState(health);
        break;
    case AiState::Stun:
        UpdateStunState(pos, health, movement);
        break;
    case AiState::Ghost:
        break;
    }

    owner_->SetPosition(pos);
}

void EnemyAIScript::UpdateAimingState(
    const Vector3& pos,
    const Vector3& playerPos,
    float distToPlayer,
    EnemyMovementScript* movement,
    bool isHeavy,
    bool isShooter,
    bool isBomber) {
    // 個体別の初回攻撃待機ゆらぎを消費し、同時出現した同種敵の一斉攻撃を防ぐ
    if (initialAttackJitterTimer_ > 0) {
        initialAttackJitterTimer_--;
        return;
    }

    const auto enemyType = movement ? movement->GetEnemyType() : EnemyMovementScript::EnemyType::Ambush;
    bool readyToCharge = false;
    if (enemyType == EnemyMovementScript::EnemyType::ParallelChaser) {
        readyToCharge = (movement != nullptr && movement->IsParallelCruiseReady());
    } else if (enemyType == EnemyMovementScript::EnemyType::RushSurround) {
        rushAimDelayTimer_++;
        readyToCharge = (rushAimDelayTimer_ >= kRushSurroundAimDelayFrames);
    } else if (enemyType == EnemyMovementScript::EnemyType::HeavyPursuer || isHeavy) {
        heavyAimDelayTimer_++;
        readyToCharge = (heavyAimDelayTimer_ >= heavyAimDelayFrames_);
    } else {
        readyToCharge = true;
    }

    const float perceptionRange = isBomber
        ? kBomberPerceptionRange
        : (isHeavy ? kHeavyPerceptionRange : (isShooter ? kShooterPerceptionRange : kAmbushPerceptionRange));
    // ボマーは山なり放物線投擲のため、自機前方側の射程内であれば地上ビル遮蔽に縛られず投擲可能
    const bool canEngageTarget = isBomber
        ? (pos.z >= playerPos.z - kBomberFrontAllowedBackOffset)
        : HasLineOfSightToPlayer();
    if (readyToCharge && distToPlayer <= perceptionRange && canEngageTarget) {
        aiState_ = AiState::AttackCharge;
        attackGauge_ = kZero;
        heavyAimDelayTimer_ = 0;
        if (movement && enemyType == EnemyMovementScript::EnemyType::ParallelChaser) {
            movement->ResetParallelCruiseTimer();
        }
    }
}

void EnemyAIScript::UpdateAttackChargeState(Vector3& pos, EnemyHealthScript* health, bool isBomber) {
    if (!isBomber && !HasLineOfSightToPlayer()) {
        attackGauge_ = (std::max)(kZero, attackGauge_ - attackGaugeSpeed_ * kChargeDecayMul);
        if (attackGauge_ <= kZero) {
            aiState_ = AiState::Aiming;
        }
        return;
    }

    attackGauge_ += attackGaugeSpeed_;

    // 予備動作 1: 高周波震動
    const float shakeAngle = attackGauge_ * kChargeShakeFreqMul;
    pos.x += std::sin(shakeAngle) * (kChargeShakeIntensity * attackGauge_);

    // 予備動作 2: チャージ発光（黄 → 赤白点滅）
    const bool isHitFlashing = (health != nullptr && health->IsHitFlashing());
    if (owner_ && !isHitFlashing) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            Vector4 chargeColor = health ? health->GetOriginalColor() : kDefaultEnemyColor;
            if (attackGauge_ >= kChargeCriticalThreshold) {
                const bool blink = (static_cast<int>(attackGauge_ * kChargeBlinkFreqMul) % kBlinkModulo) == 0;
                chargeColor = blink ? kMarkerWhiteFlash : kMarkerRedColor;
            } else if (attackGauge_ >= kChargeWarningThreshold) {
                chargeColor = kMarkerYellowColor;
            }
            mr->SetColor(chargeColor);
        }
    }

    if (attackGauge_ >= kOne) {
        aiState_ = AiState::PounceStrike;
        strikeVulnerableTimer_ = strikeDurationFrames_;
    }
}

void EnemyAIScript::UpdatePounceStrikeState(EnemyHealthScript* health, bool isHeavy) {
    if (owner_) {
        const Vector3 baseScale = health
            ? health->GetOriginalScale()
            : Vector3{
                EnemyHealthScript::kEnemyBaseScale,
                EnemyHealthScript::kEnemyBaseScale,
                EnemyHealthScript::kEnemyBaseScale
            };
        const float pulse = kHalf + kHalf * std::sin(airbornePulseTimer_ * kAirborneScalePulseFrequency);
        const float baseMul = isHeavy ? kHeavyPounceScaleMultiplier : kAirborneBaseScaleMultiplier;
        const float pulseDelta = isHeavy ? kHeavyPouncePulseDelta : kAirbornePulseScaleDelta;
        const float scaleMultiplier = baseMul + pulse * pulseDelta;
        owner_->SetScale({
            baseScale.x * scaleMultiplier,
            baseScale.y * scaleMultiplier,
            baseScale.z * scaleMultiplier
        });
    }

    const bool isHitFlashing = (health != nullptr && health->IsHitFlashing());
    if (owner_ && !isHitFlashing) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            const bool blink = (strikeVulnerableTimer_ % kPounceBlinkPeriod) < kPounceBlinkHalf;
            mr->SetColor(blink ? kMarkerWhiteFlash : kMarkerRedColor);
        }
    }

    if (strikeVulnerableTimer_ > 0) {
        strikeVulnerableTimer_--;
        if (strikeVulnerableTimer_ == 0) {
            aiState_ = AiState::UnavoidableAttack;
        }
    }
}

void EnemyAIScript::UpdateUnavoidableAttackState(EnemyHealthScript* health, bool isBomber) {
    if (health) {
        health->RestoreOriginalScale();
    }

    if (isBomber) {
        ThrowBomb();
    } else {
        FireBullet();
    }
    aiState_ = AiState::Cooldown;
    cooldownTimer_ = ApplyCooldownRandomJitter(cooldownDuration_, kCooldownJitterRatio, kMinJitteredCooldownFrames);
    if (health) {
        health->RestoreOriginalColor();
    }
}

void EnemyAIScript::UpdateCooldownState(EnemyHealthScript* health) {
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
}

void EnemyAIScript::UpdateStunState(
    const Vector3& pos,
    EnemyHealthScript* health,
    EnemyMovementScript* movement) {
    if (health && !health->IsHitSquashing()) {
        health->RestoreOriginalScale();
    }

    stunAnimTimer_ += kOne;
    currentDownPoseRatio_ = (std::min)(kOne, currentDownPoseRatio_ + kDownPoseLerpSpeed);

    const bool isHitFlashing = (health != nullptr && health->IsHitFlashing());

    if (stunPhase_ == StunPhase::Descending) {
        if (downCollapseTimer_ > 0) {
            downCollapseTimer_--;
        }

        const float wobble =
            std::sin(stunAnimTimer_ * kDescendWobbleFreq) * kDescendWobbleRollAmp * (kOne - currentDownPoseRatio_ * kHalf);
        const float downPitch = kDownPitchRad * currentDownPoseRatio_;
        const float downRoll = downRollSign_ * kDownRollRad * currentDownPoseRatio_ + wobble;
        owner_->SetRotate({ downPitch, downYawLock_, downRoll });

        if (!isHitFlashing) {
            if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
                mr->SetColor(kDownedBodyColor);
            }
        }

        const bool reachedGround = (movement == nullptr) || movement->IsAtDownGroundHeight(pos.y);
        if (reachedGround && downCollapseTimer_ <= 0) {
            stunPhase_ = StunPhase::Downed;
            stunTimer_ = kDownDurationFrames;
            currentDownPoseRatio_ = kOne;
        }
        return;
    }

    // 地上ダウン維持フェーズ（2.0 秒間静止し、復帰直前に点滅予兆）
    owner_->SetRotate({ kDownPitchRad, downYawLock_, downRollSign_ * kDownRollRad });

    if (!isHitFlashing) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            Vector4 bodyColor = kDownedBodyColor;
            if (stunTimer_ <= kDownWakeupBlinkFrames) {
                const bool blink = (stunTimer_ % kDownWakeupBlinkPeriod) < kDownWakeupBlinkHalf;
                bodyColor = blink ? kDownWakeupFlashColor : kDownedBodyColor;
            }
            mr->SetColor(bodyColor);
        }
    }

    if (stunTimer_ <= 0) return;
    stunTimer_--;
    if (stunTimer_ != 0) return;

    stunPhase_ = StunPhase::None;
    currentDownPoseRatio_ = kZero;
    attackGauge_ = kZero;
    rushAimDelayTimer_ = 0;
    heavyAimDelayTimer_ = 0;
    if (movement) {
        movement->ResetParallelCruiseTimer();
    }
    aiState_ = AiState::Cooldown;
    cooldownTimer_ = ApplyCooldownRandomJitter(postDownCooldownFrames_, kCooldownJitterRatio, kMinJitteredCooldownFrames);
    if (health) {
        health->RestoreOriginalColor();
        if (!health->IsHitSquashing()) {
            health->RestoreOriginalScale();
        }
    }
}

void EnemyAIScript::FireBullet() {
    if (!owner_ || !targetObject_) return;

    auto* health = ResolveHealthScript();
    const bool isHeavy = (health != nullptr && health->IsHeavy());

    Vector3 pos = owner_->GetPosition();
    Vector3 playerPos = targetObject_->GetPosition();

    Vector3 diff = { playerPos.x - pos.x, playerPos.y - pos.y, playerPos.z - pos.z };
    float lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    Vector3 dir = kDefaultFireDir;
    if (lenSq > kEpsilon) {
        float invLen = kOne / std::sqrt(lenSq);
        dir = { diff.x * invLen, diff.y * invLen, diff.z * invLen };
    }

    Vector3 spawnPos = isHeavy
        ? Vector3{
            pos.x + dir.x * kHeavyBulletSpawnForwardOffset,
            pos.y + dir.y * kHeavyBulletSpawnForwardOffset,
            pos.z + dir.z * kHeavyBulletSpawnForwardOffset
        }
        : Vector3{ pos.x, pos.y, pos.z + kBulletSpawnOffsetZ };

    GameObject* bulletObj = BulletScript::AcquirePooledBullet(spawnPos, false);
    if (bulletObj) {
        if (auto* bulletScript = bulletObj->GetComponent<BulletScript>()) {
            bulletScript->SetDirection(dir);
            bulletScript->SetSpeed(isHeavy ? kHeavyBulletSpeed : kEnemyBulletSpeed);
            bulletScript->SetMaxLifeTime(kEnemyBulletMaxLifeTime);
            bulletScript->SetDamage(bulletDamage_);
            bulletScript->SetIsPlayerBullet(false);
            if (isHeavy) {
                bulletScript->SetVisualScale(kHeavyBulletVisualScale);
                bulletScript->SetCollisionRadius(kHeavyBulletCollisionRadius);
            }
        }
        if (isHeavy) {
            if (auto* mr = bulletObj->GetComponent<MeshRendererComponent>()) {
                mr->SetColor(kHeavyBulletColor);
            }
        }
    }
}

void EnemyAIScript::ThrowBomb() {
    if (!owner_ || !targetObject_) return;

    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    const Vector3 enemyPos = owner_->GetPosition();
    const Vector3 launchPos = { enemyPos.x, enemyPos.y + kBomberLaunchHeightOffset, enemyPos.z };
    const Vector3 playerPos = targetObject_->GetPosition();

    // プレイヤーの走行速度と方向から着弾予定地点を緩やかに先読み（拘束停止中は足元を直撃狙い）
    Vector3 aimTarget = { playerPos.x, kBomberTargetLandingY, playerPos.z };
    const auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    const bool isPlayerRestrained = (phaseCtrl != nullptr && phaseCtrl->IsRestrained());
    if (!isPlayerRestrained) {
        if (auto* playerCtrl = targetObject_->GetComponent<PlayerControllerScript>()) {
            const Vector3 pDir = playerCtrl->GetDirection();
            const float speedPerFrame = playerCtrl->GetEffectiveMoveSpeed();
            const float dx = playerPos.x - launchPos.x;
            const float dz = playerPos.z - launchPos.z;
            const float approxDist = std::sqrt(dx * dx + dz * dz);
            constexpr float kEstBombAvgSpeedPerSec = 11.5f;
            constexpr float kEstBombMinFlightSec = 3.6f;
            constexpr float kEstBombMaxFlightSec = 4.8f;
            const float estFlightSec = std::clamp(approxDist / kEstBombAvgSpeedPerSec, kEstBombMinFlightSec, kEstBombMaxFlightSec);
            const float estFlightFrames = estFlightSec * kFramesPerSecond;
            const float leadDist = (std::min)(kBomberMaxLeadDistance, speedPerFrame * estFlightFrames * kBomberLeadTimeRatio);

            aimTarget.x += pDir.x * leadDist;
            aimTarget.z += pDir.z * leadDist;
        }
    }

    // 先読みした着弾地点がビル内部にならないよう安全押し戻し
    const Vector3 pushout = MapRendererScript::GetBuildingPushout(aimTarget, kBomberBuildingPushRadius);
    aimTarget.x += pushout.x;
    aimTarget.z += pushout.z;

    auto bombObj = std::make_unique<GameObject>("EnemyBombProjectile");
    bombObj->SetTransient(true);
    bombObj->SetPosition(launchPos);
    if (auto* bombScript = bombObj->AddComponent<BombProjectileScript>()) {
        bombScript->Launch(launchPos, aimTarget);
    }
    scene->AddGameObject(std::move(bombObj));

    if (auto* effectMgr = EffectManager::GetInstance()) {
        effectMgr->PlayGPUEffect(launchPos, kBomberLaunchSparkCount);
    }
}

void EnemyAIScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.3f, 0.3f, 1.0f };
    constexpr int kAiStateCount = 7;
    constexpr int kCooldownDragStep = 5;
    constexpr int kMinCooldownDuration = 10;
    constexpr int kMaxCooldownDuration = 600;
    constexpr int kMinAimDelayFrames = 0;
    constexpr int kMaxAimDelayFrames = 600;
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
    if (aiState_ == AiState::Stun) {
        const char* phaseLabel = (stunPhase_ == StunPhase::Descending) ? "緩降下中 (Descending)" : "地上ダウン中 (Downed)";
        float downRemainSec = static_cast<float>(stunTimer_) / kFramesPerSecond;
        float downProgress = static_cast<float>(stunTimer_) / static_cast<float>(kDownDurationFrames);
        ImGui::Text("ダウン状態: %s (残 %.2f 秒)", phaseLabel, downRemainSec);
        ImGui::ProgressBar(downProgress, ImVec2(kZero, kZero), "Down Timer");
    }

    ImGui::Separator();
    ImGui::DragInt("攻撃開始待機(F)##HeavyAimDelay", &heavyAimDelayFrames_, kCooldownDragStep, kMinAimDelayFrames, kMaxAimDelayFrames);
    ImGui::DragInt("クールタイム(F)##CooldownDuration", &cooldownDuration_, kCooldownDragStep, kMinCooldownDuration, kMaxCooldownDuration);
    ImGui::DragInt("敵弾攻撃力##EnemyDamage", &bulletDamage_, kDamageDragStep, kMinBulletDamage, kMaxBulletDamage);
#endif
}
