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
    constexpr float kPi = 3.1415926535f;
    constexpr float kHalfPi = 1.5707963f;
    constexpr float kTwoPi = 6.283185307f;
    constexpr int kUnlitLightingMode = 0;

    constexpr float kNearClipW = 0.05f;
    constexpr float kScreenCullMargin = 80.0f;
    constexpr float kMarkerPulseStep = 0.08f;
    constexpr float kChargeShakeFreqMul = 2.0f;
    constexpr float kChargeShakeRadiusAmp = 1.5f;
    constexpr float kBaseRingOuterPad = 1.0f;
    constexpr float kMinRingRadius = 1.0f;
    constexpr float kTimingRingThickMul = 1.2f;

    // 進行度＆HPカラー閾値
    constexpr float kYellowHpRatioThreshold = 0.5f;
    constexpr float kRedHpRatioThreshold = 0.2f;
    constexpr float kCriticalProgressThreshold = 0.85f;
    constexpr float kWarningProgressThreshold = 0.40f;
    constexpr float k3DBlinkSpeedMul = 50.0f;
    constexpr float k2DBlinkSpeedMul = 6.0f;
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

    // 3D攻撃予兆リングカラー
    constexpr Vector4 k3DChargeRingColor = { 1.0f, 0.15f, 0.15f, 0.48f };
    constexpr Vector4 k3DChargeRingBlinkColor = { 1.0f, 0.95f, 0.95f, 0.72f };

    // 2Dターゲットサイト＆HPゲージカラー
    constexpr Vector4 kHpSegmentEmptyColor = { 35.0f / 255.0f, 40.0f / 255.0f, 50.0f / 255.0f, 0.45f };
    constexpr Vector4 kHpSegmentGreenColor = { 40.0f / 255.0f, 240.0f / 255.0f, 100.0f / 255.0f, 0.95f };
    constexpr Vector4 kHpSegmentYellowColor = { 255.0f / 255.0f, 210.0f / 255.0f, 25.0f / 255.0f, 0.95f };
    constexpr Vector4 kHpSegmentRedColor = { 255.0f / 255.0f, 45.0f / 255.0f, 45.0f / 255.0f, 0.95f };
    constexpr Vector4 kBossHpSegmentColor = { 245.0f / 255.0f, 55.0f / 255.0f, 245.0f / 255.0f, 0.95f };
    constexpr Vector4 kTargetBaseRingColor = { 25.0f / 255.0f, 30.0f / 255.0f, 40.0f / 255.0f, 0.40f };
    constexpr Vector4 kCrosshairNormalColor = { 180.0f / 255.0f, 220.0f / 255.0f, 255.0f / 255.0f, 0.75f };
    constexpr Vector4 kCrosshairBossColor = { 255.0f / 255.0f, 215.0f / 255.0f, 80.0f / 255.0f, 0.85f };

    // 攻撃警告＆音波カラー
    constexpr Vector4 kMarkerYellowColor = { 255.0f / 255.0f, 200.0f / 255.0f, 30.0f / 255.0f, 0.95f };
    constexpr Vector4 kMarkerRedColor = { 255.0f / 255.0f, 40.0f / 255.0f, 30.0f / 255.0f, 1.0f };
    constexpr Vector4 kMarkerWhiteFlash = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kTickBaseRgb = { 0.80f, 0.90f, 1.0f, 1.0f };
    constexpr Vector4 kSoundWaveRgb = { 0.35f, 0.85f, 1.0f, 1.0f };

    constexpr const char* kWhiteTextureName = "white";
    constexpr const char* kAlphaPsoName = "Object3D_Alpha";
}

EnemyHudVisualScript::EnemyHudVisualScript()
    : ScriptComponent("EnemyHudVisualScript") {
}

EnemyHudVisualScript::~EnemyHudVisualScript() {
    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }
}

void EnemyHudVisualScript::Awake() {
    markerPulseTimer_ = kZero;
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

    for (int i = 0; i < kHpSegmentCount; ++i) {
        hpSegments_[i] = std::make_unique<Line2DObject>();
        hpSegments_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(hpSegments_[i].get());
    }

    attackTimingRing_ = std::make_unique<Ring2DObject>();
    attackTimingRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(attackTimingRing_.get());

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

void EnemyHudVisualScript::EnsureChargeRingVisuals() {
    if (!groundChargeRing_) {
        groundChargeRing_ = std::make_unique<FlatRingObject>(
            k3DChargeRingDivide, k3DChargeRingBaseOuterRadius, k3DChargeRingBaseInnerRadius);
        groundChargeRing_->SetAutoRegisterHierarchy(false);
        groundChargeRing_->Initialize(kUnlitLightingMode);
    }
    if (!bodyChargeRing_) {
        bodyChargeRing_ = std::make_unique<FlatRingObject>(
            k3DChargeRingDivide, k3DChargeRingBaseOuterRadius, k3DChargeRingBaseInnerRadius);
        bodyChargeRing_->SetAutoRegisterHierarchy(false);
        bodyChargeRing_->Initialize(kUnlitLightingMode);
    }
}

void EnemyHudVisualScript::Draw() {
    ResolveReferences();
    if (!owner_ || !owner_->IsVisible() || !enemyAI_) return;
    if (healthScript_ && healthScript_->IsDead()) return;

    if (showChargeRings_) {
        DrawChargeRings();
    }
}

void EnemyHudVisualScript::Draw2D() {
    ResolveReferences();
    if (!owner_ || !owner_->IsVisible() || !enemyAI_) return;
    if (healthScript_ && healthScript_->IsDead()) return;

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

void EnemyHudVisualScript::DrawChargeRings() {
    auto aiState = enemyAI_->GetAiState();
    bool isAttacking = (aiState == EnemyAIScript::AiState::AttackCharge ||
                        aiState == EnemyAIScript::AiState::PounceStrike);
    if (!isAttacking) return;

    EnsureChargeRingVisuals();

    float progress = enemyAI_->GetOverallAttackProgress();
    float currentScale = k3DChargeRingStartScale - (k3DChargeRingStartScale - k3DChargeRingEndScale) * progress;
    currentScale = (std::max)(kZero, currentScale);

    Vector4 ringColor = k3DChargeRingColor;
    if (progress >= kCriticalProgressThreshold) {
        bool blink = (static_cast<int>(progress * k3DBlinkSpeedMul) % kBlinkModulo) == 0;
        ringColor = blink ? k3DChargeRingBlinkColor : k3DChargeRingColor;
    }

    Vector3 enemyPos = owner_->GetPosition();
    bool isBoss = (healthScript_ && healthScript_->IsBoss());

    // 1. 3D足元地面警告サークル
    if (groundChargeRing_ && currentScale > k3DChargeRingMinDrawScale) {
        groundChargeRing_->SetPosition({ enemyPos.x, k3DChargeRingGroundY, enemyPos.z });
        groundChargeRing_->SetRotate({ kHalfPi, kZero, kZero });
        groundChargeRing_->SetScale({ currentScale, currentScale, kOne });
        groundChargeRing_->SetColor(ringColor);
        groundChargeRing_->Update();
        groundChargeRing_->Draw(kWhiteTextureName, "", kAlphaPsoName);
    }

    // 2. 3D敵胴体正面ビルボード警告サークル
    if (bodyChargeRing_ && currentScale > k3DChargeRingMinDrawScale) {
        auto* camMgr = CameraResource::GetCameraManager();
        BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
        if (camera) {
            Vector3 camRot = camera->GetRotation();
            Vector3 camPos = camera->GetPosition();

            float centerY = enemyPos.y + (isBoss ? kBossTargetCenterYOffset : kNormalTargetCenterYOffset);
            Vector3 enemyCenter = { enemyPos.x, centerY, enemyPos.z };

            Vector3 toCam = { camPos.x - enemyCenter.x, camPos.y - enemyCenter.y, camPos.z - enemyCenter.z };
            float distToCam = std::sqrt(toCam.x * toCam.x + toCam.y * toCam.y + toCam.z * toCam.z);

            Vector3 ringPos = enemyCenter;
            if (distToCam > kEpsilon) {
                ringPos.x += (toCam.x / distToCam) * k3DChargeRingForwardOffset;
                ringPos.y += (toCam.y / distToCam) * k3DChargeRingForwardOffset;
                ringPos.z += (toCam.z / distToCam) * k3DChargeRingForwardOffset;
            }

            bodyChargeRing_->SetPosition(ringPos);
            bodyChargeRing_->SetRotate(camRot);
            bodyChargeRing_->SetScale({ currentScale, currentScale, kOne });
            bodyChargeRing_->SetColor(ringColor);
            bodyChargeRing_->Update();
            bodyChargeRing_->Draw(kWhiteTextureName, "", kAlphaPsoName);
        }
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
    Vector3 enemyPos = owner_->GetPosition();
    float centerYOffset = isBoss ? kBossTargetCenterYOffset : kNormalTargetCenterYOffset;
    Vector3 targetWorldPos = { enemyPos.x, enemyPos.y + centerYOffset, enemyPos.z };

    Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    float w = targetWorldPos.x * viewProj.m[0][3] + targetWorldPos.y * viewProj.m[1][3] + targetWorldPos.z * viewProj.m[2][3] + viewProj.m[3][3];
    if (w <= kNearClipW) return;

    float invW = kOne / w;
    float ndcX = (targetWorldPos.x * viewProj.m[0][0] + targetWorldPos.y * viewProj.m[1][0] + targetWorldPos.z * viewProj.m[2][0] + viewProj.m[3][0]) * invW;
    float ndcY = (targetWorldPos.x * viewProj.m[0][1] + targetWorldPos.y * viewProj.m[1][1] + targetWorldPos.z * viewProj.m[2][1] + viewProj.m[3][1]) * invW;

    float screenX = (ndcX * kHalf + kHalf) * kScreenWidth;
    float screenY = (-ndcY * kHalf + kHalf) * kScreenHeight;

    if (screenX < -kScreenCullMargin || screenX > kScreenWidth + kScreenCullMargin ||
        screenY < -kScreenCullMargin || screenY > kScreenHeight + kScreenCullMargin) {
        return;
    }

    auto aiState = enemyAI_->GetAiState();
    float baseRadius = isBoss ? kBossTargetRadius : kNormalTargetRadius;
    if (aiState == EnemyAIScript::AiState::AttackCharge) {
        baseRadius += std::sin(markerPulseTimer_ * kChargeShakeFreqMul) * kChargeShakeRadiusAmp;
    } else if (aiState == EnemyAIScript::AiState::PounceStrike) {
        baseRadius *= EnemyAIScript::kAirborneBaseScaleMultiplier;
    }

    // 1. 下地ベースリング
    float outerBaseR = baseRadius + kBaseRingOuterPad;
    targetBaseRing_->SetRadii(outerBaseR, (std::max)(kMinRingRadius, baseRadius - kMarkerThickness));
    targetBaseRing_->GetMaterialData()->color = kTargetBaseRingColor;
    targetBaseRing_->SetPosition({ screenX - outerBaseR, screenY - outerBaseR, kZero });
    targetBaseRing_->Update();
    targetBaseRing_->Draw(kWhiteTextureName, true);

    // 2. 八角形HPセグメントゲージ（時計回り8分割）
    float hpRatio = healthScript_ ? healthScript_->GetHpRatio() : kZero;
    Vector4 activeHpColor = (hpRatio > kYellowHpRatioThreshold) ? kHpSegmentGreenColor :
                            ((hpRatio > kRedHpRatioThreshold) ? kHpSegmentYellowColor : kHpSegmentRedColor);
    if (isBoss) {
        activeHpColor = kBossHpSegmentColor;
    }
    if (healthScript_ && healthScript_->IsHitFlashing()) {
        activeHpColor = kMarkerWhiteFlash;
    }

    constexpr float kSegmentAngle = (kDouble * kPi) / static_cast<float>(kHpSegmentCount);
    constexpr float kHalfGap = (kSegmentAngle * kHpSegmentGapRatio) * kHalf;
    constexpr float kStartAngle = -kPi * kHalf;

    for (int i = 0; i < kHpSegmentCount; ++i) {
        float segStartFrac = static_cast<float>(i) / static_cast<float>(kHpSegmentCount);
        float segEndFrac = static_cast<float>(i + 1) / static_cast<float>(kHpSegmentCount);

        float a0 = kStartAngle + (static_cast<float>(i) * kSegmentAngle) + kHalfGap;
        float a1 = kStartAngle + (static_cast<float>(i + 1) * kSegmentAngle) - kHalfGap;

        Vector2 p0 = { screenX + std::cos(a0) * baseRadius, screenY + std::sin(a0) * baseRadius };
        Vector2 p1 = { screenX + std::cos(a1) * baseRadius, screenY + std::sin(a1) * baseRadius };

        hpSegments_[i]->SetPoints(p0, p1);
        hpSegments_[i]->SetThickness(kHpSegmentThickness);

        if (hpRatio >= segEndFrac || hpRatio > segStartFrac) {
            hpSegments_[i]->GetMaterialData()->color = activeHpColor;
        } else {
            hpSegments_[i]->GetMaterialData()->color = kHpSegmentEmptyColor;
        }

        hpSegments_[i]->Update();
        hpSegments_[i]->Draw(kWhiteTextureName, true);
    }

    // 3. 照準十字クロスヘア＆中心ドット
    bool isAttackingSequence = (aiState == EnemyAIScript::AiState::AttackCharge ||
                                aiState == EnemyAIScript::AiState::PounceStrike);
    float attackProgress = enemyAI_->GetOverallAttackProgress();

    Vector4 crossColor = isBoss ? kCrosshairBossColor : kCrosshairNormalColor;
    if (isAttackingSequence) {
        if (attackProgress >= kCriticalProgressThreshold) {
            bool blink = (static_cast<int>(markerPulseTimer_ * k2DBlinkSpeedMul) % kBlinkModulo) == 0;
            crossColor = blink ? kMarkerRedColor : kMarkerWhiteFlash;
        } else if (attackProgress >= kWarningProgressThreshold) {
            crossColor = kMarkerRedColor;
        } else {
            crossColor = kMarkerYellowColor;
        }
    }

    targetCenterDot_->SetRadius(kCenterDotRadius);
    targetCenterDot_->GetMaterialData()->color = crossColor;
    targetCenterDot_->SetPosition({ screenX - kCenterDotRadius, screenY - kCenterDotRadius, kZero });
    targetCenterDot_->Update();
    targetCenterDot_->Draw(kWhiteTextureName, true);

    float crossGap = baseRadius + kCenterCrosshairGap;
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

    // 4. 攻撃予兆・タイミング収束リング
    if (isAttackingSequence) {
        float timingRadius = kTimingMarkerStartRadius - (kTimingMarkerStartRadius - baseRadius) * attackProgress;
        if (timingRadius > kMinRingRadius) {
            attackTimingRing_->SetRadii(timingRadius, (std::max)(kMinRingRadius, timingRadius - kMarkerThickness * kTimingRingThickMul));
            attackTimingRing_->GetMaterialData()->color = crossColor;
            attackTimingRing_->SetPosition({ screenX - timingRadius, screenY - timingRadius, kZero });
            attackTimingRing_->Update();
            attackTimingRing_->Draw(kWhiteTextureName, true);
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
                tickColor = { kSoundWaveRgb.x, kSoundWaveRgb.y, kSoundWaveRgb.z, kRadialTickAlpha + kTickProximityAlphaBonus * proximity * distWeight };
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

    // 2. 攻撃チャージ中・空中切り込み中の赤い警告アーク＆矢印
    if (aiState == EnemyAIScript::AiState::AttackCharge || aiState == EnemyAIScript::AiState::PounceStrike) {
        float dirX = std::sin(screenAngle);
        float dirY = -std::cos(screenAngle);

        bool blink = (static_cast<int>(markerPulseTimer_ * k2DBlinkSpeedMul) % kBlinkModulo) == 0;
        Vector4 rayColor = blink ? kMarkerRedColor : kMarkerWhiteFlash;
        if (aiState == EnemyAIScript::AiState::PounceStrike) {
            rayColor = kMarkerRedColor;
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
        float r1 = r0 + kThreatRayLength;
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
    ImGui::Checkbox("3D攻撃予兆リング表示##EnemyHudChargeRings", &showChargeRings_);
    ImGui::Checkbox("2Dターゲットサイト表示##EnemyHudTargetSight", &showTargetSight_);
    ImGui::Checkbox("2D脅威レーダー表示##EnemyHudThreat", &showThreatIndicator_);
#endif
}
