#include "Scripts/Stage/RestraintTrapScript.h"
#include "Scripts/Stage/RestraintRushSpawnerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteHudScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/3d/Cylinder/CylinderObject.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include <algorithm>
#include <cmath>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(RestraintTrapScript)

std::vector<RestraintTrapScript*> RestraintTrapScript::sActiveTraps_;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    const std::string kAlphaPsoKey = "Object3D_Alpha";
    const std::string kWhiteTexKey = "white";
    constexpr int kUnlitLightingMode = 0;
    constexpr float kPulseCycleMax = 1.0f;
    constexpr float kActivePulseMultiplier = 2.2f;
    constexpr float kCageHalfRatio = 0.5f;
    constexpr float kHalf = 0.5f;
    constexpr float kHoverPulseFrequency = 4.0f;
    constexpr float kHoverWhiteBlendDisc = 0.48f;
    constexpr float kHoverWhiteBlendRing = 0.72f;
    constexpr float kHoverWhiteBlendCage = 0.52f;
    constexpr float kHoverAlphaBoost = 1.45f;
    constexpr float kHoverCageAlphaBoost = 2.00f;
    constexpr float kHoverRingPulseScaleAmp = 0.07f;
    constexpr float kHoverCageHeightMul = 2.80f;
    constexpr float kHoverLockRingLiftY = 1.80f;
    constexpr float kMaxHoverAlpha = 0.96f;
    constexpr float kDiscAlphaMultiplier = 0.65f;
    constexpr float kPlayDiscAlphaRatio = 0.52f;
    constexpr float kPlayDarknessAlphaScale = 0.72f;
    constexpr float kPlayArmedDarknessAlphaScale = 0.55f;
    constexpr float kTwoPi = std::numbers::pi_v<float> * 2.0f;
    constexpr float kSmoothstepMulA = 3.0f;
    constexpr float kSmoothstepMulB = 2.0f;
    constexpr float kPlayDiscFadeStartDist = 16.0f;
    constexpr float kPlayDiscFadeEndDist = 74.0f;
    constexpr float kPlayPerimeterFadeOutSpeed = 0.035f;
    constexpr float kPlayPerimeterFadeInSpeed = 0.080f;

    // 拘束トラップ円パーティクル演出定数（EnemySpawnZoneVisualScript と同一構成へ統一）
    constexpr float kParticleElevation = 0.14f;
    constexpr float kWaveRingElevation = 0.08f;
    constexpr float kTrapOrbitSpeedMul = 3.8f;
    constexpr float kPerimeterRadiusToCountMul = 1.05f;
    constexpr int kMinPerimeterEmitDraw = 7;
    constexpr int kMaxPerimeterEmitDraw = 12;
    constexpr float kTrapPerimeterScaleDraw = 2.35f;
    constexpr float kTrapCoreWhiteBlend = 0.42f;
    constexpr int kTrapCoreModulo = 2;
    constexpr float kTrapDrawAlpha = 0.95f;

    // 円内フロア危険オーラ＆中心コア粒子定数（DrawRoute中のみ放出）
    constexpr float kCenterCoreScaleDraw = 2.40f;
    constexpr float kCenterCoreWhiteBlend = 0.50f;
    constexpr int kInnerFloorEmitDraw = 2;
    constexpr float kInnerFloorScaleDraw = 1.65f;
    constexpr float kInnerFloorAlphaRatio = 0.72f;
    constexpr float kInnerFloorMaxRadiusRatio = 0.85f;
    constexpr float kInnerFloorAngleStep = 1.919862f;

    // 立ち昇る霊気ウィスプ＆ホバー連動ビーコン柱定数
    constexpr int kWispIntervalPlay = 3;
    constexpr int kWispCountDraw = 2;
    constexpr float kWispScaleDraw = 1.90f;
    constexpr float kWispScalePlay = 1.25f;
    constexpr float kWispBaseExtraRiseDraw = 1.25f;
    constexpr float kWispHoverExtraRiseVel = 5.20f;
    constexpr int kWispHoverBurstCount = 4;
    constexpr float kWispHoverScaleMul = 1.45f;
    constexpr float kWispRadialMinRatio = 0.15f;
    constexpr float kWispRadialSpanRatio = 0.85f;
    constexpr float kWispAngleGoldenStep = 2.3999632f;
    constexpr float kWispRadialHashMul = 0.6180339f;

    // 拡散ソナー波紋リングパーティクル定数
    constexpr float kTrapWaveAlphaDraw = 0.88f;
    constexpr float kTrapWaveAlphaPlay = 0.65f;
    constexpr float kTrapWaveAlphaHover = 0.96f;
    constexpr float kActivateRingAlpha = 0.85f;

    constexpr const char* kPlayerObjectName = "Player";

    Vector4 BlendTrapTowardWhite(const Vector4& color, float whiteRatio, float alphaMul) {
        return {
            color.x + (kOne - color.x) * whiteRatio,
            color.y + (kOne - color.y) * whiteRatio,
            color.z + (kOne - color.z) * whiteRatio,
            (std::min)(kMaxHoverAlpha, color.w * alphaMul)
        };
    }
}

RestraintTrapScript::RestraintTrapScript()
    : ScriptComponent("RestraintTrapScript") {
    sActiveTraps_.push_back(this);
}

RestraintTrapScript::~RestraintTrapScript() {
    auto it = std::find(sActiveTraps_.begin(), sActiveTraps_.end(), this);
    if (it != sActiveTraps_.end()) {
        sActiveTraps_.erase(it);
    }

    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }

    groundDisc_.reset();
    outerRing_.reset();
    innerPulseRing_.reset();
    floatingLockRing_.reset();
    energyCage_.reset();
}

RestraintRushSpawnerScript* RestraintTrapScript::ResolveRushSpawner() const {
    if (!rushSpawner_ && owner_) {
        rushSpawner_ = owner_->GetComponent<RestraintRushSpawnerScript>();
    }
    return rushSpawner_;
}

void RestraintTrapScript::ResetAllTraps() {
    for (auto* trap : sActiveTraps_) {
        if (trap) {
            trap->ResetTrap();
        }
    }
}

void RestraintTrapScript::ResetTrap() {
    state_ = TrapState::Armed;
    activeTimerFrames_ = 0;
    visualPulseTimer_ = kZero;
    disarmFadeAlpha_ = kFullVisibleAlpha;
    playPerimeterFadeAlpha_ = kFullVisibleAlpha;
    emitFrameCounter_ = 0;

    if (auto* spawner = ResolveRushSpawner()) {
        spawner->ResetRush();
    }
    SyncDurationFromRushCount();
}

void RestraintTrapScript::SyncDurationFromRushCount() {
    if (IsTriggerRushOnActivate() && autoCalcDurationByEnemyCount_) {
        restraintDurationSec_ = static_cast<float>((std::max)(kMinEnemyDurationCount, GetRushEnemyCount())) * durationPerEnemySec_;
    }
}

float RestraintTrapScript::GetEffectiveRestraintDurationSec() const {
    if (IsTriggerRushOnActivate() && autoCalcDurationByEnemyCount_) {
        return static_cast<float>((std::max)(kMinEnemyDurationCount, GetRushEnemyCount())) * durationPerEnemySec_;
    }
    return restraintDurationSec_;
}

void RestraintTrapScript::SetDurationPerEnemySec(float secPerEnemy) {
    durationPerEnemySec_ = std::clamp(secPerEnemy, kMinDurationPerEnemySec, kMaxDurationPerEnemySec);
    SyncDurationFromRushCount();
}

void RestraintTrapScript::SetAutoCalcDurationByEnemyCount(bool enable) {
    autoCalcDurationByEnemyCount_ = enable;
    SyncDurationFromRushCount();
}

bool RestraintTrapScript::IsTriggerRushOnActivate() const {
    if (auto* spawner = ResolveRushSpawner()) {
        return spawner->IsRushEnabled();
    }
    return false;
}

void RestraintTrapScript::SetTriggerRushOnActivate(bool enable) {
    if (auto* spawner = ResolveRushSpawner()) {
        spawner->SetRushEnabled(enable);
    }
    SyncDurationFromRushCount();
}

int RestraintTrapScript::GetRushEnemyCount() const {
    if (auto* spawner = ResolveRushSpawner()) {
        return spawner->GetRushEnemyCount();
    }
    return RestraintRushSpawnerScript::kDefaultRushEnemyCount;
}

void RestraintTrapScript::SetRushEnemyCount(int count) {
    if (auto* spawner = ResolveRushSpawner()) {
        spawner->SetRushEnemyCount(count);
    }
    SyncDurationFromRushCount();
}

Vector4 RestraintTrapScript::GetMapColor() const {
    return (state_ == TrapState::Active) ? kActiveRingColor : kArmedRingColor;
}

void RestraintTrapScript::Awake() {
    ResetTrap();
    EnsureVisuals();
}

void RestraintTrapScript::Start() {
    ResolveRushSpawner();
    SyncDurationFromRushCount();
    EnsureVisuals();
}

void RestraintTrapScript::EnsureVisuals() {
    if (!groundDisc_) {
        groundDisc_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kDiscInnerRadius);
        groundDisc_->SetAutoRegisterHierarchy(false);
        groundDisc_->Initialize(kUnlitLightingMode);
    }
    if (!outerRing_) {
        outerRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kOuterRingInnerRadius);
        outerRing_->SetAutoRegisterHierarchy(false);
        outerRing_->Initialize(kUnlitLightingMode);
    }
    if (!innerPulseRing_) {
        innerPulseRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kPulseRingInnerRadius);
        innerPulseRing_->SetAutoRegisterHierarchy(false);
        innerPulseRing_->Initialize(kUnlitLightingMode);
    }
    if (!floatingLockRing_) {
        floatingLockRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kFloatingRingInnerRadius);
        floatingLockRing_->SetAutoRegisterHierarchy(false);
        floatingLockRing_->Initialize(kUnlitLightingMode);
    }
    if (!energyCage_) {
        energyCage_ = std::make_unique<CylinderObject>();
        energyCage_->SetAutoRegisterHierarchy(false);
        energyCage_->SetRadius(kUnitBaseRadius);
        energyCage_->SetHeight(kUnitBaseRadius);
        energyCage_->SetSubdivision(kCageSubdivisions);
        energyCage_->Initialize(kUnlitLightingMode);
    }
}

void RestraintTrapScript::OnUpdate() {
    float speedMul = (state_ == TrapState::Active) ? kActivePulseMultiplier : kOne;
    visualPulseTimer_ += kPulseSpeed * speedMul;
    bool didPulseWrap = false;
    if (visualPulseTimer_ >= kPulseCycleMax) {
        visualPulseTimer_ -= kPulseCycleMax;
        didPulseWrap = true;
    }
    cageRotationAngle_ += kCageRotationSpeed * speedMul;
    if (cageRotationAngle_ >= kTwoPi) {
        cageRotationAngle_ -= kTwoPi;
    }
    floatingBobTimer_ += kFloatingRingBobSpeed * speedMul;

    auto* gamePhase = GamePhaseControllerScript::GetInstance();
    if (!gamePhase || !owner_) return;

    if (gamePhase->IsLevelUpChoosing()) {
        return;
    }
    if (gamePhase->GetCurrentArea() != targetArea_) {
        return;
    }

    const bool isPlayPhase = (gamePhase->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
    if (isPlayPhase) {
        playPerimeterFadeAlpha_ = (std::max)(kZero, playPerimeterFadeAlpha_ - kPlayPerimeterFadeOutSpeed);
    } else {
        playPerimeterFadeAlpha_ = (std::min)(kFullVisibleAlpha, playPerimeterFadeAlpha_ + kPlayPerimeterFadeInSpeed);
    }

    // エリアクリアシネマティック中以外は DrawRoute / Play の両方に応じたパーティクルを放出
    bool isClearing = false;
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        isClearing = areaClear->IsClearing();
    }
    if (enableParticleVisuals_ && !isClearing) {
        emitFrameCounter_++;
        EmitTrapParticles(isPlayPhase, didPulseWrap);
    }

    if (!isPlayPhase) {
        return;
    }

    if (state_ == TrapState::Disarmed) {
        if (disarmFadeAlpha_ > kZero) {
            disarmFadeAlpha_ = (std::max)(kZero, disarmFadeAlpha_ - kDisarmFadeOutSpeed);
        }
        return;
    }

    if (state_ == TrapState::Active) {
        if (auto* spawner = ResolveRushSpawner()) {
            spawner->UpdateRushWave(cachedPlayer_);
        }

        activeTimerFrames_--;
        if (activeTimerFrames_ <= 0 || !gamePhase->IsRestrained()) {
            state_ = TrapState::Disarmed;
        }
        return;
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
    if (!cachedPlayer_) return;

    Vector3 trapPos = owner_->GetPosition();
    Vector3 playerPos = cachedPlayer_->GetPosition();
    float dx = playerPos.x - trapPos.x;
    float dz = playerPos.z - trapPos.z;
    float distSq = dx * dx + dz * dz;
    float radiusSq = trapRadius_ * trapRadius_;

    if (distSq <= radiusSq) {
        state_ = TrapState::Active;
        disarmFadeAlpha_ = kFullVisibleAlpha;
        float effectiveDurationSec = GetEffectiveRestraintDurationSec();
        restraintDurationSec_ = effectiveDurationSec;
        activeTimerFrames_ = static_cast<int>(effectiveDurationSec * kTargetFps);

        bool rushActive = IsTriggerRushOnActivate();
        gamePhase->TriggerRestraint(effectiveDurationSec, rushActive);

        if (enableParticleVisuals_) {
            EmitActivationBurst();
        }

        if (auto* spawner = ResolveRushSpawner()) {
            spawner->BeginRush(cachedPlayer_);
        }
    }
}

void RestraintTrapScript::EmitActivationBurst() {
    if (!owner_) return;
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    const Vector3 pos = owner_->GetPosition();

    // 視界を遮らない足元限定の紅色衝撃波リング1枚のみを放出
    if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
        EffectPlayParam ringParam;
        ringParam.position = { pos.x, kWaveRingElevation, pos.z };
        ringParam.scale = { trapRadius_, trapRadius_, kOne };
        ringParam.colorOverride = { kActiveRingColor.x, kActiveRingColor.y, kActiveRingColor.z, kActivateRingAlpha };
        ringPool->EmitAt(1, ringParam);
    }
}

void RestraintTrapScript::EmitTrapParticles(bool isPlayPhase, bool didPulseWrap) {
    if (!owner_) return;
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    // 解除済み（Disarmed）でフェード完了したら放出を停止
    const bool isDisarmed = (isPlayPhase && state_ == TrapState::Disarmed);
    if (isDisarmed && disarmFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    const Vector3 pos = owner_->GetPosition();
    const bool isActiveCage = (isPlayPhase && state_ == TrapState::Active);
    const Vector4 baseColor = isActiveCage ? kActiveRingColor : kArmedRingColor;
    const Vector4 highlightColor = isActiveCage ? kActiveCoreHighlightColor : kArmedCoreHighlightColor;

    float fadeMul = isDisarmed ? disarmFadeAlpha_ : kFullVisibleAlpha;
    if (isPlayPhase && !isActiveCage) {
        fadeMul *= kPlayDarknessAlphaScale;
    }
    if (fadeMul <= kMinVisibleAlpha) {
        return;
    }

    bool isHoveredOnHud = false;
    if (!isPlayPhase) {
        if (auto* drawHud = DrawRouteHudScript::GetInstance()) {
            isHoveredOnHud = (drawHud->GetHoveredTrap() == this);
        }
    }

    const float orbitAngle = cageRotationAngle_ * kTrapOrbitSpeedMul;

    // 1. 円周境界リング粒子＋中心コア粒子＋円内フロア危険オーラ粒子（EnemySpawnZoneVisualScript と統一）
    if (playPerimeterFadeAlpha_ > kMinVisibleAlpha) {
        if (auto* perimeterPool = effectMgr->GetEffect(ZonePerimeterEffectSetting::kEffectName)) {
            const float rimFadeMul = fadeMul * playPerimeterFadeAlpha_;
            const int radiusDrivenCount = static_cast<int>(std::round(trapRadius_ * kPerimeterRadiusToCountMul));
            const int emitCount = std::clamp(radiusDrivenCount, kMinPerimeterEmitDraw, kMaxPerimeterEmitDraw);

            const float hoverScaleMul = isHoveredOnHud ? (kOne + kHoverRingPulseScaleAmp) : kOne;
            const float finalScale = kTrapPerimeterScaleDraw * hoverScaleMul;
            const float angleStep = kTwoPi / static_cast<float>(emitCount);

            EffectPlayParam rimParam;
            rimParam.scale = { finalScale, finalScale, finalScale };
            for (int i = 0; i < emitCount; ++i) {
                const float angle = orbitAngle + angleStep * static_cast<float>(i);
                rimParam.position = {
                    pos.x + trapRadius_ * std::cos(angle),
                    kParticleElevation,
                    pos.z + trapRadius_ * std::sin(angle)
                };
                Vector4 col = { baseColor.x, baseColor.y, baseColor.z, kTrapDrawAlpha * rimFadeMul };
                if (isHoveredOnHud) {
                    col = BlendTrapTowardWhite(col, kHoverWhiteBlendRing, kHoverAlphaBoost);
                } else if ((i % kTrapCoreModulo) == 0) {
                    col = BlendTrapTowardWhite(col, kTrapCoreWhiteBlend, kOne);
                }
                rimParam.colorOverride = col;
                perimeterPool->EmitAt(1, rimParam);
            }

            // 中心警戒コア粒子
            const float coreScale = kCenterCoreScaleDraw * hoverScaleMul;
            EffectPlayParam coreParam;
            coreParam.position = { pos.x, kParticleElevation, pos.z };
            coreParam.scale = { coreScale, coreScale, coreScale };
            const Vector4 coreCol = {
                highlightColor.x, highlightColor.y, highlightColor.z, kTrapDrawAlpha * rimFadeMul
            };
            coreParam.colorOverride = BlendTrapTowardWhite(
                coreCol,
                isHoveredOnHud ? kHoverWhiteBlendRing : kCenterCoreWhiteBlend,
                isHoveredOnHud ? kHoverAlphaBoost : kOne);
            perimeterPool->EmitAt(1, coreParam);

            // 円内フロア危険オーラ粒子
            EffectPlayParam floorParam;
            floorParam.scale = { kInnerFloorScaleDraw, kInnerFloorScaleDraw, kInnerFloorScaleDraw };
            Vector4 floorCol = {
                baseColor.x, baseColor.y, baseColor.z,
                kTrapDrawAlpha * kInnerFloorAlphaRatio * rimFadeMul
            };
            if (isHoveredOnHud) {
                floorCol = BlendTrapTowardWhite(floorCol, kHoverWhiteBlendDisc, kHoverAlphaBoost);
            }
            floorParam.colorOverride = floorCol;

            for (int i = 0; i < kInnerFloorEmitDraw; ++i) {
                const float seq = static_cast<float>(emitFrameCounter_ * kInnerFloorEmitDraw + i);
                const float angle = seq * kInnerFloorAngleStep + orbitAngle;
                const float frac = std::fmod(seq * kWispRadialHashMul, kOne);
                const float dist = trapRadius_ * kInnerFloorMaxRadiusRatio * std::sqrt(frac);
                floorParam.position = {
                    pos.x + dist * std::cos(angle),
                    kParticleElevation,
                    pos.z + dist * std::sin(angle)
                };
                perimeterPool->EmitAt(1, floorParam);
            }
        }
    }

    // 2. 立ち昇る霊気ウィスプ＆ホバー連動高高度ビーコン柱（敵の湧く円と同一仕様）
    const int wispInterval = isPlayPhase ? kWispIntervalPlay : 1;
    if ((emitFrameCounter_ % wispInterval) == 0) {
        if (auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName)) {
            int wispCount = 1;
            if (isHoveredOnHud) {
                wispCount = kWispHoverBurstCount;
            } else if (!isPlayPhase) {
                wispCount = kWispCountDraw;
            }

            const float wispScale = (isPlayPhase ? kWispScalePlay : kWispScaleDraw)
                * (isHoveredOnHud ? kWispHoverScaleMul : kOne);
            const float extraRiseVel = isHoveredOnHud
                ? kWispHoverExtraRiseVel
                : (isPlayPhase ? kZero : kWispBaseExtraRiseDraw);

            EffectPlayParam wispParam;
            wispParam.scale = { wispScale, wispScale, wispScale };
            wispParam.velocityOverride = { kZero, extraRiseVel, kZero };

            for (int i = 0; i < wispCount; ++i) {
                const float seq = static_cast<float>(emitFrameCounter_ * wispCount + i);
                const float angle = seq * kWispAngleGoldenStep + orbitAngle;
                const float frac = std::fmod(seq * kWispRadialHashMul, kOne);
                const float radialRatio = isHoveredOnHud
                    ? (frac * kHalf)
                    : (kWispRadialMinRatio + frac * kWispRadialSpanRatio);
                const float dist = trapRadius_ * radialRatio;

                wispParam.position = {
                    pos.x + dist * std::cos(angle),
                    kParticleElevation,
                    pos.z + dist * std::sin(angle)
                };
                Vector4 wispCol = {
                    highlightColor.x, highlightColor.y, highlightColor.z,
                    kTrapDrawAlpha * fadeMul
                };
                if (isHoveredOnHud) {
                    wispCol = BlendTrapTowardWhite(wispCol, kHoverWhiteBlendRing, kHoverCageAlphaBoost);
                } else if (!isPlayPhase && (i % kTrapCoreModulo) == 0) {
                    wispCol = BlendTrapTowardWhite(wispCol, kTrapCoreWhiteBlend, kOne);
                }
                wispParam.colorOverride = wispCol;
                wispPool->EmitAt(1, wispParam);
            }
        }
    }

    // 3. 外向き拡散ソナー波紋リング（DrawRoute・Play・Active 共通で周期放出）
    if (didPulseWrap) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            EffectPlayParam ringParam;
            ringParam.position = { pos.x, kWaveRingElevation, pos.z };
            ringParam.scale = { trapRadius_, trapRadius_, kOne };
            const float ringAlpha = isHoveredOnHud
                ? kTrapWaveAlphaHover
                : ((isPlayPhase ? kTrapWaveAlphaPlay : kTrapWaveAlphaDraw) * fadeMul);
            Vector4 ringCol = { baseColor.x, baseColor.y, baseColor.z, ringAlpha };
            if (isHoveredOnHud) {
                ringCol = BlendTrapTowardWhite(ringCol, kHoverWhiteBlendRing, kOne);
            }
            ringParam.colorOverride = ringCol;
            ringPool->EmitAt(1, ringParam);
        }
    }
}

void RestraintTrapScript::UpdateAndDrawGroundDisc(bool isPlayPhase) {
    if (!owner_) return;
    EnsureVisuals();
    if (!groundDisc_) return;

    const Vector3 pos = owner_->GetPosition();
    const bool isActiveCage = (isPlayPhase && state_ == TrapState::Active);
    const bool isDisarmed = (isPlayPhase && state_ == TrapState::Disarmed);
    float fadeMul = isDisarmed ? disarmFadeAlpha_ : kFullVisibleAlpha;

    if (isPlayPhase && !isActiveCage) {
        fadeMul *= kPlayDiscAlphaRatio;
        if (auto* camMgr = CameraResource::GetCameraManager()) {
            if (auto* cam = camMgr->GetActiveCamera()) {
                const Vector3 camPos = cam->GetPosition();
                const float dx = pos.x - camPos.x;
                const float dy = pos.y - camPos.y;
                const float dz = pos.z - camPos.z;
                const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                const float range = kPlayDiscFadeEndDist - kPlayDiscFadeStartDist;
                const float t = std::clamp((dist - kPlayDiscFadeStartDist) / range, kZero, kOne);
                const float smooth = t * t * (kSmoothstepMulA - kSmoothstepMulB * t);
                fadeMul *= (kOne - smooth);
            }
        }
    }
    if (fadeMul <= kMinVisibleAlpha) {
        return;
    }

    bool isHoveredOnHud = false;
    if (!isPlayPhase) {
        if (auto* drawHud = DrawRouteHudScript::GetInstance()) {
            isHoveredOnHud = (drawHud->GetHoveredTrap() == this);
        }
    }

    // 敵の湧く円と同じく、地面の半透明塗りつぶし円盤のみを描画して質感を完全統一
    Vector4 discColor = isActiveCage
        ? (isPlayPhase ? kActiveDiscPlayColor : kActiveDiscColor)
        : (isPlayPhase ? kArmedDiscPlayColor : kArmedDiscColor);
    discColor.w *= kDiscAlphaMultiplier * fadeMul;
    if (isHoveredOnHud) {
        discColor = BlendTrapTowardWhite(discColor, kHoverWhiteBlendDisc, kHoverAlphaBoost);
    }

    groundDisc_->SetPosition({ pos.x, kTrapDiscElevation, pos.z });
    groundDisc_->SetRotate({ kHalfPi, kZero, kZero });
    groundDisc_->SetScale({ trapRadius_, trapRadius_, kOne });
    groundDisc_->SetColor(discColor);
    groundDisc_->Update();
    groundDisc_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
}

void RestraintTrapScript::Draw() {
    // 半透明地面円盤・補助メッシュは全不透明3D描画後の DrawTransparent() で描画する
}

void RestraintTrapScript::DrawTransparent() {
    if (!owner_) return;

    auto* gamePhase = GamePhaseControllerScript::GetInstance();
    int activeArea = gamePhase ? gamePhase->GetCurrentArea() : 0;
    if (targetArea_ != activeArea) {
        return;
    }

    const bool isPlayPhase = gamePhase && (gamePhase->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
    if (isPlayPhase && state_ == TrapState::Disarmed && disarmFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    // パーティクル表現が有効な場合は地面の半透明塗りつぶし円盤のみ描画（補助メッシュON時は全体描画）
    if (enableParticleVisuals_ && (!showGuideMeshInDrawRoute_ || isPlayPhase)) {
        if (showGroundFillDisc_) {
            UpdateAndDrawGroundDisc(isPlayPhase);
        }
        return;
    }

    EnsureVisuals();
    UpdateAndDrawVisuals(isPlayPhase);
}

void RestraintTrapScript::UpdateAndDrawVisuals(bool isPlayPhase) {
    Vector3 pos = owner_->GetPosition();
    bool isTriggered = (state_ != TrapState::Armed);
    bool useActiveTheme = (isPlayPhase && isTriggered);
    float fadeMul = (isPlayPhase && isTriggered) ? disarmFadeAlpha_ : kFullVisibleAlpha;
    if (isPlayPhase && !isTriggered) {
        fadeMul *= kPlayArmedDarknessAlphaScale;
    }

    Vector4 discColor = useActiveTheme ? kActiveDiscColor : kArmedDiscColor;
    Vector4 ringColor = useActiveTheme ? kActiveRingColor : kArmedRingColor;
    Vector4 pulseColor = useActiveTheme ? kActivePulseColor : kArmedPulseColor;
    Vector4 cageColor = useActiveTheme ? kActiveCageColor : kArmedCageColor;
    Vector4 lockRingColor = useActiveTheme ? kActiveLockRingColor : kArmedLockRingColor;

    discColor.w *= fadeMul;
    ringColor.w *= fadeMul;
    pulseColor.w *= fadeMul;
    cageColor.w *= fadeMul;
    lockRingColor.w *= fadeMul;

    // DrawRoute 中の2Dミニマップ／3D上空IFFタグ ホバー連動強調
    bool isHoveredOnHud = false;
    if (!isPlayPhase) {
        if (auto* drawHud = DrawRouteHudScript::GetInstance()) {
            isHoveredOnHud = (drawHud->GetHoveredTrap() == this);
        }
    }
    const float hoverPulse = isHoveredOnHud
        ? (kHalf + kHalf * std::sin(floatingBobTimer_ * kHoverPulseFrequency))
        : kZero;
    const float hoverRingScale = isHoveredOnHud ? (kOne + kHoverRingPulseScaleAmp * hoverPulse) : kOne;

    if (isHoveredOnHud) {
        discColor = BlendTrapTowardWhite(discColor, kHoverWhiteBlendDisc, kHoverAlphaBoost);
        ringColor = BlendTrapTowardWhite(ringColor, kHoverWhiteBlendRing, kHoverAlphaBoost);
        pulseColor = BlendTrapTowardWhite(pulseColor, kHoverWhiteBlendRing, kHoverAlphaBoost);
        cageColor = BlendTrapTowardWhite(cageColor, kHoverWhiteBlendCage, kHoverCageAlphaBoost);
        lockRingColor = BlendTrapTowardWhite(lockRingColor, kHoverWhiteBlendRing, kHoverAlphaBoost);
    }

    float bobWave = std::sin(floatingBobTimer_);

    if (groundDisc_) {
        groundDisc_->SetPosition({ pos.x, kTrapDiscElevation, pos.z });
        groundDisc_->SetRotate({ kHalfPi, kZero, kZero });
        groundDisc_->SetScale({ trapRadius_, trapRadius_, kOne });
        groundDisc_->SetColor(discColor);
        groundDisc_->Update();
        groundDisc_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }

    if (outerRing_) {
        outerRing_->SetPosition({ pos.x, kTrapRingElevation, pos.z });
        outerRing_->SetRotate({ kHalfPi, kZero, kZero });
        outerRing_->SetScale({ trapRadius_ * hoverRingScale, trapRadius_ * hoverRingScale, kOne });
        outerRing_->SetColor(ringColor);
        outerRing_->Update();
        outerRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }

    if (innerPulseRing_) {
        float pulseScale = trapRadius_ * (kPulseCycleMax - visualPulseTimer_);
        if (pulseScale > kMinVisibleScale) {
            innerPulseRing_->SetPosition({ pos.x, kTrapPulseRingElevation, pos.z });
            innerPulseRing_->SetRotate({ kHalfPi, kZero, kZero });
            innerPulseRing_->SetScale({ pulseScale * hoverRingScale, pulseScale * hoverRingScale, kOne });
            Vector4 dynamicPulseColor = pulseColor;
            dynamicPulseColor.w *= (kPulseCycleMax - visualPulseTimer_);
            innerPulseRing_->SetColor(dynamicPulseColor);
            innerPulseRing_->Update();
            innerPulseRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
        }
    }

    if (floatingLockRing_) {
        float lockBaseY = useActiveTheme ? kFloatingRingActiveBaseY : kFloatingRingPreviewBaseY;
        if (isHoveredOnHud) {
            lockBaseY += kHoverLockRingLiftY;
        }
        float lockY = lockBaseY + bobWave * kFloatingRingBobAmpY;
        floatingLockRing_->SetPosition({ pos.x, lockY, pos.z });
        floatingLockRing_->SetRotate({ kHalfPi, kZero, kZero });
        floatingLockRing_->SetScale({ trapRadius_ * hoverRingScale, trapRadius_ * hoverRingScale, kOne });
        floatingLockRing_->SetColor(lockRingColor);
        floatingLockRing_->Update();
        floatingLockRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }

    if (energyCage_ && (!isPlayPhase || (isTriggered && disarmFadeAlpha_ > kMinVisibleAlpha))) {
        float cageHeight = useActiveTheme
            ? (kCageActiveHeight + bobWave * kCagePreviewBobAmp)
            : (kCagePreviewHeight + bobWave * kCagePreviewBobAmp);
        if (isHoveredOnHud) {
            cageHeight *= kHoverCageHeightMul;
        }
        energyCage_->SetPosition({ pos.x, cageHeight * kCageHalfRatio + kTrapDiscElevation, pos.z });
        energyCage_->SetScale({ trapRadius_, cageHeight, trapRadius_ });
        energyCage_->SetRotate({ kZero, cageRotationAngle_, kZero });
        energyCage_->SetColor(cageColor);
        energyCage_->Update();
        energyCage_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
}

void RestraintTrapScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.88f, 0.25f, 1.0f, 1.0f };
    ImGui::TextColored(kHeaderColor, "【拘束停止円トラップ (Restraint Circle)】");
    ImGui::Separator();

    const char* stateLabel = (state_ == TrapState::Armed) ? "待機中 (Armed)" :
                             (state_ == TrapState::Active) ? "拘束発動中 (Active)" : "解除済み (Disarmed)";
    ImGui::Text("状態: %s", stateLabel);
    ImGui::SliderFloat("有効半径 (m)", &trapRadius_, kMinTrapRadius, kMaxTrapRadius, "%.1f m");
    ImGui::SliderInt("対象エリア (0-3)", &targetArea_, kMinAreaIndex, kMaxAreaIndex);
    ImGui::Checkbox("パーティクル表現を有効化##TrapParticles", &enableParticleVisuals_);
    ImGui::Checkbox("円内の地面塗りつぶしを表示##TrapGroundFill", &showGroundFillDisc_);
    ImGui::Checkbox("DrawRoute中に補助ガイドメッシュを併用##TrapGuideMesh", &showGuideMeshInDrawRoute_);

    if (IsTriggerRushOnActivate()) {
        ImGui::Checkbox("敵数から拘束時間を自動算出 (敵1体につき秒数指定)", &autoCalcDurationByEnemyCount_);
        if (autoCalcDurationByEnemyCount_) {
            if (ImGui::SliderFloat(
                    "敵1体あたりの拘束時間 (秒)",
                    &durationPerEnemySec_, kMinDurationPerEnemySec, kMaxDurationPerEnemySec, "%.1f 秒/体")) {
                SetDurationPerEnemySec(durationPerEnemySec_);
            }
            restraintDurationSec_ = GetEffectiveRestraintDurationSec();
            ImGui::Text("合計拘束時間: %.1f 秒 (%d体 × %.1f秒)", restraintDurationSec_, GetRushEnemyCount(), durationPerEnemySec_);
        } else {
            ImGui::SliderFloat("拘束時間 (秒)", &restraintDurationSec_, kMinRestraintDurationSec, kMaxRestraintDurationSec, "%.1f 秒");
        }
    } else {
        ImGui::SliderFloat("拘束時間 (秒)", &restraintDurationSec_, kMinRestraintDurationSec, kMaxRestraintDurationSec, "%.1f 秒");
    }

    if (ImGui::Button("トラップ状態をリセット")) {
        ResetTrap();
    }
#endif
}
