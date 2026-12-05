#include "Scripts/Enemy/EnemyHudVisualScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Circle/Circle2DObject.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Zuizui.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemyHudVisualScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDouble = 2.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kHalfPi = kPi * kHalf;
    constexpr float kTwoPi = kPi * kDouble;
    constexpr int kUnlitLightingMode = 0;

    constexpr float kNearClipW = 0.05f;
    constexpr float kScreenCullMargin = 80.0f;
    constexpr float kMarkerPulseStep = 0.08f;
    constexpr float kChargeShakeFreqMul = 2.0f;
    constexpr float kChargeShakeRadiusAmp = 1.5f;
    constexpr float kBaseRingOuterPad = 1.0f;
    constexpr float kMinRingRadius = 1.0f;
    constexpr float kChargeFillSegmentMinSpan = 0.01f;
    constexpr float kImminentFlareMinScale = 0.35f;
    constexpr float kImminentFlarePeakBoost = 0.65f;
    constexpr float kImminentDiagonalAngleCos = 0.70710678f; // cos(45deg)
    constexpr float kImminentDiagonalThickRatio = 0.70f;

    // 進行度＆HPカラー閾値
    constexpr float kYellowHpRatioThreshold = 0.5f;
    constexpr float kRedHpRatioThreshold = 0.2f;
    constexpr float kCriticalProgressThreshold = 0.85f;
    constexpr float kMidChargeProgressThreshold = 0.50f;
    constexpr float k3DBlinkSpeedMul = 50.0f;
    constexpr float k2DBlinkSpeedMul = 6.0f;
    constexpr float kImminentBlinkFreqMul = 10.0f;
    constexpr int kBlinkModulo = 2;

    // 脅威ビジュアライザー定数
    constexpr float kSoundAngleRange = 0.62f;
    constexpr float kSoundWaveFreqMul = 5.5f;
    constexpr float kSoundWaveAngleMul = 2.0f;
    constexpr float kSoundWaveBaseRatio = 0.6f;
    constexpr float kSoundWaveAmpRatio = 0.4f;
    constexpr float kTickBaseThickness = 2.0f;
    constexpr float kTickProximityThickBonus = 1.5f;
    constexpr float kTickProximityAlphaBonus = 0.45f;
    constexpr float kThreatArcSpanRad = 0.50f;
    constexpr float kThreatWingThickRatio = 0.85f;

    // 3D足元出現衝撃波＆攻撃予兆リングカラー定数
    constexpr Vector4 kSpawnWaveNormalColor = { 0.35f, 0.92f, 1.0f, 0.88f };
    constexpr Vector4 kSpawnWaveHeavyColor = { 1.0f, 0.38f, 0.18f, 0.94f };
    constexpr Vector4 kSpawnWaveBossColor = { 0.96f, 0.35f, 1.0f, 0.95f };
    constexpr Vector4 kLockOnBracketIntroColor = { 1.0f, 0.92f, 0.30f, 0.98f };
    constexpr Vector4 kLockOnPulseRingColor = { 0.85f, 0.98f, 1.0f, 0.92f };
    constexpr Vector4 kSpawnAlertArrowNormalColor = { 0.32f, 0.95f, 1.0f, 0.95f };
    constexpr Vector4 kSpawnAlertArrowHeavyColor = { 1.0f, 0.45f, 0.15f, 0.98f };
    constexpr float kLockOnBracketRestAlphaMul = 0.68f;
    constexpr float kLockOnBaseRingFlashAlpha = 0.85f;
    constexpr float kLockOnHpFlashBlend = 0.78f;
    constexpr float kSpawnAlertArrowLengthRatio = 0.82f;
    constexpr float kSpawnAlertBlinkFreqMul = 9.0f;
    constexpr int kCornerCount = 4;
    constexpr int kLinesPerCorner = 2;

    // 3D足元攻撃予兆リングカラー定数
    constexpr Vector4 k3DChargeRingWarmColor = { 1.0f, 0.82f, 0.15f, 0.78f };
    constexpr Vector4 k3DChargeRingOrangeColor = { 1.0f, 0.42f, 0.08f, 0.86f };
    constexpr Vector4 k3DChargeRingColor = { 1.0f, 0.16f, 0.12f, 0.90f };
    constexpr Vector4 k3DChargeRingBlinkColor = { 1.0f, 0.98f, 0.90f, 0.96f };
    constexpr float k3DGroundRingAlphaRatio = 0.72f;
    constexpr float k3DImminentPulseAmp = 0.08f;

    // 2Dターゲットサイト＆HPゲージカラー
    constexpr Vector4 kHpSegmentEmptyColor = { 35.0f / 255.0f, 40.0f / 255.0f, 50.0f / 255.0f, 0.45f };
    constexpr Vector4 kHpSegmentGreenColor = { 40.0f / 255.0f, 240.0f / 255.0f, 100.0f / 255.0f, 0.95f };
    constexpr Vector4 kHpSegmentYellowColor = { 255.0f / 255.0f, 210.0f / 255.0f, 25.0f / 255.0f, 0.95f };
    constexpr Vector4 kHpSegmentRedColor = { 255.0f / 255.0f, 45.0f / 255.0f, 45.0f / 255.0f, 0.95f };
    constexpr Vector4 kBossHpSegmentColor = { 245.0f / 255.0f, 55.0f / 255.0f, 245.0f / 255.0f, 0.95f };
    constexpr Vector4 kTargetBaseRingColor = { 25.0f / 255.0f, 30.0f / 255.0f, 40.0f / 255.0f, 0.40f };
    constexpr Vector4 kChargeTrackRingColor = { 20.0f / 255.0f, 24.0f / 255.0f, 32.0f / 255.0f, 0.62f };
    constexpr Vector4 kCrosshairNormalColor = { 180.0f / 255.0f, 220.0f / 255.0f, 255.0f / 255.0f, 0.75f };
    constexpr Vector4 kCrosshairFastColor = { 70.0f / 255.0f, 235.0f / 255.0f, 255.0f / 255.0f, 0.90f };
    constexpr Vector4 kCrosshairShooterColor = { 70.0f / 255.0f, 245.0f / 255.0f, 130.0f / 255.0f, 0.90f };
    constexpr Vector4 kCrosshairBomberColor = { 255.0f / 255.0f, 175.0f / 255.0f, 40.0f / 255.0f, 0.95f };
    constexpr Vector4 kCrosshairHeavyColor = { 255.0f / 255.0f, 110.0f / 255.0f, 90.0f / 255.0f, 0.90f };
    constexpr Vector4 kCrosshairBossColor = { 255.0f / 255.0f, 215.0f / 255.0f, 80.0f / 255.0f, 0.85f };
    constexpr Vector4 kCrosshairStunnedColor = { 90.0f / 255.0f, 235.0f / 255.0f, 255.0f / 255.0f, 0.95f };

    // 攻撃警告＆音波カラー
    constexpr Vector4 kMarkerYellowColor = { 255.0f / 255.0f, 210.0f / 255.0f, 35.0f / 255.0f, 0.96f };
    constexpr Vector4 kMarkerOrangeColor = { 255.0f / 255.0f, 110.0f / 255.0f, 20.0f / 255.0f, 0.98f };
    constexpr Vector4 kMarkerRedColor = { 255.0f / 255.0f, 40.0f / 255.0f, 30.0f / 255.0f, 1.0f };
    constexpr Vector4 kMarkerWhiteFlash = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kImminentFlashCoreColor = { 1.0f, 0.98f, 0.88f, 1.0f };
    constexpr Vector4 kImminentFlashSubColor = { 1.0f, 0.30f, 0.20f, 0.92f };
    constexpr Vector4 kTickBaseRgb = { 0.80f, 0.90f, 1.0f, 1.0f };
    constexpr Vector4 kSoundWaveRgb = { 0.35f, 0.85f, 1.0f, 1.0f };

    constexpr const char* kWhiteTextureName = "white";
    constexpr const char* kAlphaPsoName = "Object3D_Alpha";
}

EnemyHudVisualScript::EnemyHudVisualScript()
    : ScriptComponent("EnemyHudVisualScript") {
}

EnemyHudVisualScript::~EnemyHudVisualScript() {
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
}

void EnemyHudVisualScript::Awake() {
    markerPulseTimer_ = kZero;
    lockOnIntroFrame_ = 0;
    offscreenFrames_ = 0;
    lockOnIntroStarted_ = false;
}

void EnemyHudVisualScript::Start() {
    ResolveReferences();
}

void EnemyHudVisualScript::ResolveReferences() {
    if (!owner_) return;
    if (!enemyAI_) {
        enemyAI_ = owner_->GetComponent<EnemyAIScript>();
    }
    if (!healthScript_) {
        healthScript_ = owner_->GetComponent<EnemyHealthScript>();
    }
}

void EnemyHudVisualScript::EnsureTargetSightVisuals() {
    if (targetBaseRing_) return;

    targetBaseRing_ = std::make_unique<Ring2DObject>();
    targetBaseRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(targetBaseRing_.get());

    lockOnPulseRing_ = std::make_unique<Ring2DObject>();
    lockOnPulseRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(lockOnPulseRing_.get());

    for (int i = 0; i < kLockOnBracketLineCount; ++i) {
        lockOnBrackets_[i] = std::make_unique<Line2DObject>();
        lockOnBrackets_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(lockOnBrackets_[i].get());
    }

    EnsureHpSegmentPool(kDefaultHpSegmentCount);

    chargeGaugeTrackRing_ = std::make_unique<Ring2DObject>();
    chargeGaugeTrackRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(chargeGaugeTrackRing_.get());

    for (int i = 0; i < kChargeGaugeSegmentCount; ++i) {
        chargeGaugeSegments_[i] = std::make_unique<Line2DObject>();
        chargeGaugeSegments_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(chargeGaugeSegments_[i].get());
    }

    for (int i = 0; i < kImminentFlashLineCount; ++i) {
        imminentFlashLines_[i] = std::make_unique<Line2DObject>();
        imminentFlashLines_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(imminentFlashLines_[i].get());
    }

    targetCenterDot_ = std::make_unique<Circle2DObject>();
    targetCenterDot_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(targetCenterDot_.get());

    for (int i = 0; i < kCrosshairLineCount; ++i) {
        targetCrossLines_[i] = std::make_unique<Line2DObject>();
        targetCrossLines_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(targetCrossLines_[i].get());
        targetCrossLines_[i]->SetThickness(kMarkerThickness);
    }

    for (int i = 0; i < kRadialTickCount; ++i) {
        radialTicks_[i] = std::make_unique<Line2DObject>();
        radialTicks_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(radialTicks_[i].get());
    }

    threatRay_ = std::make_unique<Line2DObject>();
    threatRay_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(threatRay_.get());

    for (int i = 0; i < kThreatArrowWingCount; ++i) {
        threatArrowWings_[i] = std::make_unique<Line2DObject>();
        threatArrowWings_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(threatArrowWings_[i].get());
    }

    for (int i = 0; i < kThreatArcSegmentCount; ++i) {
        threatArcBars_[i] = std::make_unique<Line2DObject>();
        threatArcBars_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(threatArcBars_[i].get());
    }
}

void EnemyHudVisualScript::EnsureHpSegmentPool(int requiredCount) {
    const int clampedCount = std::clamp(requiredCount, kMinHpSegmentCount, kMaxHpSegmentCount);
    while (static_cast<int>(hpSegments_.size()) < clampedCount) {
        auto seg = std::make_unique<Line2DObject>();
        seg->Initialize();
        SceneHierarchy::GetInstance()->Unregister(seg.get());
        hpSegments_.push_back(std::move(seg));
    }
}

void EnemyHudVisualScript::EnsureChargeRingVisuals() {
    if (!spawnWaveRing_) {
        spawnWaveRing_ = std::make_unique<FlatRingObject>(
            k3DChargeRingDivide, k3DChargeRingBaseOuterRadius, kSpawnWaveInnerRadius);
        spawnWaveRing_->SetAutoRegisterHierarchy(false);
        spawnWaveRing_->Initialize(kUnlitLightingMode);
    }
    if (!groundChargeRing_) {
        groundChargeRing_ = std::make_unique<FlatRingObject>(
            k3DChargeRingDivide, k3DChargeRingBaseOuterRadius, k3DChargeFillInnerRadius);
        groundChargeRing_->SetAutoRegisterHierarchy(false);
        groundChargeRing_->Initialize(kUnlitLightingMode);
    }
}

void EnemyHudVisualScript::Draw() {
    // 3Dチャージリングは半透明描画のため DrawTransparent() パスで全不透明オブジェクト描画後に実行する
}

void EnemyHudVisualScript::DrawTransparent() {
    ResolveReferences();
    if (!owner_ || !owner_->IsVisible() || !enemyAI_) return;
    if (healthScript_ && (healthScript_->IsDead() || healthScript_->IsDying())) return;
    if (enemyAI_->IsGhost()) return;

    DrawSpawnWaveRing();

    if (showChargeRings_) {
        DrawChargeRings();
    }
}

void EnemyHudVisualScript::Draw2D() {
    ResolveReferences();
    if (!owner_ || !owner_->IsVisible() || !enemyAI_) return;
    if (healthScript_ && (healthScript_->IsDead() || healthScript_->IsDying())) return;

    // レベルアップ3択選択中はターゲットサイト・脅威レーダーを非表示
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // 幽霊状態中は通常の敵ターゲットサイト・脅威レーダーを描画しない
    if (enemyAI_->IsGhost()) {
        return;
    }

    markerPulseTimer_ += kMarkerPulseStep;

    if (showTargetSight_) {
        DrawTargetSight();
    }
    if (showThreatIndicator_) {
        DrawThreatIndicator();
    }
}

void EnemyHudVisualScript::DrawSpawnWaveRing() {
    if (!healthScript_) return;

    const int elapsed = healthScript_->GetSpawnElapsedFrames();
    if (elapsed <= 0 || elapsed >= kSpawnWaveDurationFrames) {
        return;
    }

    EnsureChargeRingVisuals();
    if (!spawnWaveRing_) return;

    const float progress = std::clamp(
        static_cast<float>(elapsed) / static_cast<float>(kSpawnWaveDurationFrames),
        kZero, kOne);
    const float invP = kOne - progress;
    const float easeOut = kOne - (invP * invP * invP);

    const bool isBoss = healthScript_->IsBoss();
    const bool isHeavy = healthScript_->IsHeavy();
    const Vector3 origScale = healthScript_->GetOriginalScale();
    const float baseScale = (std::max)(
        (std::max)(std::abs(origScale.x), std::abs(origScale.z)),
        EnemyHealthScript::kEnemyBaseScale);

    const float waveRadius = baseScale * (kSpawnWaveStartScaleMul + (kSpawnWaveEndScaleMul - kSpawnWaveStartScaleMul) * easeOut);
    if (waveRadius < k3DChargeRingMinDrawScale) {
        return;
    }

    Vector4 waveColor = isBoss ? kSpawnWaveBossColor : (isHeavy ? kSpawnWaveHeavyColor : kSpawnWaveNormalColor);
    waveColor.w *= (invP * invP);

    const Vector3 enemyPos = owner_->GetPosition();
    spawnWaveRing_->SetPosition({ enemyPos.x, kSpawnWaveGroundY, enemyPos.z });
    spawnWaveRing_->SetRotate({ kHalfPi, kZero, kZero });
    spawnWaveRing_->SetScale({ waveRadius, waveRadius, kOne });
    spawnWaveRing_->SetColor(waveColor);
    spawnWaveRing_->Update();
    spawnWaveRing_->Draw(kWhiteTextureName, "", kAlphaPsoName);
}

void EnemyHudVisualScript::DrawChargeRings() {
    auto aiState = enemyAI_->GetAiState();
    bool isAttacking = (aiState == EnemyAIScript::AiState::AttackCharge ||
                        aiState == EnemyAIScript::AiState::PounceStrike);
    if (!isAttacking) return;

    EnsureChargeRingVisuals();

    float progress = enemyAI_->GetOverallAttackProgress();
    bool isImminent = enemyAI_->IsAttackImminent();
    float imminentRatio = enemyAI_->GetAttackImminentRatio();

    Vector3 ownerScale = owner_->GetScale();
    float maxOwnerScale = (std::max)(
        (std::max)(std::abs(ownerScale.x), std::abs(ownerScale.y)),
        (std::max)(std::abs(ownerScale.z), EnemyHealthScript::kEnemyBaseScale));

    float frameScale = maxOwnerScale * k3DChargeFrameScaleMultiplier;
    if (isImminent) {
        frameScale *= (kOne + std::sin(imminentRatio * kPi) * k3DImminentPulseAmp);
    }
    float fillRatio = k3DChargeFillStartRatio + (k3DChargeFillEndRatio - k3DChargeFillStartRatio) * progress;
    float fillScale = (std::max)(k3DChargeRingMinDrawScale, frameScale * fillRatio);

    Vector4 fillColor = k3DChargeRingWarmColor;
    if (isImminent || progress >= kCriticalProgressThreshold) {
        bool blink = (static_cast<int>(progress * k3DBlinkSpeedMul) % kBlinkModulo) == 0;
        fillColor = blink ? k3DChargeRingBlinkColor : k3DChargeRingColor;
    } else if (progress >= kMidChargeProgressThreshold) {
        fillColor = k3DChargeRingOrangeColor;
    }

    Vector3 enemyPos = owner_->GetPosition();

    // 3D 足元地面チャージリング（敵胴体周囲は 2D 時計回りゲージおよびクロス閃光へ統一）
    if (groundChargeRing_ && fillScale >= k3DChargeRingMinDrawScale) {
        Vector4 groundColor = { fillColor.x, fillColor.y, fillColor.z, fillColor.w * k3DGroundRingAlphaRatio };
        groundChargeRing_->SetPosition({ enemyPos.x, k3DChargeRingGroundY, enemyPos.z });
        groundChargeRing_->SetRotate({ kHalfPi, kZero, kZero });
        groundChargeRing_->SetScale({ fillScale, fillScale, kOne });
        groundChargeRing_->SetColor(groundColor);
        groundChargeRing_->Update();
        groundChargeRing_->Draw(kWhiteTextureName, "", kAlphaPsoName);
    }
}

void EnemyHudVisualScript::DrawTargetSight() {
    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    EnsureTargetSightVisuals();

    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);

    bool isBoss = (healthScript_ && healthScript_->IsBoss());
    bool isHeavy = (healthScript_ && healthScript_->IsHeavy());
    bool isFast = (healthScript_ && healthScript_->IsFast());
    bool isShooter = (healthScript_ && healthScript_->IsShooter());
    bool isBomber = (healthScript_ && healthScript_->IsBomber());
    Vector3 enemyPos = owner_->GetPosition();
    float centerYOffset = isBoss ? kBossTargetCenterYOffset : kNormalTargetCenterYOffset;
    Vector3 targetWorldPos = { enemyPos.x, enemyPos.y + centerYOffset, enemyPos.z };

    Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    float w = targetWorldPos.x * viewProj.m[0][3] + targetWorldPos.y * viewProj.m[1][3] +
              targetWorldPos.z * viewProj.m[2][3] + viewProj.m[3][3];
    if (w <= kNearClipW) {
        offscreenFrames_++;
        if (offscreenFrames_ >= kReLockOffscreenFrames) {
            lockOnIntroStarted_ = false;
        }
        return;
    }

    float invW = kOne / w;
    float ndcX = (
        targetWorldPos.x * viewProj.m[0][0] + targetWorldPos.y * viewProj.m[1][0] +
        targetWorldPos.z * viewProj.m[2][0] + viewProj.m[3][0]) * invW;
    float ndcY = (
        targetWorldPos.x * viewProj.m[0][1] + targetWorldPos.y * viewProj.m[1][1] +
        targetWorldPos.z * viewProj.m[2][1] + viewProj.m[3][1]) * invW;

    float screenX = (ndcX * kHalf + kHalf) * kScreenWidth;
    float screenY = (-ndcY * kHalf + kHalf) * kScreenHeight;

    if (screenX < -kScreenCullMargin || screenX > kScreenWidth + kScreenCullMargin ||
        screenY < -kScreenCullMargin || screenY > kScreenHeight + kScreenCullMargin) {
        offscreenFrames_++;
        if (offscreenFrames_ >= kReLockOffscreenFrames) {
            lockOnIntroStarted_ = false;
        }
        return;
    }

    // トランスフォーマーアーケード風 ロックオン捕捉演出タイマー進行
    offscreenFrames_ = 0;
    if (!lockOnIntroStarted_) {
        lockOnIntroStarted_ = true;
        lockOnIntroFrame_ = 0;
    } else if (lockOnIntroFrame_ < kLockOnIntroDurationFrames) {
        lockOnIntroFrame_++;
    }

    const float introT = std::clamp(
        static_cast<float>(lockOnIntroFrame_) / static_cast<float>(kLockOnIntroDurationFrames),
        kZero, kOne);
    const bool isIntroActive = (lockOnIntroFrame_ < kLockOnIntroDurationFrames);

    // 収束（Snap-In）・HPバー展開・確定フラッシュの3フェーズ曲線
    const float snapT = std::clamp(introT / kLockOnSnapEndRatio, kZero, kOne);
    const float snapInv = kOne - snapT;
    const float snapEase = kOne - (snapInv * snapInv * snapInv);

    const float hpRevealT = std::clamp(
        (introT - kHpRevealStartRatio) / (kHpRevealEndRatio - kHpRevealStartRatio),
        kZero, kOne);

    float lockOnFlashPulse = kZero;
    if (isIntroActive && introT >= kLockOnFlashStartRatio) {
        const float flashLocalT = std::clamp(
            (introT - kLockOnFlashStartRatio) / (kOne - kLockOnFlashStartRatio),
            kZero, kOne);
        lockOnFlashPulse = std::sin(flashLocalT * kPi);
    }

    auto aiState = enemyAI_->GetAiState();
    float baseRadius = isBoss ? kBossTargetRadius
        : (isHeavy ? kHeavyTargetRadius
            : (isBomber ? kBomberTargetRadius
                : (isFast ? kFastTargetRadius : kNormalTargetRadius)));
    if (aiState == EnemyAIScript::AiState::AttackCharge) {
        baseRadius += std::sin(markerPulseTimer_ * kChargeShakeFreqMul) * kChargeShakeRadiusAmp;
    } else if (aiState == EnemyAIScript::AiState::PounceStrike) {
        baseRadius *= EnemyAIScript::kAirborneBaseScaleMultiplier;
    }

    // 1. 下地ベースリング＆動的円形HPバー
    const float ringRadiusScale = kOne + (kLockOnStartRadiusScale - kOne) * (kOne - snapEase) * kHalf;
    const float drawBaseRadius = baseRadius * ringRadiusScale;
    const float barRadialHeight = isBoss ? kBossHpBarRadialHeight : (isHeavy ? kHeavyHpBarRadialHeight : kNormalHpBarRadialHeight);
    const float halfBarRadialH = barRadialHeight * kHalf;
    DrawTargetSightHpRing(screenX, screenY, drawBaseRadius, halfBarRadialH, isBoss, isIntroActive, hpRevealT, lockOnFlashPulse);

    // 2. 攻撃状態に応じたクロスヘア＆チャージ色の決定
    const bool isAttackingSequence = (aiState == EnemyAIScript::AiState::AttackCharge ||
                                      aiState == EnemyAIScript::AiState::PounceStrike);
    const float attackProgress = enemyAI_->GetOverallAttackProgress();
    const bool isAttackImminent = enemyAI_->IsAttackImminent();
    const float imminentRatio = enemyAI_->GetAttackImminentRatio();

    Vector4 crossColor = isBoss ? kCrosshairBossColor
        : (isHeavy ? kCrosshairHeavyColor
            : (isBomber ? kCrosshairBomberColor
                : (isFast ? kCrosshairFastColor
                    : (isShooter ? kCrosshairShooterColor : kCrosshairNormalColor))));
    Vector4 chargeColor = kMarkerYellowColor;
    if (aiState == EnemyAIScript::AiState::Stun) {
        crossColor = kCrosshairStunnedColor;
    } else if (isAttackingSequence) {
        if (isAttackImminent || attackProgress >= kCriticalProgressThreshold) {
            bool blink = (static_cast<int>(markerPulseTimer_ * kImminentBlinkFreqMul) % kBlinkModulo) == 0;
            chargeColor = blink ? kMarkerWhiteFlash : kMarkerRedColor;
            crossColor = chargeColor;
        } else if (attackProgress >= kMidChargeProgressThreshold) {
            chargeColor = kMarkerOrangeColor;
            crossColor = kMarkerOrangeColor;
        } else {
            chargeColor = kMarkerYellowColor;
            crossColor = kMarkerYellowColor;
        }
    }

    // 3. 四隅L字ロックオンブラケット＆確定フラッシュリング
    DrawTargetSightLockOnBrackets(
        screenX, screenY, baseRadius, halfBarRadialH,
        isIntroActive, isAttackingSequence, introT, snapEase, lockOnFlashPulse, crossColor);

    // 4. 照準中心ドット＆4方向クロスヘア
    DrawTargetSightCrosshair(
        screenX, screenY, baseRadius, isAttackingSequence, isAttackImminent, imminentRatio, crossColor);

    // 5. 攻撃チャージ時計回り一周ゲージ＆発射直前クロス閃光
    if (isAttackingSequence) {
        DrawTargetSightChargeAndFlash(
            screenX, screenY, baseRadius + kChargeGaugeRadiusOffset,
            attackProgress, isAttackImminent, imminentRatio, chargeColor);
    }
}

void EnemyHudVisualScript::DrawTargetSightHpRing(
    float screenX,
    float screenY,
    float drawBaseRadius,
    float halfBarRadialH,
    bool isBoss,
    bool isIntroActive,
    float hpRevealT,
    float lockOnFlashPulse
) {
    float outerBaseR = drawBaseRadius + halfBarRadialH + kBaseRingOuterPad;
    float innerBaseR = (std::max)(kMinRingRadius, drawBaseRadius - halfBarRadialH - kBaseRingOuterPad);
    Vector4 baseRingColor = kTargetBaseRingColor;
    if (lockOnFlashPulse > kZero) {
        baseRingColor = {
            kTargetBaseRingColor.x + (kMarkerWhiteFlash.x - kTargetBaseRingColor.x) * lockOnFlashPulse,
            kTargetBaseRingColor.y + (kMarkerWhiteFlash.y - kTargetBaseRingColor.y) * lockOnFlashPulse,
            kTargetBaseRingColor.z + (kMarkerWhiteFlash.z - kTargetBaseRingColor.z) * lockOnFlashPulse,
            kTargetBaseRingColor.w + (kLockOnBaseRingFlashAlpha - kTargetBaseRingColor.w) * lockOnFlashPulse
        };
    }
    targetBaseRing_->SetRadii(outerBaseR, innerBaseR);
    targetBaseRing_->GetMaterialData()->color = baseRingColor;
    targetBaseRing_->SetPosition({ screenX - outerBaseR, screenY - outerBaseR, kZero });
    targetBaseRing_->Update();
    targetBaseRing_->Draw(kWhiteTextureName, true);

    float hpRatio = healthScript_ ? healthScript_->GetHpRatio() : kZero;
    int rawMaxHp = healthScript_ ? (std::max)(kMinHpSegmentCount, healthScript_->GetMaxHp()) : kDefaultHpSegmentCount;
    int rawCurHp = healthScript_ ? std::clamp(healthScript_->GetHp(), 0, rawMaxHp) : 0;
    int segmentCount = std::clamp(rawMaxHp, kMinHpSegmentCount, kMaxHpSegmentCount);
    int litSegmentCount = (rawMaxHp <= kMaxHpSegmentCount)
        ? rawCurHp
        : static_cast<int>(std::ceil(hpRatio * static_cast<float>(segmentCount)));

    EnsureHpSegmentPool(segmentCount);

    Vector4 activeHpColor = (hpRatio > kYellowHpRatioThreshold) ? kHpSegmentGreenColor :
                            ((hpRatio > kRedHpRatioThreshold) ? kHpSegmentYellowColor : kHpSegmentRedColor);
    if (isBoss) {
        activeHpColor = kBossHpSegmentColor;
    }
    if (healthScript_ && healthScript_->IsHitFlashing()) {
        activeHpColor = kMarkerWhiteFlash;
    } else if (lockOnFlashPulse > kZero) {
        const float blend = lockOnFlashPulse * kLockOnHpFlashBlend;
        activeHpColor = {
            activeHpColor.x + (kMarkerWhiteFlash.x - activeHpColor.x) * blend,
            activeHpColor.y + (kMarkerWhiteFlash.y - activeHpColor.y) * blend,
            activeHpColor.z + (kMarkerWhiteFlash.z - activeHpColor.z) * blend,
            kOne
        };
    }

    const int visibleSegmentCount = isIntroActive
        ? static_cast<int>(std::ceil(static_cast<float>(segmentCount) * hpRevealT))
        : segmentCount;
    const bool isSweepingHp = (isIntroActive && visibleSegmentCount > 0 && visibleSegmentCount < segmentCount);

    const float segmentAngle = kTwoPi / static_cast<float>(segmentCount);
    const float circumference = kTwoPi * drawBaseRadius;
    const float arcPitch = circumference / static_cast<float>(segmentCount);
    const float baseBarWidth = std::clamp(arcPitch * kHpBarFillRatio, kMinHpBarWidth, kMaxHpBarWidth);
    const float boostedBarWidth = baseBarWidth * (kOne + (kLockOnHpThickBoost - kOne) * lockOnFlashPulse);
    const float barInnerR = (std::max)(kMinRingRadius, drawBaseRadius - halfBarRadialH);
    const float barOuterR = drawBaseRadius + halfBarRadialH;
    constexpr float kStartAngle = -kPi * kHalf;

    for (int i = 0; i < visibleSegmentCount; ++i) {
        const float angle = kStartAngle + (static_cast<float>(i) + kHalf) * segmentAngle;
        const float cosA = std::cos(angle);
        const float sinA = std::sin(angle);

        const bool isSweepLead = (isSweepingHp && i >= visibleSegmentCount - kBlinkModulo);
        const float segWidth = isSweepLead ? (baseBarWidth * kLockOnLeadSegThickBoost) : boostedBarWidth;
        const Vector4 segColor = isSweepLead
            ? kMarkerWhiteFlash
            : ((i < litSegmentCount) ? activeHpColor : kHpSegmentEmptyColor);

        Vector2 p0 = { screenX + cosA * barInnerR, screenY + sinA * barInnerR };
        Vector2 p1 = { screenX + cosA * barOuterR, screenY + sinA * barOuterR };

        auto& seg = hpSegments_[static_cast<size_t>(i)];
        seg->SetPoints(p0, p1);
        seg->SetThickness(segWidth);
        seg->GetMaterialData()->color = segColor;
        seg->Update();
        seg->Draw(kWhiteTextureName, true);
    }
}

void EnemyHudVisualScript::DrawTargetSightLockOnBrackets(
    float screenX,
    float screenY,
    float baseRadius,
    float halfBarRadialH,
    bool isIntroActive,
    bool isAttackingSequence,
    float introT,
    float snapEase,
    float lockOnFlashPulse,
    const Vector4& crossColor
) {
    const float restBracketR = baseRadius + halfBarRadialH + kLockOnBracketRestOffset;
    const float bracketR = restBracketR * (kLockOnStartRadiusScale + (kOne - kLockOnStartRadiusScale) * snapEase);
    const float rotOffset = kLockOnStartRotationRad * (kOne - snapEase);
    const float armLen = baseRadius * kLockOnBracketArmRatio * (kOne + (kOne - snapEase) * kHalf);
    const float bracketThickDelta = kLockOnBracketIntroThickness - kLockOnBracketBaseThickness;
    const float bracketThick = isIntroActive
        ? (kLockOnBracketBaseThickness + bracketThickDelta * (kOne - snapEase + lockOnFlashPulse))
        : kLockOnBracketBaseThickness;

    Vector4 bracketColor = crossColor;
    if (lockOnFlashPulse > kZero) {
        bracketColor = kMarkerWhiteFlash;
    } else if (isIntroActive) {
        bracketColor = kLockOnBracketIntroColor;
    } else if (!isAttackingSequence) {
        bracketColor.w *= kLockOnBracketRestAlphaMul;
    }

    const float cornerAngles[kCornerCount] = {
        -kPi * kHalf * kHalf,
         kPi * kHalf * kHalf,
         kPi - kPi * kHalf * kHalf,
        -kPi + kPi * kHalf * kHalf
    };

    for (int c = 0; c < kCornerCount; ++c) {
        const float ca = cornerAngles[c] + rotOffset;
        const float cosC = std::cos(ca);
        const float sinC = std::sin(ca);
        const Vector2 cornerPt = { screenX + cosC * bracketR, screenY + sinC * bracketR };

        const float dir1Angle = ca + kPi - kLockOnStartRotationRad;
        const float dir2Angle = ca + kPi + kLockOnStartRotationRad;
        const Vector2 end1 = { cornerPt.x + std::cos(dir1Angle) * armLen, cornerPt.y + std::sin(dir1Angle) * armLen };
        const Vector2 end2 = { cornerPt.x + std::cos(dir2Angle) * armLen, cornerPt.y + std::sin(dir2Angle) * armLen };

        const int lineIdx0 = c * kLinesPerCorner;
        const int lineIdx1 = lineIdx0 + 1;

        lockOnBrackets_[lineIdx0]->SetPoints(cornerPt, end1);
        lockOnBrackets_[lineIdx0]->SetThickness(bracketThick);
        lockOnBrackets_[lineIdx0]->GetMaterialData()->color = bracketColor;
        lockOnBrackets_[lineIdx0]->Update();
        lockOnBrackets_[lineIdx0]->Draw(kWhiteTextureName, true);

        lockOnBrackets_[lineIdx1]->SetPoints(cornerPt, end2);
        lockOnBrackets_[lineIdx1]->SetThickness(bracketThick);
        lockOnBrackets_[lineIdx1]->GetMaterialData()->color = bracketColor;
        lockOnBrackets_[lineIdx1]->Update();
        lockOnBrackets_[lineIdx1]->Draw(kWhiteTextureName, true);
    }

    if (isIntroActive && introT >= kLockOnFlashStartRatio && lockOnPulseRing_) {
        const float pulseLocalT = std::clamp(
            (introT - kLockOnFlashStartRatio) / (kOne - kLockOnFlashStartRatio),
            kZero, kOne);
        const float pulseOuterR = baseRadius * (kOne + (kLockOnPulseMaxScale - kOne) * pulseLocalT);
        const float pulseInnerR = (std::max)(kMinRingRadius, pulseOuterR - kLockOnPulseRingThickness);
        Vector4 pulseColor = kLockOnPulseRingColor;
        pulseColor.w *= (kOne - pulseLocalT);
        lockOnPulseRing_->SetRadii(pulseOuterR, pulseInnerR);
        lockOnPulseRing_->GetMaterialData()->color = pulseColor;
        lockOnPulseRing_->SetPosition({ screenX - pulseOuterR, screenY - pulseOuterR, kZero });
        lockOnPulseRing_->Update();
        lockOnPulseRing_->Draw(kWhiteTextureName, true);
    }
}

void EnemyHudVisualScript::DrawTargetSightCrosshair(
    float screenX,
    float screenY,
    float baseRadius,
    bool isAttackingSequence,
    bool isAttackImminent,
    float imminentRatio,
    const Vector4& crossColor
) {
    float centerDotR = isAttackImminent
        ? (kCenterDotRadius * (kOne + (kImminentCoreDotScale - kOne) * std::sin(imminentRatio * kPi)))
        : kCenterDotRadius;
    targetCenterDot_->SetRadius(centerDotR);
    targetCenterDot_->GetMaterialData()->color = isAttackImminent ? kImminentFlashCoreColor : crossColor;
    targetCenterDot_->SetPosition({ screenX - centerDotR, screenY - centerDotR, kZero });
    targetCenterDot_->Update();
    targetCenterDot_->Draw(kWhiteTextureName, true);

    float chargeRadius = baseRadius + kChargeGaugeRadiusOffset;
    float crossGap = (isAttackingSequence ? chargeRadius : baseRadius) + kCenterCrosshairGap;
    float crossLen = kCenterCrosshairSize;

    targetCrossLines_[0]->SetPoints({ screenX, screenY - crossGap }, { screenX, screenY - crossGap - crossLen });
    targetCrossLines_[1]->SetPoints({ screenX, screenY + crossGap }, { screenX, screenY + crossGap + crossLen });
    targetCrossLines_[2]->SetPoints({ screenX - crossGap, screenY }, { screenX - crossGap - crossLen, screenY });
    targetCrossLines_[3]->SetPoints({ screenX + crossGap, screenY }, { screenX + crossGap + crossLen, screenY });
    for (int i = 0; i < kCrosshairLineCount; ++i) {
        targetCrossLines_[i]->GetMaterialData()->color = crossColor;
        targetCrossLines_[i]->Update();
        targetCrossLines_[i]->Draw(kWhiteTextureName, true);
    }
}

void EnemyHudVisualScript::DrawTargetSightChargeAndFlash(
    float screenX,
    float screenY,
    float chargeRadius,
    float attackProgress,
    bool isAttackImminent,
    float imminentRatio,
    const Vector4& chargeColor
) {
    float trackOuterR = chargeRadius + kChargeGaugeTrackThickness * kHalf;
    float trackInnerR = (std::max)(kMinRingRadius, chargeRadius - kChargeGaugeTrackThickness * kHalf);
    chargeGaugeTrackRing_->SetRadii(trackOuterR, trackInnerR);
    chargeGaugeTrackRing_->GetMaterialData()->color = kChargeTrackRingColor;
    chargeGaugeTrackRing_->SetPosition({ screenX - trackOuterR, screenY - trackOuterR, kZero });
    chargeGaugeTrackRing_->Update();
    chargeGaugeTrackRing_->Draw(kWhiteTextureName, true);

    constexpr float kStartAngle = -kPi * kHalf;
    constexpr float kChargeSegAngle = kTwoPi / static_cast<float>(kChargeGaugeSegmentCount);
    constexpr float kChargeHalfGap = (kChargeSegAngle * kChargeGaugeSegmentGapRatio) * kHalf;

    for (int i = 0; i < kChargeGaugeSegmentCount; ++i) {
        float segStartFrac = static_cast<float>(i) / static_cast<float>(kChargeGaugeSegmentCount);
        float segEndFrac = static_cast<float>(i + 1) / static_cast<float>(kChargeGaugeSegmentCount);
        if (attackProgress <= segStartFrac) {
            continue;
        }

        float segFill = std::clamp(
            (attackProgress - segStartFrac) / (segEndFrac - segStartFrac),
            kZero, kOne);
        if (segFill <= kChargeFillSegmentMinSpan) {
            continue;
        }

        float segA0 = kStartAngle + (static_cast<float>(i) * kChargeSegAngle) + kChargeHalfGap;
        float segFullA1 = kStartAngle + (static_cast<float>(i + 1) * kChargeSegAngle) - kChargeHalfGap;
        float segA1 = segA0 + (segFullA1 - segA0) * segFill;

        Vector2 cp0 = { screenX + std::cos(segA0) * chargeRadius, screenY + std::sin(segA0) * chargeRadius };
        Vector2 cp1 = { screenX + std::cos(segA1) * chargeRadius, screenY + std::sin(segA1) * chargeRadius };

        chargeGaugeSegments_[i]->SetPoints(cp0, cp1);
        chargeGaugeSegments_[i]->SetThickness(kChargeGaugeThickness);
        chargeGaugeSegments_[i]->GetMaterialData()->color = chargeColor;
        chargeGaugeSegments_[i]->Update();
        chargeGaugeSegments_[i]->Draw(kWhiteTextureName, true);
    }

    if (isAttackImminent) {
        float flareEnvelope = std::sin(imminentRatio * kPi);
        float flareScale = kImminentFlareMinScale + kImminentFlarePeakBoost * flareEnvelope;
        float primaryHalfLen = kImminentFlashPrimaryLength * flareScale;
        float diagHalfLen = kImminentFlashDiagonalLength * flareScale * kImminentDiagonalAngleCos;

        bool flashPeak = (static_cast<int>(markerPulseTimer_ * kImminentBlinkFreqMul) % kBlinkModulo) == 0;
        Vector4 primaryFlashColor = flashPeak ? kImminentFlashCoreColor : kImminentFlashSubColor;
        Vector4 diagFlashColor = flashPeak ? kImminentFlashSubColor : kImminentFlashCoreColor;

        imminentFlashLines_[0]->SetPoints({ screenX - primaryHalfLen, screenY }, { screenX + primaryHalfLen, screenY });
        imminentFlashLines_[1]->SetPoints({ screenX, screenY - primaryHalfLen }, { screenX, screenY + primaryHalfLen });
        imminentFlashLines_[2]->SetPoints(
            { screenX - diagHalfLen, screenY - diagHalfLen },
            { screenX + diagHalfLen, screenY + diagHalfLen });
        imminentFlashLines_[3]->SetPoints(
            { screenX - diagHalfLen, screenY + diagHalfLen },
            { screenX + diagHalfLen, screenY - diagHalfLen });

        for (int i = 0; i < kImminentFlashLineCount; ++i) {
            bool isPrimary = (i < kBlinkModulo);
            const float flashThickness = isPrimary
                ? kImminentFlashThickness
                : (kImminentFlashThickness * kImminentDiagonalThickRatio);
            imminentFlashLines_[i]->SetThickness(flashThickness);
            imminentFlashLines_[i]->GetMaterialData()->color = isPrimary ? primaryFlashColor : diagFlashColor;
            imminentFlashLines_[i]->Update();
            imminentFlashLines_[i]->Draw(kWhiteTextureName, true);
        }
    }
}

void EnemyHudVisualScript::DrawThreatIndicator() {
    if (!enemyAI_->GetTargetObject()) return;

    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    EnsureTargetSightVisuals();

    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);
    float centerX = kScreenWidth * kHalf;
    float centerY = kScreenHeight * kHalf;

    Vector3 enemyPos = owner_->GetPosition();
    Vector3 cameraPos = camera->GetPosition();
    const Matrix4x4& vm = camera->GetViewMatrix();

    Vector3 toEnemy = { enemyPos.x - cameraPos.x, enemyPos.y - cameraPos.y, enemyPos.z - cameraPos.z };
    float enemyDist = std::sqrt(toEnemy.x * toEnemy.x + toEnemy.y * toEnemy.y + toEnemy.z * toEnemy.z);

    float viewX = toEnemy.x * vm.m[0][0] + toEnemy.y * vm.m[1][0] + toEnemy.z * vm.m[2][0];
    float viewZ = toEnemy.x * vm.m[0][2] + toEnemy.y * vm.m[1][2] + toEnemy.z * vm.m[2][2];
    float screenAngle = std::atan2(viewX, viewZ);

    auto aiState = enemyAI_->GetAiState();
    constexpr Vector4 kTickBaseColor = { kTickBaseRgb.x, kTickBaseRgb.y, kTickBaseRgb.z, kRadialTickAlpha };

    // 1. 画面中央の放射状目盛りサークル
    for (int i = 0; i < kRadialTickCount; ++i) {
        float tickAngle = (kTwoPi / static_cast<float>(kRadialTickCount)) * static_cast<float>(i);
        float tickDirX = std::sin(tickAngle);
        float tickDirY = -std::cos(tickAngle);

        float rIn = kThreatBaseRadius - kRadialTickInnerLen;
        float rOut = kThreatBaseRadius + kRadialTickOuterLen;
        Vector4 tickColor = kTickBaseColor;
        float tickThickness = kTickBaseThickness;

        if (aiState == EnemyAIScript::AiState::Aiming && enemyDist <= kSoundPerceptionRange) {
            float angleDiff = std::atan2(std::sin(tickAngle - screenAngle), std::cos(tickAngle - screenAngle));
            float absDiff = std::abs(angleDiff);

            if (absDiff < kSoundAngleRange) {
                float proximity = kOne - (absDiff / kSoundAngleRange);
                float distWeight = kOne - std::clamp(enemyDist / kSoundPerceptionRange, kZero, kOne);
                float wavePulse = std::abs(std::sin(markerPulseTimer_ * kSoundWaveFreqMul + tickAngle * kSoundWaveAngleMul));
                float extraLen = (kRadialTickPulseScale * proximity * distWeight) * (kSoundWaveBaseRatio + kSoundWaveAmpRatio * wavePulse);

                rOut += extraLen;
                tickThickness = kTickBaseThickness + kTickProximityThickBonus * proximity;
                const float tickAlpha = kRadialTickAlpha + kTickProximityAlphaBonus * proximity * distWeight;
                tickColor = { kSoundWaveRgb.x, kSoundWaveRgb.y, kSoundWaveRgb.z, tickAlpha };
            }
        }

        Vector2 p0 = { centerX + tickDirX * rIn, centerY + tickDirY * rIn };
        Vector2 p1 = { centerX + tickDirX * rOut, centerY + tickDirY * rOut };

        radialTicks_[i]->SetPoints(p0, p1);
        radialTicks_[i]->SetThickness(tickThickness);
        radialTicks_[i]->GetMaterialData()->color = tickColor;
        radialTicks_[i]->Update();
        radialTicks_[i]->Draw(kWhiteTextureName, true);
    }

    // 2. 攻撃チャージ中・空中切り込み中の赤い警告アーク＆矢印、および新出現敵の1.2秒強調パルス誘導
    const bool isAttackWarning = (aiState == EnemyAIScript::AiState::AttackCharge || aiState == EnemyAIScript::AiState::PounceStrike);
    const bool isNewSpawnAlert = (!isAttackWarning && healthScript_ != nullptr && healthScript_->IsNewlySpawnedAlertActive());

    if (isAttackWarning || isNewSpawnAlert) {
        float dirX = std::sin(screenAngle);
        float dirY = -std::cos(screenAngle);

        Vector4 rayColor = kMarkerRedColor;
        float arrowLen = kThreatRayLength;
        if (isAttackWarning) {
            bool blink = (static_cast<int>(markerPulseTimer_ * k2DBlinkSpeedMul) % kBlinkModulo) == 0;
            rayColor = blink ? kMarkerRedColor : kMarkerWhiteFlash;
            if (aiState == EnemyAIScript::AiState::PounceStrike) {
                rayColor = kMarkerRedColor;
            }
        } else {
            const bool isHighThreat = (healthScript_->IsHeavy() || healthScript_->IsBoss() || healthScript_->IsBomber());
            const bool blink = (static_cast<int>(markerPulseTimer_ * kSpawnAlertBlinkFreqMul) % kBlinkModulo) == 0;
            const Vector4 baseAlertColor = isHighThreat ? kSpawnAlertArrowHeavyColor : kSpawnAlertArrowNormalColor;
            rayColor = blink ? kMarkerWhiteFlash : baseAlertColor;
            arrowLen = kThreatRayLength * kSpawnAlertArrowLengthRatio;
        }

        float halfSpan = kThreatArcSpanRad * kHalf;
        float stepAngle = kThreatArcSpanRad / static_cast<float>(kThreatArcSegmentCount);
        for (int i = 0; i < kThreatArcSegmentCount; ++i) {
            float a0 = screenAngle - halfSpan + stepAngle * static_cast<float>(i);
            float a1 = a0 + stepAngle;
            Vector2 arcP0 = { centerX + std::sin(a0) * kThreatBaseRadius, centerY - std::cos(a0) * kThreatBaseRadius };
            Vector2 arcP1 = { centerX + std::sin(a1) * kThreatBaseRadius, centerY - std::cos(a1) * kThreatBaseRadius };
            threatArcBars_[i]->SetPoints(arcP0, arcP1);
            threatArcBars_[i]->SetThickness(kThreatArcThickness);
            threatArcBars_[i]->GetMaterialData()->color = rayColor;
            threatArcBars_[i]->Update();
            threatArcBars_[i]->Draw(kWhiteTextureName, true);
        }

        float r0 = kThreatBaseRadius + kThreatRayInnerGap;
        float r1 = r0 + arrowLen;
        Vector2 p0 = { centerX + dirX * r0, centerY + dirY * r0 };
        Vector2 p1 = { centerX + dirX * r1, centerY + dirY * r1 };

        threatRay_->SetPoints(p0, p1);
        threatRay_->SetThickness(kThreatRayThickness);
        threatRay_->GetMaterialData()->color = rayColor;
        threatRay_->Update();
        threatRay_->Draw(kWhiteTextureName, true);

        float leftAngle = screenAngle + kThreatArrowWingAngle;
        float rightAngle = screenAngle - kThreatArrowWingAngle;
        Vector2 wingLeft = { p1.x + std::sin(leftAngle) * kThreatArrowWingLength, p1.y - std::cos(leftAngle) * kThreatArrowWingLength };
        Vector2 wingRight = { p1.x + std::sin(rightAngle) * kThreatArrowWingLength, p1.y - std::cos(rightAngle) * kThreatArrowWingLength };

        float wingThickness = kThreatRayThickness * kThreatWingThickRatio;
        threatArrowWings_[0]->SetPoints(p1, wingLeft);
        threatArrowWings_[1]->SetPoints(p1, wingRight);
        for (int i = 0; i < kThreatArrowWingCount; ++i) {
            threatArrowWings_[i]->SetThickness(wingThickness);
            threatArrowWings_[i]->GetMaterialData()->color = rayColor;
            threatArrowWings_[i]->Update();
            threatArrowWings_[i]->Draw(kWhiteTextureName, true);
        }
    }
}

void EnemyHudVisualScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.72f, 0.25f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【敵HUD・3D予兆ビジュアル】");
    ImGui::Separator();
    ImGui::Checkbox("3D足元チャージリング表示##EnemyHudChargeRings", &showChargeRings_);
    ImGui::Checkbox("2Dターゲットサイト表示##EnemyHudTargetSight", &showTargetSight_);
    ImGui::Checkbox("2D脅威レーダー表示##EnemyHudThreat", &showThreatIndicator_);
#endif
}
