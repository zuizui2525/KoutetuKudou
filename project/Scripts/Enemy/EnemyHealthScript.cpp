#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyGhostScript.h"
#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemyHealthScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDouble = 2.0f;
    constexpr float kSmoothStepThree = 3.0f;
    constexpr float kTwoPi = std::numbers::pi_v<float> * 2.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr Vector4 kFlashColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kCriticalFlashColor = { 1.0f, 0.28f, 0.25f, 1.0f };
    constexpr float kHitFlashWhiteBlend = 0.78f;
    constexpr float kCriticalFlashBlend = 0.88f;
    constexpr Vector4 kCancelSparkColor = { 0.76f, 0.97f, 1.0f, 0.90f };
    constexpr Vector4 kCancelRingColor = { 0.48f, 0.92f, 1.0f, 0.72f };
    constexpr Vector4 kSpawnDustColor = { 0.44f, 0.38f, 0.34f, 0.82f };
    constexpr Vector4 kNormalAccentColor = { 1.0f, 0.42f, 0.14f, 1.0f };
    constexpr Vector4 kFastAccentColor = { 0.24f, 0.82f, 1.0f, 1.0f };
    constexpr Vector4 kShooterAccentColor = { 0.22f, 0.96f, 0.48f, 1.0f };
    constexpr Vector4 kHeavyAccentColor = { 1.0f, 0.16f, 0.20f, 1.0f };
    constexpr Vector4 kBomberAccentColor = { 1.0f, 0.86f, 0.14f, 1.0f };
    constexpr Vector4 kBossAccentColor = { 0.94f, 0.20f, 1.0f, 1.0f };
    constexpr float kSpawnFlashFadePower = 1.6f;
    constexpr float kSpawnWhiteBlend = 0.42f;
    constexpr float kSpawnGroundRingY = 0.06f;
    constexpr float kSpawnGroundDustY = 0.14f;
    constexpr float kSpawnBurstRingScaleMul = 2.6f;
    constexpr float kSpawnCompleteRingScaleMul = 3.1f;
    constexpr float kSpawnBurstRingAlpha = 0.88f;
    constexpr float kSpawnDustRadiusMul = 0.95f;
    constexpr float kSpawnDustScaleNormal = 1.35f;
    constexpr float kSpawnDustScaleLarge = 2.10f;
    constexpr float kSpawnDustRiseVelNormal = 2.25f;
    constexpr float kSpawnDustRiseVelLarge = 3.40f;
    constexpr float kSpawnWispScaleNormal = 1.45f;
    constexpr float kSpawnWispScaleLarge = 2.25f;
    constexpr float kSpawnWispRiseVelNormal = 3.10f;
    constexpr float kSpawnWispRiseVelLarge = 4.40f;
    constexpr float kSpawnCrawlSparkScaleNormal = 1.05f;
    constexpr float kSpawnCrawlSparkScaleLarge = 1.65f;
    constexpr int kSpawnBurstWispPointsNormal = 6;
    constexpr int kSpawnBurstWispPointsLarge = 10;
    constexpr int kSpawnStepWispPointsNormal = 2;
    constexpr int kSpawnStepWispPointsLarge = 4;
    constexpr uint32_t kSpawnBurstSparkCountNormal = 6;
    constexpr uint32_t kSpawnBurstSparkCountLarge = 12;
    constexpr uint32_t kSpawnStepSparkCountNormal = 2;
    constexpr uint32_t kSpawnStepSparkCountLarge = 4;
    constexpr float kSpawnCrawlAngleStepRad = 1.15f;
    constexpr float kSpawnRollPositiveSign = 1.0f;
    constexpr float kSpawnRollNegativeSign = -1.0f;
    constexpr float kSpawnPitchLiftStart = 0.65f;
    constexpr int kUnlitLightingMode = 0;
    constexpr int kHalfLambertLightingMode = 2;
    constexpr int kEvenParityModulo = 2;

    // 共通撃破・後方消滅バーストパーティクル定数（視界を遮らないコンパクト設計）
    constexpr float kDeathBurstWhiteBlend = 0.45f;
    constexpr float kDeathBurstRingScaleMul = 2.0f;
    constexpr float kDeathBossOuterRingMul = 1.45f;
    constexpr float kDeathFinishRingScaleMul = 1.5f;
    constexpr float kDeathBurstRingAlpha = 0.68f;
    constexpr float kDeathSparkScaleNormal = 0.65f;
    constexpr float kDeathSparkScaleHeavy = 0.95f;
    constexpr float kDeathSparkScaleBoss = 1.45f;
    constexpr float kDeathFinishSparkScaleMul = 0.75f;
    constexpr uint32_t kDeathSparkCountNormal = 6;
    constexpr uint32_t kDeathSparkCountHeavy = 10;
    constexpr uint32_t kDeathSparkCountBoss = 16;
    constexpr uint32_t kDeathFinishSparkCount = 4;
    constexpr int kDeathWispCountNormal = 3;
    constexpr int kDeathWispCountHeavy = 6;
    constexpr int kDeathWispCountBoss = 10;
    constexpr int kDeathFinishWispCount = 2;
    constexpr float kDeathWispScaleNormal = 0.85f;
    constexpr float kDeathWispScaleHeavy = 1.25f;
    constexpr float kDeathWispScaleBoss = 1.85f;
    constexpr float kDeathWispRiseVelNormal = 2.20f;
    constexpr float kDeathWispRiseVelHeavy = 3.00f;
    constexpr float kDeathWispRiseVelBoss = 4.20f;
    constexpr float kDeathWispSpreadMul = 0.72f;
    constexpr uint32_t kDeathGpuSparkNormal = 8;
    constexpr uint32_t kDeathGpuSparkHeavy = 14;
    constexpr uint32_t kDeathGpuSparkBoss = 28;
    constexpr uint32_t kDeathGpuSparkFinish = 6;
    constexpr float kDeathColorFlashDecayPow = 1.35f;
    constexpr const char* kPlayerObjectName = "Player";
    constexpr const char* kHeavyNameKeyword = "Heavy";
    constexpr const char* kBossNameKeyword = "Boss";
    constexpr const char* kFastNameKeyword = "Fast";
    constexpr const char* kShooterNameKeyword = "Shooter";
    constexpr const char* kBomberNameKeyword = "Bomber";
}

EnemyHealthScript::EnemyHealthScript()
    : ScriptComponent("EnemyHealthScript") {
}

void EnemyHealthScript::Awake() {
    hp_ = isBoss_ ? kDefaultBossHp
        : (isHeavy_ ? kDefaultHeavyHp
            : (isBomber_ ? kDefaultBomberHp
                : (isFast_ ? kDefaultFastHp
                    : (isShooter_ ? kDefaultShooterHp : kDefaultNormalHp))));
    maxHp_ = hp_;
    isDead_ = false;
    isDying_ = false;
    hitFlashTimer_ = 0;
    hitSquashTimer_ = 0;
    hitKnockbackCooldownTimer_ = 0;
    spawnIntroTimer_ = 0;
    spawnIntroDuration_ = kSpawnIntroDurationFrames;
    spawnAlertTimer_ = 0;
    spawnElapsedFrames_ = 0;
    spawnStartY_ = kZero;
    spawnTargetY_ = kZero;
    currentSpawnIntroY_ = kZero;
    spawnCrawlRollSign_ = kSpawnRollPositiveSign;
    spawnIntroInitialized_ = false;
    deathAnimTimer_ = 0;
    deathAnimDuration_ = kDeathAnimNormalFrames;
    defeatCause_ = DefeatCause::KilledByPlayer;
    deathOriginPos_ = { kZero, kZero, kZero };
    deathBaseRot_ = { kZero, kZero, kZero };
    originalLightingMode_ = kHalfLambertLightingMode;
    isOriginalScaleSaved_ = false;
}

void EnemyHealthScript::Start() {
    ResolveReferences();

    if (owner_) {
        const std::string& ownerName = owner_->GetName();
        if (!isBoss_ && ownerName.find(kBossNameKeyword) != std::string::npos) {
            SetBoss(true);
        } else if (!isHeavy_ && !isBoss_ && ownerName.find(kHeavyNameKeyword) != std::string::npos) {
            SetHeavy(true);
        } else if (!isFast_ && !isBoss_ && !isHeavy_ && ownerName.find(kFastNameKeyword) != std::string::npos) {
            SetFast(true);
        } else if (!isShooter_ && !isBoss_ && !isHeavy_ && !isFast_ && ownerName.find(kShooterNameKeyword) != std::string::npos) {
            SetShooter(true);
        } else if (!isBomber_ && !isBoss_ && !isHeavy_ && !isFast_ && !isShooter_ &&
                   ownerName.find(kBomberNameKeyword) != std::string::npos) {
            SetBomber(true);
        }
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            originalColor_ = mr->GetColor();
            originalLightingMode_ = mr->GetLightingMode();
        }
        EnsureOriginalScaleSaved();
        BeginSpawnIntro();
    }
}

void EnemyHealthScript::OnUpdate() {
    if (isDead_ || !owner_) {
        return;
    }

    // レベルアップ3択選択中は被弾フラッシュ・バウンド・出現演出を一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    ResolveReferences();
    if (isDying_) {
        UpdateDefeatSequence();
        return;
    }
    UpdateSpawnIntro();
    UpdateHitReactions();
}

void EnemyHealthScript::ResolveReferences() {
    if (owner_) {
        if (!enemyAI_) {
            enemyAI_ = owner_->GetComponent<EnemyAIScript>();
        }
        if (!ghostScript_) {
            ghostScript_ = owner_->GetComponent<EnemyGhostScript>();
        }
        if (!movementScript_) {
            movementScript_ = owner_->GetComponent<EnemyMovementScript>();
        }
    }
}

GameObject* EnemyHealthScript::FindPlayerObject() {
    ResolveReferences();
    if (enemyAI_) {
        if (auto* aiTarget = enemyAI_->GetTargetObject()) {
            cachedPlayer_ = aiTarget;
            return cachedPlayer_;
        }
    }
    if (!cachedPlayer_) {
        if (auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene())) {
            for (const auto& obj : scene->GetGameObjects()) {
                if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                    cachedPlayer_ = obj.get();
                    break;
                }
            }
        }
    }
    return cachedPlayer_;
}

float EnemyHealthScript::GetHpRatio() const {
    if (maxHp_ <= 0) {
        return kZero;
    }
    return std::clamp(static_cast<float>(hp_) / static_cast<float>(maxHp_), kZero, kOne);
}

void EnemyHealthScript::EnsureOriginalScaleSaved() {
    if (!isOriginalScaleSaved_ && owner_) {
        if (isHeavy_) {
            owner_->SetScale({ kHeavyEnemyBaseScale, kHeavyEnemyBaseScale, kHeavyEnemyBaseScale });
        } else if (isFast_) {
            owner_->SetScale({ kFastEnemyBaseScale, kFastEnemyBaseScale, kFastEnemyBaseScale });
        } else if (isShooter_) {
            owner_->SetScale({ kShooterEnemyBaseScale, kShooterEnemyBaseScale, kShooterEnemyBaseScale });
        } else if (isBomber_) {
            owner_->SetScale({ kBomberEnemyBaseScale, kBomberEnemyBaseScale, kBomberEnemyBaseScale });
        } else if (!isBoss_ && owner_->GetScale().x <= kPreservePrefabScaleThreshold) {
            owner_->SetScale({ kEnemyBaseScale, kEnemyBaseScale, kEnemyBaseScale });
        }
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }
}

void EnemyHealthScript::RestoreOriginalColor() {
    if (owner_ && hitFlashTimer_ == 0) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            mr->SetColor(originalColor_);
        }
    }
}

void EnemyHealthScript::RestoreOriginalScale() {
    if (owner_) {
        EnsureOriginalScaleSaved();
        owner_->SetScale(originalScale_);
    }
}

void EnemyHealthScript::ClearHitReactions() {
    hitFlashTimer_ = 0;
    hitSquashTimer_ = 0;
    hitKnockbackCooldownTimer_ = 0;
}

void EnemyHealthScript::MarkDead(bool hideOwner) {
    isDead_ = true;
    isDying_ = false;
    deathAnimTimer_ = 0;
    spawnIntroTimer_ = 0;
    spawnAlertTimer_ = 0;
    ClearHitReactions();
    if (owner_) {
        if (isOriginalScaleSaved_) {
            owner_->SetScale(originalScale_);
        }
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            mr->SetLightingMode(originalLightingMode_);
        }
        if (hideOwner) {
            owner_->SetVisible(false);
        }
    }
}

void EnemyHealthScript::BeginDefeatSequence(DefeatCause cause) {
    ResolveReferences();
    if (isDead_ || isDying_) {
        return;
    }
    if ((ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        return;
    }

    EnsureOriginalScaleSaved();
    isDying_ = true;
    defeatCause_ = cause;
    hp_ = 0;
    spawnIntroTimer_ = 0;
    spawnAlertTimer_ = 0;
    ClearHitReactions();

    if (movementScript_) {
        movementScript_->CancelVault();
    }

    const bool isBossBurst = (isBoss_ && cause == DefeatCause::KilledByPlayer);
    deathAnimDuration_ = isBossBurst ? kDeathAnimBossFrames : kDeathAnimNormalFrames;
    deathAnimTimer_ = deathAnimDuration_;

    if (owner_) {
        deathOriginPos_ = owner_->GetPosition();
        deathOriginPos_.y = (std::max)(deathOriginPos_.y, kSpawnGroundDustY);
        deathBaseRot_ = owner_->GetRotate();

        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            mr->SetLightingMode(kUnlitLightingMode);
            mr->SetColor(kFlashColor);
        }

        EmitDefeatBurstParticles(deathOriginPos_, isBossBurst, true);
    }

    // プレイヤー攻撃での撃破時のみ種別に応じたカメラシェイクを発生（後方カリング消滅時は揺らさない）
    if (cause == DefeatCause::KilledByPlayer) {
        if (isBoss_) {
            ShakeCamera(kDeathBossShakeIntensity, kDeathBossShakeDuration);
        } else if (isHeavy_) {
            ShakeCamera(kDeathHeavyShakeIntensity, kDeathHeavyShakeDuration);
        } else {
            ShakeCamera(kDeathNormalShakeIntensity, kDeathNormalShakeDuration);
        }
    }
}

void EnemyHealthScript::EmitDefeatBurstParticles(const Vector3& burstPos, bool isBossBurst, bool isInitialBurst) const {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    const Vector4 accent = GetArchetypeAccentColor();
    const Vector4 hotAccent = {
        accent.x + (kOne - accent.x) * kDeathBurstWhiteBlend,
        accent.y + (kOne - accent.y) * kDeathBurstWhiteBlend,
        accent.z + (kOne - accent.z) * kDeathBurstWhiteBlend,
        kOne
    };
    const float bodyRadius = (std::max)(
        (std::max)(std::abs(originalScale_.x), std::abs(originalScale_.z)),
        kEnemyBaseScale);

    // 1. 衝撃波リング（ボスは2重リング、通常・後方消滅は1枚）
    if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
        const float ringMul = isInitialBurst ? kDeathBurstRingScaleMul : kDeathFinishRingScaleMul;
        const float ringScale = bodyRadius * ringMul;
        EffectPlayParam ringParam;
        ringParam.position = { burstPos.x, kSpawnGroundRingY, burstPos.z };
        ringParam.scale = { ringScale, ringScale, kOne };
        ringParam.colorOverride = { accent.x, accent.y, accent.z, kDeathBurstRingAlpha };
        ringPool->EmitAt(1, ringParam);

        if (isBossBurst && isInitialBurst) {
            const float outerScale = ringScale * kDeathBossOuterRingMul;
            ringParam.scale = { outerScale, outerScale, kOne };
            ringParam.colorOverride = { hotAccent.x, hotAccent.y, hotAccent.z, kDeathBurstRingAlpha };
            ringPool->EmitAt(1, ringParam);
        }
    }

    // 2. 放射状に飛び散る破片・火花スパーク
    if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
        const uint32_t sparkCount = isInitialBurst
            ? (isBossBurst ? kDeathSparkCountBoss : (isHeavy_ ? kDeathSparkCountHeavy : kDeathSparkCountNormal))
            : kDeathFinishSparkCount;
        float sparkScale = isBossBurst ? kDeathSparkScaleBoss
            : (isHeavy_ ? kDeathSparkScaleHeavy : kDeathSparkScaleNormal);
        if (!isInitialBurst) {
            sparkScale *= kDeathFinishSparkScaleMul;
        }
        EffectPlayParam sparkParam;
        sparkParam.position = burstPos;
        sparkParam.scale = { sparkScale, sparkScale, sparkScale };
        sparkParam.colorOverride = isInitialBurst ? hotAccent : accent;
        sparkPool->EmitAt(sparkCount, sparkParam);
    }

    // 3. 爆散地点から立ち昇るエネルギー残滓ウィスプ
    if (auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName)) {
        const int wispCount = isInitialBurst
            ? (isBossBurst ? kDeathWispCountBoss : (isHeavy_ ? kDeathWispCountHeavy : kDeathWispCountNormal))
            : kDeathFinishWispCount;
        const float wispScale = isBossBurst ? kDeathWispScaleBoss
            : (isHeavy_ ? kDeathWispScaleHeavy : kDeathWispScaleNormal);
        const float riseVel = isBossBurst ? kDeathWispRiseVelBoss
            : (isHeavy_ ? kDeathWispRiseVelHeavy : kDeathWispRiseVelNormal);
        const float spreadRadius = bodyRadius * kDeathWispSpreadMul;
        const float angleStep = kTwoPi / static_cast<float>((std::max)(1, wispCount));

        for (int i = 0; i < wispCount; ++i) {
            const float angle = angleStep * static_cast<float>(i);
            EffectPlayParam wispParam;
            wispParam.position = {
                burstPos.x + std::cos(angle) * spreadRadius,
                burstPos.y,
                burstPos.z + std::sin(angle) * spreadRadius
            };
            wispParam.scale = { wispScale, wispScale, wispScale };
            wispParam.velocityOverride = { kZero, riseVel, kZero };
            wispParam.colorOverride = (i % kEvenParityModulo == 0) ? hotAccent : Vector4{
                accent.x, accent.y, accent.z, kDeathBurstRingAlpha
            };
            wispPool->EmitAt(1, wispParam);
        }
    }

    // 4. GPU パーティクルの瞬間バースト
    const uint32_t gpuCount = isInitialBurst
        ? (isBossBurst ? kDeathGpuSparkBoss : (isHeavy_ ? kDeathGpuSparkHeavy : kDeathGpuSparkNormal))
        : kDeathGpuSparkFinish;
    effectMgr->PlayGPUEffect(burstPos, gpuCount);
}

void EnemyHealthScript::UpdateDefeatSequence() {
    if (!isDying_ || !owner_) {
        return;
    }

    if (deathAnimTimer_ > 0) {
        deathAnimTimer_--;
    }

    const bool isBossBurst = (isBoss_ && defeatCause_ == DefeatCause::KilledByPlayer);
    const float progress = (deathAnimDuration_ > 0)
        ? std::clamp(kOne - static_cast<float>(deathAnimTimer_) / static_cast<float>(deathAnimDuration_), kZero, kOne)
        : kOne;

    // ボス撃破時は途中に多段破裂スパークを追加発生させる
    if (isBossBurst && (deathAnimTimer_ == kBossMidBurstFrameA || deathAnimTimer_ == kBossMidBurstFrameB)) {
        EmitDefeatBurstParticles(deathOriginPos_, true, false);
    }

    // 1. 急膨張 → 回転しながら急収縮する崩壊スケール＆回転モーション
    const float peakScale = isBossBurst ? kDeathSwellPeakBoss : kDeathSwellPeakNormal;
    float scaleMul = kDeathShrinkMinScale;
    if (progress <= kDeathSwellEndRatio) {
        const float localT = progress / kDeathSwellEndRatio;
        scaleMul = kOne + (peakScale - kOne) * (kOne - (kOne - localT) * (kOne - localT));
    } else {
        const float localT = (progress - kDeathSwellEndRatio) / (kOne - kDeathSwellEndRatio);
        const float shrinkT = localT * localT;
        scaleMul = peakScale + (kDeathShrinkMinScale - peakScale) * shrinkT;
    }
    owner_->SetScale({
        originalScale_.x * scaleMul,
        originalScale_.y * scaleMul,
        originalScale_.z * scaleMul
    });

    const float elapsedFrames = static_cast<float>(deathAnimDuration_ - deathAnimTimer_);
    owner_->SetRotate({
        deathBaseRot_.x,
        deathBaseRot_.y + elapsedFrames * kDeathSpinSpeedYaw,
        deathBaseRot_.z + elapsedFrames * kDeathSpinSpeedRoll
    });

    // 2. 白熱フラッシュから種別カラーへ燃え尽きる発光フェード
    if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
        const Vector4 accent = GetArchetypeAccentColor();
        const float flashMix = std::pow(std::clamp(kOne - progress, kZero, kOne), kDeathColorFlashDecayPow);
        mr->SetColor({
            accent.x + (kFlashColor.x - accent.x) * flashMix,
            accent.y + (kFlashColor.y - accent.y) * flashMix,
            accent.z + (kFlashColor.z - accent.z) * flashMix,
            std::clamp(kOne - progress, kZero, kOne)
        });
    }

    // 3. 演出完了時の最終遷移（通常敵のプレイヤー撃破はオレンジ残滓を重ねず幽霊化へ接続、ボス・後方消滅は完了バースト後に消滅）
    if (deathAnimTimer_ <= 0) {
        isDying_ = false;

        if (defeatCause_ == DefeatCause::KilledByPlayer && !isBoss_ && ghostScript_) {
            owner_->SetPosition(deathOriginPos_);
            ghostScript_->EnterGhostState();
        } else {
            EmitDefeatBurstParticles(deathOriginPos_, isBossBurst, false);
            MarkDead(true);
        }
    }
}

void EnemyHealthScript::SetBoss(bool isBoss) {
    isBoss_ = isBoss;
    if (isBoss_) {
        isHeavy_ = false;
        isFast_ = false;
        isShooter_ = false;
        isBomber_ = false;
    }
    maxHp_ = isBoss_ ? kDefaultBossHp
        : (isHeavy_ ? kDefaultHeavyHp
            : (isBomber_ ? kDefaultBomberHp
                : (isFast_ ? kDefaultFastHp
                    : (isShooter_ ? kDefaultShooterHp : kDefaultNormalHp))));
    hp_ = maxHp_;
}

void EnemyHealthScript::SetHeavy(bool isHeavy) {
    ResolveReferences();
    isHeavy_ = isHeavy;
    if (isHeavy_) {
        isBoss_ = false;
        isFast_ = false;
        isShooter_ = false;
        isBomber_ = false;
    }
    maxHp_ = isHeavy_ ? kDefaultHeavyHp : (isBoss_ ? kDefaultBossHp : kDefaultNormalHp);
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isHeavy_ ? kHeavyEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isHeavy_ && enemyAI_) {
        enemyAI_->ConfigureForHeavy();
    }
}

void EnemyHealthScript::SetFast(bool isFast) {
    ResolveReferences();
    isFast_ = isFast;
    if (isFast_) {
        isBoss_ = false;
        isHeavy_ = false;
        isShooter_ = false;
        isBomber_ = false;
    }
    maxHp_ = isFast_ ? kDefaultFastHp : kDefaultNormalHp;
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isFast_ ? kFastEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isFast_ && enemyAI_) {
        enemyAI_->ConfigureForFast();
    }
}

void EnemyHealthScript::SetShooter(bool isShooter) {
    ResolveReferences();
    isShooter_ = isShooter;
    if (isShooter_) {
        isBoss_ = false;
        isHeavy_ = false;
        isFast_ = false;
        isBomber_ = false;
    }
    maxHp_ = isShooter_ ? kDefaultShooterHp : kDefaultNormalHp;
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isShooter_ ? kShooterEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isShooter_ && enemyAI_) {
        enemyAI_->ConfigureForShooter();
    }
}

void EnemyHealthScript::SetBomber(bool isBomber) {
    ResolveReferences();
    isBomber_ = isBomber;
    if (isBomber_) {
        isBoss_ = false;
        isHeavy_ = false;
        isFast_ = false;
        isShooter_ = false;
    }
    maxHp_ = isBomber_ ? kDefaultBomberHp : kDefaultNormalHp;
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isBomber_ ? kBomberEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isBomber_ && enemyAI_) {
        enemyAI_->ConfigureForBomber();
    }
}

void EnemyHealthScript::SetCustomMaxHp(int hp) {
    maxHp_ = (std::max)(kMinHp, hp);
    hp_ = maxHp_;
}

void EnemyHealthScript::TakeDamage(int amount, bool isCritical) {
    ResolveReferences();
    if (isDead_ || isDying_ || (ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        return;
    }

    EnsureOriginalScaleSaved();

    if (movementScript_) {
        movementScript_->CancelVault();
    }

    int finalDamage = isCritical ? (amount * kCriticalMultiplier) : amount;
    hp_ -= finalDamage;
    hitFlashTimer_ = kHitFlashDuration;

    if (owner_) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            const Vector4& targetFlash = isCritical ? kCriticalFlashColor : kFlashColor;
            const float blend = isCritical ? kCriticalFlashBlend : kHitFlashWhiteBlend;
            mr->SetColor({
                originalColor_.x + (targetFlash.x - originalColor_.x) * blend,
                originalColor_.y + (targetFlash.y - originalColor_.y) * blend,
                originalColor_.z + (targetFlash.z - originalColor_.z) * blend,
                originalColor_.w
            });
        }
    }

    // 1. 被弾ノックバック演出（高速連射時の過剰吹き飛びを防ぐクールタイム付き・ダウン中はさらに抑制）
    if (owner_ && hitKnockbackCooldownTimer_ <= 0) {
        if (auto* playerObj = FindPlayerObject()) {
            Vector3 ePos = owner_->GetPosition();
            Vector3 pPos = playerObj->GetPosition();
            Vector3 pushDir = { ePos.x - pPos.x, kZero, ePos.z - pPos.z };
            float pLenSq = pushDir.x * pushDir.x + pushDir.z * pushDir.z;
            if (pLenSq > kEpsilon) {
                float invLen = kOne / std::sqrt(pLenSq);
                bool isStunned = (enemyAI_ != nullptr && enemyAI_->IsStunnedOrDowned());
                float knockbackMul = isStunned ? kStunnedKnockbackMultiplier : kOne;
                if (isHeavy_) {
                    knockbackMul *= kHeavyKnockbackMultiplier;
                }
                float knockbackDist = kHitKnockbackDist * knockbackMul;
                ePos.x += pushDir.x * invLen * knockbackDist;
                ePos.z += pushDir.z * invLen * knockbackDist;
                owner_->SetPosition(ePos);
                hitKnockbackCooldownTimer_ = kHitKnockbackCooldownFrames;
            }
        }
    }

    // 2. 被弾縮みバウンド変形（Squash）
    hitSquashTimer_ = kDefaultHitSquashDuration;
    if (owner_) {
        owner_->SetScale({
            originalScale_.x * kHitSquashScale.x,
            originalScale_.y * kHitSquashScale.y,
            originalScale_.z * kHitSquashScale.z
        });
    }

    // 3. 攻撃阻止（カウンター / アタックキャンセル）判定
    if (enemyAI_ && enemyAI_->TryInterruptAttack()) {
        hitSquashTimer_ = 0;
        RestoreOriginalScale();

        ShakeCamera(kCancelShakeIntensity, kCancelShakeDuration);
        if (owner_) {
            if (auto* effectMgr = EffectManager::GetInstance()) {
                const Vector3 pos = owner_->GetPosition();
                if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
                    EffectPlayParam sparkParam{};
                    sparkParam.position = pos;
                    sparkParam.scale = { kCancelSparkScale, kCancelSparkScale, kCancelSparkScale };
                    sparkParam.colorOverride = kCancelSparkColor;
                    sparkPool->EmitAt(kCancelSparkCount, sparkParam);
                }
                if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
                    const float bodyRadius = (std::max)(
                        (std::max)(std::abs(originalScale_.x), std::abs(originalScale_.z)),
                        kEnemyBaseScale);
                    const float ringScale = bodyRadius * kCancelRingScaleMul;
                    EffectPlayParam ringParam{};
                    ringParam.position = { pos.x, kSpawnGroundRingY, pos.z };
                    ringParam.scale = { ringScale, ringScale, kOne };
                    ringParam.colorOverride = kCancelRingColor;
                    ringPool->EmitAt(1, ringParam);
                }
                effectMgr->PlayGPUEffect(pos, kCancelGpuSparkCount);
            }
        }
    }

    // 4. HP 0 時の撃破遷移（共通撃破崩壊演出を経由し、通常敵は完了後に幽霊化・ボスは大型爆散後に完全消滅）
    if (hp_ <= 0) {
        hp_ = 0;
        BeginDefeatSequence(DefeatCause::KilledByPlayer);
    }
}

float EnemyHealthScript::GetSpawnIntroProgress() const {
    if (!spawnIntroInitialized_ || spawnIntroTimer_ <= 0 || spawnIntroDuration_ <= 0) {
        return kOne;
    }
    return std::clamp(
        kOne - static_cast<float>(spawnIntroTimer_) / static_cast<float>(spawnIntroDuration_),
        kZero, kOne);
}

float EnemyHealthScript::GetSpawnIntroPitchOffset() const {
    if (!IsSpawnIntroActive()) {
        return kZero;
    }
    const float progress = GetSpawnIntroProgress();
    if (progress <= kSpawnPitchLiftStart) {
        return kSpawnCrawlPitchMaxRad;
    }
    const float liftT = std::clamp(
        (progress - kSpawnPitchLiftStart) / (kOne - kSpawnPitchLiftStart),
        kZero, kOne);
    return kSpawnCrawlPitchMaxRad * (kOne - liftT * liftT);
}

float EnemyHealthScript::GetSpawnIntroRollOffset() const {
    if (!IsSpawnIntroActive()) {
        return kZero;
    }
    const float progress = GetSpawnIntroProgress();
    const float decay = kOne - progress;
    return std::sin(progress * kSpawnCrawlRollCycles * kTwoPi) * kSpawnCrawlRollAmpRad * decay * spawnCrawlRollSign_;
}

Vector4 EnemyHealthScript::GetArchetypeAccentColor() const {
    if (isBoss_) return kBossAccentColor;
    if (isHeavy_) return kHeavyAccentColor;
    if (isBomber_) return kBomberAccentColor;
    if (isShooter_) return kShooterAccentColor;
    if (isFast_) return kFastAccentColor;
    return kNormalAccentColor;
}

void EnemyHealthScript::EmitSpawnCrawlParticles(const Vector3& basePos, bool isBurstStage) const {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    const bool isLargeEnemy = (isBoss_ || isHeavy_);
    const Vector4 accent = GetArchetypeAccentColor();
    const float bodyRadius = (std::max)(
        (std::max)(std::abs(originalScale_.x), std::abs(originalScale_.z)),
        kEnemyBaseScale);

    // 1. 地面の亀裂・這い上がり衝撃波リング（開始時・完了時のみ）
    if (isBurstStage) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            const float ringMul = (spawnIntroTimer_ <= 0) ? kSpawnCompleteRingScaleMul : kSpawnBurstRingScaleMul;
            const float ringScale = bodyRadius * ringMul;
            EffectPlayParam ringParam;
            ringParam.position = { basePos.x, kSpawnGroundRingY, basePos.z };
            ringParam.scale = { ringScale, ringScale, kOne };
            ringParam.colorOverride = { accent.x, accent.y, accent.z, kSpawnBurstRingAlpha };
            ringPool->EmitAt(1, ringParam);
        }
    }

    // 2. 地面を掻き分けて噴き上がる土埃＆敵種別カラーの霊気ウィスプ
    if (auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName)) {
        const int pointCount = isBurstStage
            ? (isLargeEnemy ? kSpawnBurstWispPointsLarge : kSpawnBurstWispPointsNormal)
            : (isLargeEnemy ? kSpawnStepWispPointsLarge : kSpawnStepWispPointsNormal);
        const float ringRadius = bodyRadius * kSpawnDustRadiusMul;
        const float baseAngle = static_cast<float>(spawnElapsedFrames_) * kSpawnCrawlAngleStepRad;
        const float angleStep = kTwoPi / static_cast<float>((std::max)(1, pointCount));

        for (int i = 0; i < pointCount; ++i) {
            const float angle = baseAngle + angleStep * static_cast<float>(i);
            const bool isDust = (i % kEvenParityModulo == 0);
            const float pScale = isDust
                ? (isLargeEnemy ? kSpawnDustScaleLarge : kSpawnDustScaleNormal)
                : (isLargeEnemy ? kSpawnWispScaleLarge : kSpawnWispScaleNormal);
            const float riseVel = isDust
                ? (isLargeEnemy ? kSpawnDustRiseVelLarge : kSpawnDustRiseVelNormal)
                : (isLargeEnemy ? kSpawnWispRiseVelLarge : kSpawnWispRiseVelNormal);

            EffectPlayParam wispParam;
            wispParam.position = {
                basePos.x + std::cos(angle) * ringRadius,
                kSpawnGroundDustY,
                basePos.z + std::sin(angle) * ringRadius
            };
            wispParam.scale = { pScale, pScale, pScale };
            wispParam.velocityOverride = { kZero, riseVel, kZero };
            wispParam.colorOverride = isDust ? kSpawnDustColor : Vector4{
                accent.x + (kOne - accent.x) * kSpawnWhiteBlend,
                accent.y + (kOne - accent.y) * kSpawnWhiteBlend,
                accent.z + (kOne - accent.z) * kSpawnWhiteBlend,
                kSpawnBurstRingAlpha
            };
            wispPool->EmitAt(1, wispParam);
        }
    }

    // 3. アスファルト片・火花のはじけパーティクル
    if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
        const uint32_t sparkCount = isBurstStage
            ? (isLargeEnemy ? kSpawnBurstSparkCountLarge : kSpawnBurstSparkCountNormal)
            : (isLargeEnemy ? kSpawnStepSparkCountLarge : kSpawnStepSparkCountNormal);
        const float sparkScale = isLargeEnemy ? kSpawnCrawlSparkScaleLarge : kSpawnCrawlSparkScaleNormal;
        EffectPlayParam sparkParam;
        sparkParam.position = { basePos.x, kSpawnGroundDustY, basePos.z };
        sparkParam.scale = { sparkScale, sparkScale, sparkScale };
        sparkParam.colorOverride = isBurstStage ? Vector4{
            accent.x + (kOne - accent.x) * kSpawnWhiteBlend,
            accent.y + (kOne - accent.y) * kSpawnWhiteBlend,
            accent.z + (kOne - accent.z) * kSpawnWhiteBlend,
            kOne
        } : kSpawnDustColor;
        sparkPool->EmitAt(sparkCount, sparkParam);
    }
}

void EnemyHealthScript::BeginSpawnIntro() {
    if (spawnIntroInitialized_ || !owner_) {
        return;
    }
    spawnIntroInitialized_ = true;
    const bool isLargeEnemy = (isBoss_ || isHeavy_);
    spawnIntroDuration_ = isLargeEnemy ? kSpawnIntroLargeDurationFrames : kSpawnIntroDurationFrames;
    spawnIntroTimer_ = spawnIntroDuration_;
    spawnAlertTimer_ = kSpawnAlertDurationFrames;
    spawnElapsedFrames_ = 0;

    Vector3 pos = owner_->GetPosition();
    spawnTargetY_ = movementScript_ ? movementScript_->GetTargetGroundY() : pos.y;
    const float bodyHeight = (std::max)(std::abs(originalScale_.y), kEnemyBaseScale);
    spawnStartY_ = -(bodyHeight * kSpawnEmergeDepthScaleMul);
    currentSpawnIntroY_ = spawnStartY_;
    spawnCrawlRollSign_ = (pos.x >= kZero) ? kSpawnRollPositiveSign : kSpawnRollNegativeSign;

    pos.y = currentSpawnIntroY_;
    owner_->SetPosition(pos);
    owner_->SetScale({
        originalScale_.x * kSpawnIntroStartWidthRatio,
        originalScale_.y * kSpawnIntroStartHeightRatio,
        originalScale_.z * kSpawnIntroStartWidthRatio
    });

    const Vector4 accent = GetArchetypeAccentColor();
    if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
        mr->SetColor({
            accent.x + (kOne - accent.x) * kSpawnWhiteBlend,
            accent.y + (kOne - accent.y) * kSpawnWhiteBlend,
            accent.z + (kOne - accent.z) * kSpawnWhiteBlend,
            originalColor_.w
        });
    }

    EmitSpawnCrawlParticles(pos, true);
    if (auto* effectMgr = EffectManager::GetInstance()) {
        const uint32_t sparkCount = isLargeEnemy ? kSpawnSparkCountLarge : kSpawnSparkCountNormal;
        effectMgr->PlayGPUEffect({ pos.x, kSpawnGroundDustY, pos.z }, sparkCount);
    }
}

void EnemyHealthScript::UpdateSpawnIntro() {
    if (!spawnIntroInitialized_) {
        return;
    }

    spawnElapsedFrames_++;
    if (spawnAlertTimer_ > 0) {
        spawnAlertTimer_--;
    }

    if (spawnIntroTimer_ <= 0) {
        return;
    }

    if ((ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        spawnIntroTimer_ = 0;
        return;
    }

    spawnIntroTimer_--;
    const float progress = GetSpawnIntroProgress();
    const float smoothEase = progress * progress * (kSmoothStepThree - kDouble * progress);
    const float crawlPulse =
        std::sin(progress * kSpawnCrawlPulseFreqCycles * kTwoPi) * kSpawnCrawlPulseAmp * (kOne - progress);
    const float emergeT = std::clamp(smoothEase + crawlPulse, kZero, kOne);

    currentSpawnIntroY_ = spawnStartY_ + (spawnTargetY_ - spawnStartY_) * emergeT;
    Vector3 pos = owner_->GetPosition();
    pos.y = currentSpawnIntroY_;
    owner_->SetPosition(pos);

    // 這い上がり途中の連続土埃＆霊気パーティクル
    if (spawnIntroTimer_ > 0 && (spawnElapsedFrames_ % kSpawnCrawlEmitIntervalFrames) == 0) {
        EmitSpawnCrawlParticles(pos, false);
    }

    // 縦伸び細身から地上定着へオーバーシュート補間（被弾縮み中は被弾演出を優先）
    if (hitSquashTimer_ <= 0) {
        float widthMul = kOne;
        float heightMul = kOne;
        if (progress <= kSpawnIntroPeakProgress) {
            const float localT = progress / kSpawnIntroPeakProgress;
            const float easeScale = kOne - (kOne - localT) * (kOne - localT);
            widthMul = kSpawnIntroStartWidthRatio + (kSpawnIntroPeakScaleRatio - kSpawnIntroStartWidthRatio) * easeScale;
            heightMul = kSpawnIntroStartHeightRatio + (kSpawnIntroPeakScaleRatio - kSpawnIntroStartHeightRatio) * easeScale;
        } else {
            const float localT = (progress - kSpawnIntroPeakProgress) / (kOne - kSpawnIntroPeakProgress);
            widthMul = kSpawnIntroPeakScaleRatio + (kOne - kSpawnIntroPeakScaleRatio) * localT;
            heightMul = widthMul;
        }
        owner_->SetScale({
            originalScale_.x * widthMul,
            originalScale_.y * heightMul,
            originalScale_.z * widthMul
        });
    }

    // 出現時の種別アクセント発光から通常装甲カラーへフェード
    const bool isStunned = (enemyAI_ != nullptr && enemyAI_->IsStunnedOrDowned());
    if (hitFlashTimer_ <= 0 && !isStunned) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            const float flashWeight = std::pow(std::clamp(kOne - progress, kZero, kOne), kSpawnFlashFadePower);
            const Vector4 accent = GetArchetypeAccentColor();
            const Vector4 flashTint = {
                accent.x + (kOne - accent.x) * kSpawnWhiteBlend,
                accent.y + (kOne - accent.y) * kSpawnWhiteBlend,
                accent.z + (kOne - accent.z) * kSpawnWhiteBlend,
                originalColor_.w
            };
            mr->SetColor({
                originalColor_.x + (flashTint.x - originalColor_.x) * flashWeight,
                originalColor_.y + (flashTint.y - originalColor_.y) * flashWeight,
                originalColor_.z + (flashTint.z - originalColor_.z) * flashWeight,
                originalColor_.w
            });
        }
    }

    if (spawnIntroTimer_ == 0) {
        pos.y = spawnTargetY_;
        owner_->SetPosition(pos);
        if (hitSquashTimer_ <= 0) {
            owner_->SetScale(originalScale_);
        }
        if (hitFlashTimer_ <= 0 && !isStunned) {
            RestoreOriginalColor();
        }
        EmitSpawnCrawlParticles(pos, true);
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect({ pos.x, kSpawnGroundDustY, pos.z }, kSpawnLandingSparkCount);
        }
    }
}

void EnemyHealthScript::UpdateHitReactions() {
    if ((ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        return;
    }

    if (hitKnockbackCooldownTimer_ > 0) {
        hitKnockbackCooldownTimer_--;
    }

    if (hitFlashTimer_ > 0) {
        hitFlashTimer_--;
        bool isStunned = (enemyAI_ != nullptr && enemyAI_->IsStunnedOrDowned());
        if (hitFlashTimer_ == 0 && owner_ && !isStunned) {
            if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
                mr->SetColor(originalColor_);
            }
        }
    }

    if (hitSquashTimer_ > 0) {
        hitSquashTimer_--;
        bool isPouncing = (enemyAI_ != nullptr && enemyAI_->GetAiState() == EnemyAIScript::AiState::PounceStrike);
        if (hitSquashTimer_ == 0 && owner_ && !isPouncing) {
            owner_->SetScale(originalScale_);
        }
    }
}

void EnemyHealthScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.45f, 0.45f, 1.0f };
    constexpr int kDragStep = 1;
    constexpr int kMaxHpInspectorLimit = 500;

    ImGui::TextColored(kHeaderColor, "【敵HP・被弾リアクション】");
    ImGui::Separator();

    if (ImGui::Checkbox("ボス属性##EnemyHealthIsBoss", &isBoss_)) {
        SetBoss(isBoss_);
    }
    if (ImGui::Checkbox("重装追跡敵属性##EnemyHealthIsHeavy", &isHeavy_)) {
        SetHeavy(isHeavy_);
    }
    if (ImGui::DragInt("最大HP##EnemyHealthMaxHP", &maxHp_, kDragStep, kMinHp, kMaxHpInspectorLimit)) {
        maxHp_ = (std::max)(kMinHp, maxHp_);
        hp_ = (std::min)(hp_, maxHp_);
    }
    ImGui::ProgressBar(GetHpRatio(), ImVec2(kZero, kZero),
        (std::to_string(hp_) + " / " + std::to_string(maxHp_)).c_str());
    ImGui::Text("状態: %s | フラッシュ残F: %d", isDead_ ? "消滅 (Dead)" : "アクティブ", hitFlashTimer_);
#endif
}
