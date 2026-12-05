#include "Scripts/Route/RouteRendererScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Graphics/Objects/3d/Cube/CubeObject.h"
#include "Engine/Graphics/Objects/3d/Line/LineObject.h"
#include "Engine/Graphics/Objects/3d/Model/ModelObject.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Zuizui.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(RouteRendererScript)

namespace {
    const std::string kDefaultTextureKey = "white";
    const std::string kGateAtlasTextureKey = "resources/Textures/Horror/horror_gate_atlas.png";
    const std::string kStartGateModelKey = "resources/obj/horror/gates/start_gate.obj";
    const std::string kGoalGateModelKey = "resources/obj/horror/gates/goal_gate.obj";
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kTwoPi = 2.0f * kPi;
    constexpr size_t kMinPolylinePoints = 2;
    constexpr int kUnlitLightingMode = 0;
    constexpr int kHalfLambertLightingMode = 2;

    // スタート／ゴール 3Dゲート配置・発光ビーコン定数
    constexpr float kGateScaleDragSpeed = 0.02f;
    constexpr float kGateScaleMin = 0.5f;
    constexpr float kGateScaleMax = 2.0f;
    constexpr Vector4 kGateModelTint = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector3 kStartGlowSignScale = { 4.25f, 0.58f, 0.84f };
    constexpr float kStartGlowSignY = 5.93f;
    constexpr float kStartTowerBeaconX = 5.00f;
    constexpr float kStartTowerBeaconY = 6.82f;
    constexpr Vector3 kStartTowerBeaconScale = { 0.44f, 0.55f, 0.48f };
    constexpr float kStartTowerWispY = 7.40f;
    constexpr Vector3 kGoalGlowSignScale = { 4.45f, 0.68f, 1.08f };
    constexpr float kGoalGlowSignY = 7.00f;
    constexpr float kGoalTowerBeaconX = 5.05f;
    constexpr float kGoalTowerBeaconY = 8.95f;
    constexpr Vector3 kGoalTowerBeaconScale = { 0.48f, 0.58f, 0.62f };
    constexpr float kGoalTowerWispY = 9.55f;
    constexpr float kGateArchParticleHalfWidth = 4.20f;
    constexpr float kGatePillarInnerOffset = 0.55f;
    constexpr float kGatePillarBaseY = 0.35f;
    constexpr float kGatePillarRiseVel = 2.40f;
    constexpr float kGatePillarPhaseSpeed = 2.3f;
    constexpr float kGateArchCurtainDriftY = -0.85f;
    constexpr float kGateArchCurtainScale = 1.65f;
    constexpr float kGateArchCurtainAlphaPlay = 0.78f;
    constexpr float kGateArchCurtainAlphaDraw = 0.55f;
    constexpr float kGatePillarDustScale = 1.85f;
    constexpr float kGatePillarWispScale = 1.75f;
    constexpr float kGateThresholdHalfWidth = 4.45f;
    constexpr float kGateThresholdY = 0.24f;
    constexpr float kGateThresholdRiseVel = 1.45f;
    constexpr float kGateThresholdScale = 1.55f;
    constexpr float kGateThresholdPhaseSpeed = 3.1f;
    constexpr float kGateTowerFlareRiseVelStart = 2.80f;
    constexpr float kGateTowerFlareRiseVelGoal = 3.90f;
    constexpr float kGateTowerFlareScaleStart = 2.15f;
    constexpr float kGateTowerFlareScaleGoal = 2.65f;
    constexpr int kGateCurtainFrameInterval = 2;
    constexpr int kGateTowerFlareFrameInterval = 2;
    constexpr float kGateBeaconPulseFreq = 3.2f;
    constexpr float kGateBeaconPulseBase = 0.82f;
    constexpr float kGateBeaconPulseAmp = 0.18f;
    constexpr float kGateGlowWhiteBlend = 0.52f;
    constexpr float kGateCoreWhiteBlend = 0.65f;
    constexpr float kStartGlowPlayDimMul = 0.92f;
    constexpr float kGoalGlowPlayDimMul = 1.00f;
    constexpr float kGateArchGlowAlphaPlay = 0.90f;
    constexpr float kGateArchGlowAlphaDraw = 0.92f;

    // インスペクター UI 定数
    constexpr float kThicknessDragSpeed = 0.01f;
    constexpr float kThicknessMin = 0.05f;
    constexpr float kThicknessMax = 2.0f;
    constexpr float kAlphaDragSpeed = 0.01f;
    constexpr float kAlphaMin = 0.05f;
    constexpr float kAlphaMax = 1.0f;

    // パーティクル放出・見た目制御定数
    constexpr float kPlayParticleAlphaScale = 0.36f;
    constexpr float kPlayParticleScaleMul = 0.78f;
    constexpr float kDrawParticleAlphaBase = 0.88f;

    // スタート／ゴール円パーティクル定数（俯瞰カメラでも一目で分かるボリューム＆光の柱）
    constexpr float kCircleOrbitSpeed = 0.065f;
    constexpr int kCircleDrawEmitCount = 12;
    constexpr float kCircleDrawScale = 2.40f;
    constexpr float kCircleCoreWhiteBlend = 0.45f;
    constexpr float kPerimeterFadeOutSpeed = 0.035f;
    constexpr float kPerimeterFadeInSpeed = 0.080f;
    constexpr float kMinVisibleFadeAlpha = 0.005f;
    constexpr int kCircleCoreModulo = 2;
    constexpr int kStartWispFrameIntervalDraw = 1;
    constexpr int kStartWispFrameIntervalPlay = 6;
    constexpr int kGoalWispFrameIntervalDraw = 1;
    constexpr int kGoalWispFrameIntervalPlay = 4;
    constexpr float kStartWispScale = 1.85f;
    constexpr float kGoalWispScale = 2.35f;
    constexpr float kStartWispExtraRiseVel = 2.60f;
    constexpr float kGoalWispExtraRiseVel = 4.20f;
    constexpr float kAreaWispCenterRatio = 0.30f;
    constexpr float kGoalBeaconAngleMultiplier = 2.7f;
    constexpr float kStartBeaconAngleMultiplier = 1.9f;
    constexpr int kAreaWaveFrameInterval = 42;
    constexpr int kAreaWaveFrameIntervalPlay = 54;
    constexpr int kStartWavePhaseOffset = 21;
    constexpr float kAreaWaveAlpha = 0.85f;
    constexpr float kAreaWaveAlphaPlay = 0.68f;
    constexpr float kGoalWaveElevation = 0.08f;
    constexpr float kAreaCenterCoreScale = 2.60f;
    constexpr float kAreaCenterCoreWhiteBlend = 0.55f;

    // 手書き中ルートパーティクル定数
    constexpr int kDrawingFrameStride = 3;
    constexpr size_t kMaxDrawingEmitsPerFrame = 42;
    constexpr float kDrawingTrailScale = 1.05f;
    constexpr float kDrawingTipCoreScale = 1.45f;
    constexpr float kDrawingTipWhiteBlend = 0.55f;
    constexpr uint32_t kDrawingTipSparkCount = 4;
    constexpr float kDrawingTipSparkScale = 1.0f;

    // 確定ルート（ベース導光＋進行方向フローストリーム）定数
    constexpr float kCompletedSampleSpacingDraw = 0.80f;
    constexpr float kCompletedSampleSpacingPlay = 1.45f;
    constexpr int kCompletedFrameStride = 4;
    constexpr size_t kMaxCompletedEmitsPerFrame = 48;
    constexpr float kCompletedBaseAlphaMul = 0.78f;
    constexpr float kCompletedBaseScaleDraw = 1.00f;
    constexpr float kCompletedBaseScalePlay = 0.72f;
    constexpr float kFlowSpeedDraw = 0.38f;
    constexpr float kFlowSpeedPlay = 0.26f;
    constexpr float kFlowPulseSpacingDraw = 10.0f;
    constexpr float kFlowPulseSpacingPlay = 14.0f;
    constexpr float kFlowPulseScaleDraw = 1.65f;
    constexpr float kFlowPulseScalePlay = 1.15f;
    constexpr float kFlowPulseWhiteBlend = 0.60f;
    constexpr float kFlowPulseForwardVel = 1.60f;
    constexpr float kFlowPulseElevationOffset = 0.08f;

    // ゴール到達瞬間バースト定数
    constexpr uint32_t kGoalSnapSparkCount = 20;
    constexpr float kGoalSnapSparkScale = 1.35f;
    constexpr float kGoalSnapRingScaleMul = 1.05f;
    constexpr float kGoalSnapRingAlpha = 0.92f;

    Vector4 BlendWhite(const Vector4& color, float ratio, float alpha) {
        return {
            color.x + (kOne - color.x) * ratio,
            color.y + (kOne - color.y) * ratio,
            color.z + (kOne - color.z) * ratio,
            alpha
        };
    }
}

RouteRendererScript::RouteRendererScript()
    : ScriptComponent("RouteRendererScript") {
}

RouteRendererScript::~RouteRendererScript() {
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
    startGateModel_.reset();
    goalGateModel_.reset();
    startGlowSign_.reset();
    goalGlowSign_.reset();
    for (size_t i = 0; i < kGoalBeaconTowerCount; ++i) {
        startBeaconCubes_[i].reset();
        goalBeaconCubes_[i].reset();
    }
    linePool_.clear();
}

void RouteRendererScript::Awake() {
    linePool_.reserve(kInitialLinePoolSize);
    lastRouteRevision_ = 0;
    lastAreaIndex_ = -1;
    lastRawPointCount_ = 0;
    wasGoalReached_ = false;
    perimeterFadeAlpha_ = kOne;
    flowDistanceOffset_ = kZero;
    circleOrbitAngle_ = kZero;
    emitFrameCounter_ = 0;
}

void RouteRendererScript::Start() {
    ResolveRouteManager();
    if (routeMgr_) {
        lastRouteRevision_ = routeMgr_->GetRouteRevision();
        lastAreaIndex_ = routeMgr_->GetCurrentAreaIndex();
        lastRawPointCount_ = routeMgr_->GetRawPoints().size();
        wasGoalReached_ = routeMgr_->HasReachedGoal();
    }
}

void RouteRendererScript::ResolveRouteManager() {
    if (routeMgr_) return;

    if (owner_) {
        routeMgr_ = owner_->GetComponent<RouteManagerScript>();
    }
    if (!routeMgr_) {
        auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
        if (scene && scene->GetDirector()) {
            routeMgr_ = scene->GetDirector()->GetScript<RouteManagerScript>();
        }
        if (!routeMgr_ && scene) {
            for (const auto& obj : scene->GetGameObjects()) {
                if (obj && obj->GetComponent<RouteManagerScript>()) {
                    routeMgr_ = obj->GetComponent<RouteManagerScript>();
                    break;
                }
            }
        }
    }
}

void RouteRendererScript::OnUpdate() {
    ResolveRouteManager();
    if (!routeMgr_) return;

    // ルートのリセットやエリア切替が発生した場合は旧ルート粒子を即座に消去
    const uint32_t currentRevision = routeMgr_->GetRouteRevision();
    const int currentArea = routeMgr_->GetCurrentAreaIndex();
    if (currentRevision != lastRouteRevision_) {
        const bool isAreaChanged = (lastAreaIndex_ >= 0 && currentArea != lastAreaIndex_);
        lastRouteRevision_ = currentRevision;
        lastAreaIndex_ = currentArea;
        lastRawPointCount_ = routeMgr_->GetRawPoints().size();
        wasGoalReached_ = routeMgr_->HasReachedGoal();
        flowDistanceOffset_ = kZero;
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->ClearEffect(RoutePathEffectSetting::kEffectName);
            effectMgr->ClearEffect(RouteSparkEffectSetting::kEffectName);
            if (isAreaChanged) {
                effectMgr->ClearEffect(ZonePerimeterEffectSetting::kEffectName);
                effectMgr->ClearEffect(ZoneWispEffectSetting::kEffectName);
                effectMgr->ClearEffect(ZoneBurstRingEffectSetting::kEffectName);
            }
        }
    }

    if (!enableParticleVisuals_) {
        return;
    }

    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    if (phaseCtrl && phaseCtrl->IsLevelUpChoosing()) {
        return;
    }
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        if (areaClear->IsClearing()) {
            return;
        }
    }

    const bool isPlayPhase =
        (phaseCtrl && phaseCtrl->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
    if (isPlayPhase) {
        perimeterFadeAlpha_ = (std::max)(kZero, perimeterFadeAlpha_ - kPerimeterFadeOutSpeed);
    } else {
        perimeterFadeAlpha_ = (std::min)(kOne, perimeterFadeAlpha_ + kPerimeterFadeInSpeed);
    }

    emitFrameCounter_++;
    circleOrbitAngle_ += kCircleOrbitSpeed;
    if (circleOrbitAngle_ >= kTwoPi) {
        circleOrbitAngle_ -= kTwoPi;
    }

    EmitRouteAndCircleParticles(isPlayPhase);
}

void RouteRendererScript::EmitRouteAndCircleParticles(bool isPlayPhase) {
    const float startZ = routeMgr_->GetCurrentAreaStartZ();
    const float goalZ = routeMgr_->GetCurrentAreaGoalZ();
    const float radius = routeMgr_->GetAreaRadius();

    // 1. スタート円＆ゴール円のパーティクル放出
    const Vector3 startCenter = { kZero, kParticleElevation, startZ };
    const Vector3 goalCenter = { kZero, kParticleElevation, goalZ };
    EmitAreaCircleParticles(startCenter, radius, startCircleColor_, false, isPlayPhase);
    EmitAreaCircleParticles(goalCenter, radius, goalCircleColor_, true, isPlayPhase);

    // 2. ゴール到達瞬間のバースト演出検知
    const bool hasReachedGoal = routeMgr_->HasReachedGoal();
    if (hasReachedGoal && !wasGoalReached_) {
        EmitGoalSnapBurst(goalCenter);
    }
    wasGoalReached_ = hasReachedGoal;

    // 3. ルート軌跡パーティクル放出
    if (hasReachedGoal) {
        EmitCompletedRouteParticles(isPlayPhase);
    } else if (routeMgr_->IsDrawing() || routeMgr_->GetRawPoints().size() >= kMinPolylinePoints) {
        EmitDrawingRouteParticles(isPlayPhase);
    } else {
        lastRawPointCount_ = routeMgr_->GetRawPoints().size();
    }
}

void RouteRendererScript::EmitAreaCircleParticles(
    const Vector3& center,
    float radius,
    const Vector4& color,
    bool isGoal,
    bool isPlayPhase
) {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    const float alphaScale = isPlayPhase ? kPlayParticleAlphaScale : kDrawParticleAlphaBase;

    // 円周輪郭粒子（Play開始時は即消去せず、透明度を滑らかに下げて見えなくなったら放出停止）
    if (perimeterFadeAlpha_ > kMinVisibleFadeAlpha) {
        if (auto* perimeterPool = effectMgr->GetEffect(ZonePerimeterEffectSetting::kEffectName)) {
            const float rimAlpha = kDrawParticleAlphaBase * perimeterFadeAlpha_;
            const float angleStep = kTwoPi / static_cast<float>(kCircleDrawEmitCount);
            EffectPlayParam param;
            param.scale = { kCircleDrawScale, kCircleDrawScale, kCircleDrawScale };

            for (int i = 0; i < kCircleDrawEmitCount; ++i) {
                const float angle = circleOrbitAngle_ + angleStep * static_cast<float>(i);
                param.position = {
                    center.x + radius * std::cos(angle),
                    center.y,
                    center.z + radius * std::sin(angle)
                };
                const bool isBrightCore = ((i % kCircleCoreModulo) == 0);
                param.colorOverride = isBrightCore
                    ? BlendWhite(color, kCircleCoreWhiteBlend, rimAlpha)
                    : Vector4{ color.x, color.y, color.z, color.w * rimAlpha };
                perimeterPool->EmitAt(1, param);
            }

            // 中心の明るいランドマーク核も同一フェードで滑らかに消去
            EffectPlayParam coreParam;
            coreParam.position = center;
            coreParam.scale = { kAreaCenterCoreScale, kAreaCenterCoreScale, kAreaCenterCoreScale };
            coreParam.colorOverride = BlendWhite(color, kAreaCenterCoreWhiteBlend, rimAlpha);
            perimeterPool->EmitAt(1, coreParam);
        }
    }

    // 立ち昇るウィスプ光の柱（スタート・ゴール双方を俯瞰から即座に識別可能にする）
    const int wispInterval = isGoal
        ? (isPlayPhase ? kGoalWispFrameIntervalPlay : kGoalWispFrameIntervalDraw)
        : (isPlayPhase ? kStartWispFrameIntervalPlay : kStartWispFrameIntervalDraw);
    if ((emitFrameCounter_ % wispInterval) == 0) {
        if (auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName)) {
            const float angleMul = isGoal ? kGoalBeaconAngleMultiplier : kStartBeaconAngleMultiplier;
            const float wispAngle = circleOrbitAngle_ * angleMul;
            const float wispRadius = radius * kAreaWispCenterRatio;
            const float wispScale = (isGoal ? kGoalWispScale : kStartWispScale)
                * (isPlayPhase ? kPlayParticleScaleMul : kOne);
            const float extraRiseVel = isGoal ? kGoalWispExtraRiseVel : kStartWispExtraRiseVel;

            EffectPlayParam param;
            param.position = {
                center.x + wispRadius * std::cos(wispAngle),
                center.y,
                center.z + wispRadius * std::sin(wispAngle)
            };
            param.scale = { wispScale, wispScale, wispScale };
            param.colorOverride = isPlayPhase
                ? Vector4{ color.x, color.y, color.z, color.w * alphaScale }
                : BlendWhite(color, kCircleCoreWhiteBlend, alphaScale);
            if (!isPlayPhase) {
                param.velocityOverride = { kZero, extraRiseVel, kZero };
            }
            wispPool->EmitAt(1, param);
        }
    }

    // 3Dゲート専用パーティクル（門柱・アーチ・ポータルカーテン・頂上ビーコン・敷居）を Draw/Play 常時放出
    if (showGateModels_) {
        EmitGateParticles(center, color, isGoal, isPlayPhase);
    }

    // スタート／ゴール双方に周期的な拡散リング波紋を展開（Play中も目標＆出発点の脈動を継続）
    const int waveInterval = isPlayPhase ? kAreaWaveFrameIntervalPlay : kAreaWaveFrameInterval;
    const int waveFrame = isGoal ? emitFrameCounter_ : (emitFrameCounter_ + kStartWavePhaseOffset);
    if ((waveFrame % waveInterval) == 0) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            const float waveAlpha = isPlayPhase ? kAreaWaveAlphaPlay : kAreaWaveAlpha;
            EffectPlayParam param;
            param.position = { center.x, kGoalWaveElevation, center.z };
            param.scale = { radius, radius, kOne };
            param.colorOverride = BlendWhite(color, kCircleCoreWhiteBlend, waveAlpha);
            ringPool->EmitAt(1, param);
        }
    }
}

void RouteRendererScript::EmitGateParticles(
    const Vector3& center,
    const Vector4& color,
    bool isGoal,
    bool isPlayPhase
) {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName);
    auto* dustPool = effectMgr->GetEffect(RoutePathEffectSetting::kEffectName);
    if (!wispPool && !dustPool) return;

    const float towerX = (isGoal ? kGoalTowerBeaconX : kStartTowerBeaconX) * gateScale_;
    const float pillarInnerX = towerX - kGatePillarInnerOffset * gateScale_;
    const float pillarTopY = (isGoal ? kGoalTowerBeaconY : kStartTowerBeaconY) * gateScale_;
    const float towerWispY = (isGoal ? kGoalTowerWispY : kStartTowerWispY) * gateScale_;
    const float archY = (isGoal ? kGoalGlowSignY : kStartGlowSignY) * gateScale_;
    const float baseY = kGatePillarBaseY * gateScale_;
    const float pillarHeight = (std::max)(kOne, pillarTopY - baseY);
    const float gateAlpha = isPlayPhase ? kGateArchGlowAlphaPlay : kGateArchGlowAlphaDraw;
    const float sideSigns[kGoalBeaconTowerCount] = { -kOne, kOne };

    // 1. 左右門柱の内側面に沿って下から上へ立ち昇るエネルギー流（TPS視界の高さで常時視認可能）
    const float rawPhase = std::fmod(circleOrbitAngle_ * kGatePillarPhaseSpeed, kTwoPi);
    const float normPhaseL = rawPhase / kTwoPi;
    const float normPhaseR = std::fmod(normPhaseL + kHalf, kOne);
    const float pillarPhases[kGoalBeaconTowerCount] = { normPhaseL, normPhaseR };

    for (size_t i = 0; i < kGoalBeaconTowerCount; ++i) {
        const float px = center.x + sideSigns[i] * pillarInnerX;
        const float py = baseY + pillarHeight * pillarPhases[i];

        if (wispPool) {
            EffectPlayParam pillarWisp;
            pillarWisp.position = { px, py, center.z };
            pillarWisp.scale = { kGatePillarWispScale, kGatePillarWispScale, kGatePillarWispScale };
            pillarWisp.velocityOverride = { kZero, kGatePillarRiseVel, kZero };
            pillarWisp.colorOverride = BlendWhite(color, kGateGlowWhiteBlend, gateAlpha);
            wispPool->EmitAt(1, pillarWisp);
        }

        if (dustPool) {
            const float dustPy = baseY + pillarHeight * (kOne - pillarPhases[i]);
            EffectPlayParam pillarDust;
            pillarDust.position = { px, dustPy, center.z };
            pillarDust.scale = { kGatePillarDustScale, kGatePillarDustScale, kGatePillarDustScale };
            pillarDust.velocityOverride = { kZero, kGatePillarRiseVel * kHalf, kZero };
            pillarDust.colorOverride = BlendWhite(color, kGateCoreWhiteBlend, gateAlpha);
            dustPool->EmitAt(1, pillarDust);
        }
    }

    // 2. ゲート敷居ライン（門の下端 X=-4.45m〜+4.45m）から立ち昇る明るいエネルギー粒子
    if (wispPool) {
        const float sweepX = std::sin(circleOrbitAngle_ * kGateThresholdPhaseSpeed)
            * kGateThresholdHalfWidth * gateScale_;
        EffectPlayParam thresholdParam;
        thresholdParam.position = { center.x + sweepX, kGateThresholdY * gateScale_, center.z };
        thresholdParam.scale = { kGateThresholdScale, kGateThresholdScale, kGateThresholdScale };
        thresholdParam.velocityOverride = { kZero, kGateThresholdRiseVel, kZero };
        thresholdParam.colorOverride = BlendWhite(color, kGateGlowWhiteBlend, gateAlpha);
        wispPool->EmitAt(1, thresholdParam);
    }

    // 3. アーチ発光帯から門の開口空間へ降り注ぐポータルカーテン粒子（プレイヤーの目線を通過）
    if (wispPool && (emitFrameCounter_ % kGateCurtainFrameInterval) == 0) {
        const float angleMul = isGoal ? kGoalBeaconAngleMultiplier : kStartBeaconAngleMultiplier;
        const float curtainX = std::sin(circleOrbitAngle_ * angleMul) * kGateArchParticleHalfWidth * gateScale_;
        const float curtainAlpha = isPlayPhase ? kGateArchCurtainAlphaPlay : kGateArchCurtainAlphaDraw;

        EffectPlayParam curtainParam;
        curtainParam.scale = { kGateArchCurtainScale, kGateArchCurtainScale, kGateArchCurtainScale };
        curtainParam.velocityOverride = { kZero, kGateArchCurtainDriftY, kZero };
        curtainParam.colorOverride = BlendWhite(color, kGateCoreWhiteBlend, curtainAlpha);

        curtainParam.position = { center.x + curtainX, archY, center.z };
        wispPool->EmitAt(1, curtainParam);

        curtainParam.position = { center.x - curtainX, archY, center.z };
        wispPool->EmitAt(1, curtainParam);
    }

    // 4. 左右頂上ビーコン灯の常時フレア＆立ち昇る光の柱
    if (wispPool && (emitFrameCounter_ % kGateTowerFlareFrameInterval) == 0) {
        const float flareScale = isGoal ? kGateTowerFlareScaleGoal : kGateTowerFlareScaleStart;
        const float flareRiseVel = isGoal ? kGateTowerFlareRiseVelGoal : kGateTowerFlareRiseVelStart;

        EffectPlayParam towerParam;
        towerParam.scale = { flareScale, flareScale, flareScale };
        towerParam.velocityOverride = { kZero, flareRiseVel, kZero };
        towerParam.colorOverride = BlendWhite(color, kGateCoreWhiteBlend, gateAlpha);

        for (size_t i = 0; i < kGoalBeaconTowerCount; ++i) {
            towerParam.position = { center.x + sideSigns[i] * towerX, towerWispY, center.z };
            wispPool->EmitAt(1, towerParam);
        }
    }
}

void RouteRendererScript::EmitDrawingRouteParticles(bool isPlayPhase) {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    const auto& rawPoints = routeMgr_->GetRawPoints();
    if (rawPoints.size() < kMinPolylinePoints) {
        lastRawPointCount_ = rawPoints.size();
        return;
    }

    const float alphaScale = isPlayPhase ? kPlayParticleAlphaScale : kDrawParticleAlphaBase;
    const float scaleMul = isPlayPhase ? kPlayParticleScaleMul : kOne;

    // 1. 描いた軌道全体へ均等に発光ダスト粒子を放出（長大線でも上限を超えないようストライド自動調整）
    if (auto* pathPool = effectMgr->GetEffect(RoutePathEffectSetting::kEffectName)) {
        const size_t minStride = (std::max)(
            static_cast<size_t>(kDrawingFrameStride),
            (rawPoints.size() + kMaxDrawingEmitsPerFrame - 1) / kMaxDrawingEmitsPerFrame);
        const size_t startOffset = static_cast<size_t>(emitFrameCounter_) % minStride;

        EffectPlayParam param;
        const float ptScale = kDrawingTrailScale * scaleMul;
        param.scale = { ptScale, ptScale, ptScale };

        for (size_t i = startOffset; i < rawPoints.size(); i += minStride) {
            const Vector3& pt = rawPoints[i];
            const bool isDanger = MapRendererScript::IsInsideBuilding(pt);
            const Vector4& baseCol = isDanger ? dangerPathColor_ : drawingPathColor_;
            param.position = { pt.x, pt.y + kParticleElevation, pt.z };
            param.colorOverride = { baseCol.x, baseCol.y, baseCol.z, baseCol.w * alphaScale };
            pathPool->EmitAt(1, param);
        }

        // ドラッグ中の先端コアを明るく輝かせる
        if (routeMgr_->IsDrawing()) {
            const Vector3& tip = rawPoints.back();
            const bool tipDanger = MapRendererScript::IsInsideBuilding(tip);
            const Vector4& tipBase = tipDanger ? dangerPathColor_ : drawingPathColor_;
            const float coreScale = kDrawingTipCoreScale * scaleMul;
            param.position = { tip.x, tip.y + kParticleElevation, tip.z };
            param.scale = { coreScale, coreScale, coreScale };
            param.colorOverride = BlendWhite(tipBase, kDrawingTipWhiteBlend, alphaScale);
            pathPool->EmitAt(1, param);
        }
    }

    // 2. 新しい手書き点が追加されたフレームは先端から軽快な火花を弾けさせる
    if (rawPoints.size() > lastRawPointCount_) {
        if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
            const Vector3& tip = rawPoints.back();
            const bool tipDanger = MapRendererScript::IsInsideBuilding(tip);
            const Vector4& sparkBase = tipDanger ? dangerPathColor_ : drawingPathColor_;

            EffectPlayParam sparkParam;
            sparkParam.position = { tip.x, tip.y + kParticleElevation, tip.z };
            sparkParam.scale = { kDrawingTipSparkScale, kDrawingTipSparkScale, kDrawingTipSparkScale };
            sparkParam.colorOverride = BlendWhite(sparkBase, kDrawingTipWhiteBlend, kOne);
            sparkPool->EmitAt(kDrawingTipSparkCount, sparkParam);
        }
    }
    lastRawPointCount_ = rawPoints.size();
}

void RouteRendererScript::EmitCompletedRouteParticles(bool isPlayPhase) {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    auto* pathPool = effectMgr->GetEffect(RoutePathEffectSetting::kEffectName);
    if (!pathPool) return;

    const float totalDist = routeMgr_->GetTotalDistance();
    if (totalDist <= kZero) return;

    const float alphaScale = isPlayPhase ? kPlayParticleAlphaScale : kDrawParticleAlphaBase;

    // 1. 確定ルート全長に沿ったベース導光粒子
    const float sampleSpacing = isPlayPhase ? kCompletedSampleSpacingPlay : kCompletedSampleSpacingDraw;
    const size_t totalSamples = (std::max)(static_cast<size_t>(1), static_cast<size_t>(totalDist / sampleSpacing));
    const size_t stride = (std::max)(
        static_cast<size_t>(kCompletedFrameStride),
        (totalSamples + kMaxCompletedEmitsPerFrame - 1) / kMaxCompletedEmitsPerFrame);
    const size_t startOffset = static_cast<size_t>(emitFrameCounter_) % stride;

    const float baseScale = isPlayPhase ? kCompletedBaseScalePlay : kCompletedBaseScaleDraw;
    EffectPlayParam baseParam;
    baseParam.scale = { baseScale, baseScale, baseScale };

    for (size_t i = startOffset; i <= totalSamples; i += stride) {
        const float dist = (std::min)(totalDist, static_cast<float>(i) * sampleSpacing);
        const Vector3 pos = routeMgr_->GetPositionAtDistance(dist);
        const bool isDanger = MapRendererScript::IsInsideBuilding(pos);
        const Vector4& baseCol = isDanger ? dangerPathColor_ : completedPathColor_;

        baseParam.position = { pos.x, pos.y + kParticleElevation, pos.z };
        baseParam.colorOverride = {
            baseCol.x, baseCol.y, baseCol.z,
            baseCol.w * alphaScale * kCompletedBaseAlphaMul
        };
        pathPool->EmitAt(1, baseParam);
    }

    // 2. スタート → ゴール方向へ流れ続ける光パルス（方向性フローストリーム）
    const float pulseSpacing = isPlayPhase ? kFlowPulseSpacingPlay : kFlowPulseSpacingDraw;
    const float flowSpeed = isPlayPhase ? kFlowSpeedPlay : kFlowSpeedDraw;
    flowDistanceOffset_ += flowSpeed;
    if (flowDistanceOffset_ >= pulseSpacing) {
        flowDistanceOffset_ -= pulseSpacing;
    }

    const float pulseScale = isPlayPhase ? kFlowPulseScalePlay : kFlowPulseScaleDraw;
    EffectPlayParam pulseParam;
    pulseParam.scale = { pulseScale, pulseScale, pulseScale };

    for (float dist = flowDistanceOffset_; dist <= totalDist; dist += pulseSpacing) {
        const Vector3 pos = routeMgr_->GetPositionAtDistance(dist);
        const Vector3 tangent = routeMgr_->GetTangentAtDistance(dist);
        const bool isDanger = MapRendererScript::IsInsideBuilding(pos);
        const Vector4& baseCol = isDanger ? dangerPathColor_ : completedPathColor_;

        pulseParam.position = { pos.x, pos.y + kParticleElevation + kFlowPulseElevationOffset, pos.z };
        pulseParam.velocityOverride = {
            tangent.x * kFlowPulseForwardVel,
            kZero,
            tangent.z * kFlowPulseForwardVel
        };
        pulseParam.colorOverride = BlendWhite(baseCol, kFlowPulseWhiteBlend, alphaScale);
        pathPool->EmitAt(1, pulseParam);
    }
}

void RouteRendererScript::EmitGoalSnapBurst(const Vector3& goalCenter) {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
        EffectPlayParam sparkParam;
        sparkParam.position = goalCenter;
        sparkParam.scale = { kGoalSnapSparkScale, kGoalSnapSparkScale, kGoalSnapSparkScale };
        sparkParam.colorOverride = BlendWhite(completedPathColor_, kFlowPulseWhiteBlend, kOne);
        sparkPool->EmitAt(kGoalSnapSparkCount, sparkParam);

        // ゴールゲート左右鉄塔頂上からも達成スパークを同時発火
        if (showGateModels_) {
            const float towerX = kGoalTowerBeaconX * gateScale_;
            const float towerY = kGoalTowerWispY * gateScale_;
            sparkParam.position = { goalCenter.x - towerX, towerY, goalCenter.z };
            sparkPool->EmitAt(kGoalSnapSparkCount / 2, sparkParam);
            sparkParam.position = { goalCenter.x + towerX, towerY, goalCenter.z };
            sparkPool->EmitAt(kGoalSnapSparkCount / 2, sparkParam);
        }
    }

    if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
        const float ringRadius = routeMgr_->GetAreaRadius() * kGoalSnapRingScaleMul;
        EffectPlayParam ringParam;
        ringParam.position = { goalCenter.x, kGoalWaveElevation, goalCenter.z };
        ringParam.scale = { ringRadius, ringRadius, kOne };
        ringParam.colorOverride = {
            completedPathColor_.x, completedPathColor_.y, completedPathColor_.z, kGoalSnapRingAlpha
        };
        ringPool->EmitAt(1, ringParam);
    }
}

void RouteRendererScript::EnsureGateVisuals() {
    if (!startGateModel_) {
        startGateModel_ = std::make_unique<ModelObject>();
        startGateModel_->SetAutoRegisterHierarchy(false);
        startGateModel_->Initialize(kHalfLambertLightingMode);
        startGateModel_->SetColor(kGateModelTint);
    }
    if (!goalGateModel_) {
        goalGateModel_ = std::make_unique<ModelObject>();
        goalGateModel_->SetAutoRegisterHierarchy(false);
        goalGateModel_->Initialize(kHalfLambertLightingMode);
        goalGateModel_->SetColor(kGateModelTint);
    }
    if (!startGlowSign_) {
        startGlowSign_ = std::make_unique<CubeObject>();
        startGlowSign_->SetAutoRegisterHierarchy(false);
        startGlowSign_->Initialize(kUnlitLightingMode);
    }
    if (!goalGlowSign_) {
        goalGlowSign_ = std::make_unique<CubeObject>();
        goalGlowSign_->SetAutoRegisterHierarchy(false);
        goalGlowSign_->Initialize(kUnlitLightingMode);
    }
    for (size_t i = 0; i < kGoalBeaconTowerCount; ++i) {
        if (!startBeaconCubes_[i]) {
            startBeaconCubes_[i] = std::make_unique<CubeObject>();
            startBeaconCubes_[i]->SetAutoRegisterHierarchy(false);
            startBeaconCubes_[i]->Initialize(kUnlitLightingMode);
        }
        if (!goalBeaconCubes_[i]) {
            goalBeaconCubes_[i] = std::make_unique<CubeObject>();
            goalBeaconCubes_[i]->SetAutoRegisterHierarchy(false);
            goalBeaconCubes_[i]->Initialize(kUnlitLightingMode);
        }
    }
}

void RouteRendererScript::DrawStartAndGoalGates(bool isPlayPhase) {
    if (!showGateModels_ || !routeMgr_) return;
    EnsureGateVisuals();

    const float startZ = routeMgr_->GetCurrentAreaStartZ();
    const float goalZ = routeMgr_->GetCurrentAreaGoalZ();
    const Vector3 uniformScale = { gateScale_, gateScale_, gateScale_ };
    const float pulseWave = kGateBeaconPulseBase
        + kGateBeaconPulseAmp * (kHalf + kHalf * std::sin(circleOrbitAngle_ * kGateBeaconPulseFreq));

    // 1. スタートゲート本体（錆鋼鉄アーチ）＋無照明エメラルド発光サインバー
    if (startGateModel_) {
        startGateModel_->SetPosition({ kZero, kZero, startZ });
        startGateModel_->SetRotate({ kZero, kZero, kZero });
        startGateModel_->SetScale(uniformScale);
        startGateModel_->SetColor(kGateModelTint);
        startGateModel_->Update();
        startGateModel_->Draw(kStartGateModelKey, kGateAtlasTextureKey);
    }
    const float startDimMul = isPlayPhase ? kStartGlowPlayDimMul : kOne;
    Vector4 startGlowCol = BlendWhite(startCircleColor_, kGateGlowWhiteBlend, kOne);
    startGlowCol.x *= startDimMul * pulseWave;
    startGlowCol.y *= startDimMul * pulseWave;
    startGlowCol.z *= startDimMul * pulseWave;

    if (startGlowSign_) {
        startGlowSign_->SetPosition({ kZero, kStartGlowSignY * gateScale_, startZ });
        startGlowSign_->SetRotate({ kZero, kZero, kZero });
        startGlowSign_->SetScale({
            kStartGlowSignScale.x * gateScale_,
            kStartGlowSignScale.y * gateScale_,
            kStartGlowSignScale.z * gateScale_
        });
        startGlowSign_->SetColor(startGlowCol);
        startGlowSign_->Update();
        startGlowSign_->Draw(kDefaultTextureKey);
    }

    const float sideSign[kGoalBeaconTowerCount] = { -kOne, kOne };
    for (size_t i = 0; i < kGoalBeaconTowerCount; ++i) {
        if (!startBeaconCubes_[i]) continue;
        startBeaconCubes_[i]->SetPosition({
            sideSign[i] * kStartTowerBeaconX * gateScale_,
            kStartTowerBeaconY * gateScale_,
            startZ
        });
        startBeaconCubes_[i]->SetRotate({ kZero, kZero, kZero });
        startBeaconCubes_[i]->SetScale({
            kStartTowerBeaconScale.x * gateScale_,
            kStartTowerBeaconScale.y * gateScale_,
            kStartTowerBeaconScale.z * gateScale_
        });
        startBeaconCubes_[i]->SetColor(startGlowCol);
        startBeaconCubes_[i]->Update();
        startBeaconCubes_[i]->Draw(kDefaultTextureKey);
    }

    // 2. ゴールゲート本体（重装甲ツイン鉄塔ポータル）＋無照明クリムゾン発光サイン＆左右警告ビーコン灯
    if (goalGateModel_) {
        goalGateModel_->SetPosition({ kZero, kZero, goalZ });
        goalGateModel_->SetRotate({ kZero, kZero, kZero });
        goalGateModel_->SetScale(uniformScale);
        goalGateModel_->SetColor(kGateModelTint);
        goalGateModel_->Update();
        goalGateModel_->Draw(kGoalGateModelKey, kGateAtlasTextureKey);
    }
    const float goalDimMul = isPlayPhase ? kGoalGlowPlayDimMul : kOne;
    Vector4 goalGlowCol = BlendWhite(goalCircleColor_, kGateGlowWhiteBlend, kOne);
    goalGlowCol.x *= goalDimMul * pulseWave;
    goalGlowCol.y *= goalDimMul * pulseWave;
    goalGlowCol.z *= goalDimMul * pulseWave;

    if (goalGlowSign_) {
        goalGlowSign_->SetPosition({ kZero, kGoalGlowSignY * gateScale_, goalZ });
        goalGlowSign_->SetRotate({ kZero, kZero, kZero });
        goalGlowSign_->SetScale({
            kGoalGlowSignScale.x * gateScale_,
            kGoalGlowSignScale.y * gateScale_,
            kGoalGlowSignScale.z * gateScale_
        });
        goalGlowSign_->SetColor(goalGlowCol);
        goalGlowSign_->Update();
        goalGlowSign_->Draw(kDefaultTextureKey);
    }

    for (size_t i = 0; i < kGoalBeaconTowerCount; ++i) {
        if (!goalBeaconCubes_[i]) continue;
        goalBeaconCubes_[i]->SetPosition({
            sideSign[i] * kGoalTowerBeaconX * gateScale_,
            kGoalTowerBeaconY * gateScale_,
            goalZ
        });
        goalBeaconCubes_[i]->SetRotate({ kZero, kZero, kZero });
        goalBeaconCubes_[i]->SetScale({
            kGoalTowerBeaconScale.x * gateScale_,
            kGoalTowerBeaconScale.y * gateScale_,
            kGoalTowerBeaconScale.z * gateScale_
        });
        goalBeaconCubes_[i]->SetColor(goalGlowCol);
        goalBeaconCubes_[i]->Update();
        goalBeaconCubes_[i]->Draw(kDefaultTextureKey);
    }
}

void RouteRendererScript::Draw() {
    if (!routeMgr_) return;

    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    const bool isPlayPhase =
        (phaseCtrl && phaseCtrl->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);

    // スタート／ゴール 3Dゲートモデル描画（不透明描画のため深度フォグ・フラッシュライトが自然に適用）
    DrawStartAndGoalGates(isPlayPhase);

    // 補助ガイド線（DrawRoute 中のみ任意表示。既定はパーティクル＋ゲートモデル表現）
    if (enableParticleVisuals_ && (!showGuideLinesInDrawRoute_ || isPlayPhase)) {
        return;
    }

    size_t lineIdx = 0;
    const float startZ = routeMgr_->GetCurrentAreaStartZ();
    const float goalZ = routeMgr_->GetCurrentAreaGoalZ();
    const float radius = routeMgr_->GetAreaRadius();
    const float alpha = enableParticleVisuals_ ? guideLineAlpha_ : kOne;

    Vector4 startCol = { startCircleColor_.x, startCircleColor_.y, startCircleColor_.z, startCircleColor_.w * alpha };
    Vector4 goalCol = { goalCircleColor_.x, goalCircleColor_.y, goalCircleColor_.z, goalCircleColor_.w * alpha };
    Vector4 compCol = { completedPathColor_.x, completedPathColor_.y, completedPathColor_.z, completedPathColor_.w * alpha };
    Vector4 drawCol = { drawingPathColor_.x, drawingPathColor_.y, drawingPathColor_.z, drawingPathColor_.w * alpha };

    const Vector3 startCenter = { kZero, kGroundYOffset, startZ };
    DrawCircle(startCenter, radius, startCol, circleThickness_, lineIdx);

    const Vector3 goalCenter = { kZero, kGroundYOffset, goalZ };
    DrawCircle(goalCenter, radius, goalCol, circleThickness_, lineIdx);

    if (routeMgr_->HasReachedGoal()) {
        const auto& pathPoints = routeMgr_->GetPathPoints();
        std::vector<Vector3> renderPoints = DownsamplePoints(pathPoints, kRenderMinSpacing);
        DrawPolyline(renderPoints, compCol, completedPathThickness_, lineIdx);
    } else if (routeMgr_->IsDrawing() || !routeMgr_->GetRawPoints().empty()) {
        const auto& rawPoints = routeMgr_->GetRawPoints();
        DrawPolyline(rawPoints, drawCol, drawingPathThickness_, lineIdx);
    }
}

// 地面とのZファイティング防止オフセットを適用して折れ線を描画
void RouteRendererScript::DrawPolyline(
    const std::vector<Vector3>& points,
    const Vector4& color,
    float thickness,
    size_t& linePoolIdx
) {
    if (points.size() < kMinPolylinePoints) return;

    for (size_t i = 0; i < points.size() - 1; ++i) {
        Vector3 p1 = points[i];
        Vector3 p2 = points[i + 1];
        p1.y += kGroundYOffset;
        p2.y += kGroundYOffset;

        LineObject* line = GetOrCreateLine(linePoolIdx++);
        line->SetStartPoint(p1);
        line->SetEndPoint(p2);
        line->SetThickness(thickness);
        line->SetColor(color);
        line->Update();
        line->Draw(kDefaultTextureKey);
    }
}

// 3D円弧を kCircleSegments 分割の多角形近似で描画
void RouteRendererScript::DrawCircle(
    const Vector3& center,
    float radius,
    const Vector4& color,
    float thickness,
    size_t& linePoolIdx
) {
    const float angleStep = kTwoPi / static_cast<float>(kCircleSegments);

    for (int i = 0; i < kCircleSegments; ++i) {
        const float a1 = static_cast<float>(i) * angleStep;
        const float a2 = static_cast<float>(i + 1) * angleStep;

        const Vector3 p1 = {
            center.x + radius * std::cos(a1),
            center.y,
            center.z + radius * std::sin(a1)
        };
        const Vector3 p2 = {
            center.x + radius * std::cos(a2),
            center.y,
            center.z + radius * std::sin(a2)
        };

        LineObject* line = GetOrCreateLine(linePoolIdx++);
        line->SetStartPoint(p1);
        line->SetEndPoint(p2);
        line->SetThickness(thickness);
        line->SetColor(color);
        line->Update();
        line->Draw(kDefaultTextureKey);
    }
}

// ラインプールから取得（サイズ超過時は動的拡張）
LineObject* RouteRendererScript::GetOrCreateLine(size_t index) {
    if (index >= linePool_.size()) {
        auto newLine = std::make_unique<LineObject>();
        newLine->SetAutoRegisterHierarchy(false);
        newLine->Initialize(kUnlitLightingMode);
        linePool_.push_back(std::move(newLine));
    }
    return linePool_[index].get();
}

// 始点・終点を保持して指定間隔未満の中間頂点を間引く
std::vector<Vector3> RouteRendererScript::DownsamplePoints(
    const std::vector<Vector3>& points,
    float minSpacing
) const {
    if (points.size() <= kMinPolylinePoints) return points;

    std::vector<Vector3> sampled;
    sampled.reserve(points.size());
    sampled.push_back(points.front());

    const float minSpacingSq = minSpacing * minSpacing;
    for (size_t i = 1; i < points.size() - 1; ++i) {
        const float dx = points[i].x - sampled.back().x;
        const float dz = points[i].z - sampled.back().z;
        if (dx * dx + dz * dz >= minSpacingSq) {
            sampled.push_back(points[i]);
        }
    }
    sampled.push_back(points.back());
    return sampled;
}

void RouteRendererScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.3f, 0.9f, 1.0f, 1.0f };
    ImGui::TextColored(kHeaderColor, "【ルート可視化レンダラー設定】");
    ImGui::Separator();

    ImGui::Checkbox("パーティクル表現を有効化##RouteParticles", &enableParticleVisuals_);
    ImGui::Checkbox("スタート／ゴール 3Dゲートを表示##RouteGateModels", &showGateModels_);
    if (showGateModels_) {
        ImGui::DragFloat("3Dゲート全体スケール##RouteGateScale", &gateScale_, kGateScaleDragSpeed, kGateScaleMin, kGateScaleMax);
    }
    ImGui::Checkbox("DrawRoute中に補助ガイド線を併用##RouteGuideLines", &showGuideLinesInDrawRoute_);

    if (!enableParticleVisuals_ || showGuideLinesInDrawRoute_) {
        ImGui::DragFloat("補助ガイド不透明度", &guideLineAlpha_, kAlphaDragSpeed, kAlphaMin, kAlphaMax);
        ImGui::DragFloat("完成ルート線幅", &completedPathThickness_, kThicknessDragSpeed, kThicknessMin, kThicknessMax);
        ImGui::DragFloat("描画中ルート線幅", &drawingPathThickness_, kThicknessDragSpeed, kThicknessMin, kThicknessMax);
        ImGui::DragFloat("サークル枠線幅", &circleThickness_, kThicknessDragSpeed, kThicknessMin, kThicknessMax);
    }

    ImGui::ColorEdit4("完成ルート色", &completedPathColor_.x);
    ImGui::ColorEdit4("描画中ルート色", &drawingPathColor_.x);
    ImGui::ColorEdit4("建物接触警告色", &dangerPathColor_.x);
    ImGui::ColorEdit4("スタート円色", &startCircleColor_.x);
    ImGui::ColorEdit4("ゴール円色", &goalCircleColor_.x);

    ImGui::Text("補助ラインプール数: %zu 本", linePool_.size());
#endif
}
