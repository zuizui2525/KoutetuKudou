#include "Scripts/Enemy/EnemySpawnZoneVisualScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteHudScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/TextRenderer2DComponent.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/3d/Cylinder/CylinderObject.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemySpawnZoneVisualScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr int kUnlitLightingMode = 0;

    constexpr float kDiscInnerRadiusRatio = 0.0f;
    constexpr float kRingInnerRadiusRatio = 0.88f;
    constexpr float kRingZBias = 0.005f;
    constexpr float kRotationSpeed = 0.015f;
    constexpr float kUnitBaseRadius = 1.0f;
    constexpr float kUnitBaseHeight = 1.0f;
    constexpr float kDefaultTextFontSize = 20.0f;
    constexpr float kTextOutlineWidth = 2.5f;
    constexpr Vector4 kTextOutlineColor = { 0.0f, 0.0f, 0.0f, 0.95f };

    constexpr float kWaveInnerRadiusRatio = 0.88f;
    constexpr float kRisingInnerRadiusRatio = 0.90f;
    constexpr float kWaveZBias = 0.015f;
    constexpr float kEnemyWaveBaseSpeed = 0.014f;
    constexpr float kEnemyWaveCountSpeedBoost = 0.003f;
    constexpr float kEnemyBossWaveSpeedBonus = 0.008f;
    constexpr float kEnemyWaveStartScaleRatio = 0.15f;
    constexpr float kEnemyRisingBaseHeight = 2.0f;
    constexpr float kEnemyRisingCountHeightStep = 0.45f;
    constexpr float kEnemyBossRisingHeight = 4.5f;
    constexpr float kEnemyRisingStartScale = 0.72f;
    constexpr float kEnemyRisingEndScale = 1.05f;
    constexpr float kWaveAlphaPeak = 0.78f;
    constexpr float kRisingAlphaPeak = 0.72f;
    constexpr float kHalfCycleOffset = 0.5f;
    constexpr float kCylinderSoftAlphaRatio = 0.45f;
    constexpr float kCylinderSoftHeightCountRatio = 0.6f;
    constexpr float kDiscAlphaMultiplier = 0.65f;
    constexpr float kPlayDiscAlphaRatio = 0.52f;
    constexpr float kPlayDiscFadeStartDist = 16.0f;
    constexpr float kPlayDiscFadeEndDist = 74.0f;
    constexpr float kSmoothstepMulA = 3.0f;
    constexpr float kSmoothstepMulB = 2.0f;
    constexpr float kPlayDarknessAlphaScale = 0.72f;
    constexpr float kTwoPi = std::numbers::pi_v<float> * 2.0f;

    // 敵スポーン円パーティクル演出定数（DrawRoute＆Play近距離で一目で分かる強調仕様）
    constexpr float kParticleElevation = 0.14f;
    constexpr float kWaveRingElevation = 0.08f;
    constexpr float kPerimeterOrbitSpeedMul = 3.8f;
    constexpr float kPerimeterRadiusToCountMul = 1.05f;
    constexpr int kMinPerimeterEmitDraw = 7;
    constexpr int kMaxPerimeterEmitDraw = 12;
    constexpr float kPerimeterScaleDraw = 2.35f;
    constexpr float kPerimeterBossScaleDraw = 2.80f;
    constexpr float kPerimeterCoreWhiteBlend = 0.42f;
    constexpr int kPerimeterCoreModulo = 2;
    constexpr float kPerimeterDrawAlpha = 0.95f;
    constexpr float kPlayPerimeterFadeOutSpeed = 0.035f;
    constexpr float kPlayPerimeterFadeInSpeed = 0.080f;

    // 円内フロア危険オーラ＆中心コア粒子定数（DrawRoute中のみ放出）
    constexpr float kCenterCoreScaleDraw = 2.40f;
    constexpr float kCenterCoreBossScaleDraw = 2.95f;
    constexpr float kCenterCoreWhiteBlend = 0.50f;
    constexpr int kInnerFloorEmitDraw = 2;
    constexpr float kInnerFloorScaleDraw = 1.65f;
    constexpr float kInnerFloorAlphaRatio = 0.72f;
    constexpr float kInnerFloorMaxRadiusRatio = 0.85f;
    constexpr float kInnerFloorAngleStep = 1.919862f;

    // 立ち昇る霊気ウィスプ＆ホバービーコン柱定数
    constexpr int kWispIntervalPlay = 3;
    constexpr int kWispBossIntervalPlay = 2;
    constexpr int kWispCountNormalDraw = 2;
    constexpr int kWispCountBossDraw = 3;
    constexpr int kWispCountHeavyBonus = 1;
    constexpr int kWispHeavyCountThreshold = 3;
    constexpr float kWispScaleDraw = 1.90f;
    constexpr float kWispBossScaleDraw = 2.50f;
    constexpr float kWispScalePlay = 1.25f;
    constexpr float kWispBaseExtraRiseDraw = 1.25f;
    constexpr float kWispCountRiseBonus = 0.40f;
    constexpr float kWispBossExtraRiseVel = 3.20f;
    constexpr float kWispHoverExtraRiseVel = 5.20f;
    constexpr int kWispHoverBurstCount = 4;
    constexpr float kWispHoverScaleMul = 1.45f;
    constexpr float kWispRadialMinRatio = 0.15f;
    constexpr float kWispRadialSpanRatio = 0.85f;
    constexpr float kWispAngleGoldenStep = 2.3999632f; // 黄金角 (rad) で偏りなく円内分散
    constexpr float kWispRadialHashMul = 0.6180339f;

    // 拡散波紋リングパーティクル定数
    constexpr float kWaveParticleAlphaDraw = 0.88f;
    constexpr float kWaveParticleAlphaPlay = 0.65f;
    constexpr float kWaveParticleHoverAlpha = 0.96f;

    // 2Dミニマップ／3D上空IFFタグ ホバー連動ビーコン発光定数
    constexpr float kHoverPulseFrequency = 8.0f;
    constexpr float kHoverWhiteBlendDisc = 0.48f;
    constexpr float kHoverWhiteBlendRing = 0.72f;
    constexpr float kHoverWhiteBlendCylinder = 0.52f;
    constexpr float kHoverRingPulseScaleAmp = 0.07f;
    constexpr float kHoverDiscAlphaBoost = 1.45f;
    constexpr float kHoverCylinderAlphaBoost = 2.00f;
    constexpr float kHoverCylinderHeightMul = 2.60f;
    constexpr float kHoverRisingHeightMul = 1.80f;
    constexpr float kMaxHoverAlpha = 0.96f;

    Vector4 BlendTowardWhite(const Vector4& color, float whiteRatio, float alphaMul) {
        return {
            color.x + (kOne - color.x) * whiteRatio,
            color.y + (kOne - color.y) * whiteRatio,
            color.z + (kOne - color.z) * whiteRatio,
            (std::min)(kMaxHoverAlpha, color.w * alphaMul)
        };
    }

    const std::string kAlphaPsoKey = "Object3D_Alpha";
    const std::string kWhiteTexKey = "white";
    constexpr const char* kPlayerObjectName = "Player";
}

EnemySpawnZoneVisualScript::EnemySpawnZoneVisualScript()
    : ScriptComponent("EnemySpawnZoneVisualScript") {
}

EnemySpawnZoneVisualScript::~EnemySpawnZoneVisualScript() {
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
    groundDisc_.reset();
    groundRing_.reset();
    expandWaveRing_.reset();
    risingAuraRing_.reset();
    warningCylinder_.reset();
}

void EnemySpawnZoneVisualScript::Awake() {
    triggerFadeAlpha_ = kFullVisibleAlpha;
    playPerimeterFadeAlpha_ = kFullVisibleAlpha;
    visualRotationAngle_ = kZero;
    waveAnimPhase_ = kZero;
    emitFrameCounter_ = 0;
    EnsureVisuals();
}

void EnemySpawnZoneVisualScript::Start() {
    ResolveReferences();
    EnsureVisuals();
}

void EnemySpawnZoneVisualScript::ResolveReferences() {
    if (!spawnPoint_ && owner_) {
        spawnPoint_ = owner_->GetComponent<EnemySpawnPointScript>();
    }
}

bool EnemySpawnZoneVisualScript::ShouldFadeOutOnPlay() const {
    if (!spawnPoint_ || !spawnPoint_->HasTriggered()) {
        return false;
    }

    // 円形侵入トリガーの地点は、自機が円に入って発火した直後にフェードアウトする
    if (spawnPoint_->IsUseCircleRadiusTrigger()) {
        return true;
    }

    // 遠距離ライン出現（ボマー等）は、発火直後に消さず自機がスポーン地点を通過するまで表示を維持する
    if (!owner_) {
        return true;
    }
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) {
        return true;
    }

    const float spawnZ = owner_->GetPosition().z;
    for (const auto& obj : scene->GetGameObjects()) {
        if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
            return obj->GetPosition().z >= (spawnZ + kRemoteZonePassMarginZ);
        }
    }
    return false;
}

bool EnemySpawnZoneVisualScript::ResolveIsGamePlayPhase(int& outActiveArea) const {
    auto* gamePhase = GamePhaseControllerScript::GetInstance();
    outActiveArea = gamePhase ? gamePhase->GetCurrentArea() : 0;
    if (gamePhase) {
        return (gamePhase->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
    }
    if (owner_) {
        auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
        if (scene && scene->GetDirector()) {
            if (auto* phaseCtrl = scene->GetDirector()->GetScript<GamePhaseControllerScript>()) {
                outActiveArea = phaseCtrl->GetCurrentArea();
                return (phaseCtrl->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
            }
        }
    }
    return false;
}

void EnemySpawnZoneVisualScript::OnUpdate() {
    ResolveReferences();

    visualRotationAngle_ += kRotationSpeed;
    if (visualRotationAngle_ >= kTwoPi) {
        visualRotationAngle_ -= kTwoPi;
    }

    int count = spawnPoint_ ? spawnPoint_->GetCount() : 1;
    bool isBoss = spawnPoint_ ? spawnPoint_->IsBoss() : false;

    float waveSpeed = kEnemyWaveBaseSpeed + static_cast<float>(count) * kEnemyWaveCountSpeedBoost;
    if (isBoss) {
        waveSpeed += kEnemyBossWaveSpeedBonus;
    }
    waveAnimPhase_ += waveSpeed;
    bool didWaveWrap = false;
    if (waveAnimPhase_ >= kWaveCycleMax) {
        waveAnimPhase_ -= kWaveCycleMax;
        didWaveWrap = true;
    }

    if (ShouldFadeOutOnPlay() && triggerFadeAlpha_ > kZero) {
        triggerFadeAlpha_ = (std::max)(kZero, triggerFadeAlpha_ - kTriggerFadeOutSpeed);
    }

    if (!showHazardZone_ || !enableParticleVisuals_ || !spawnPoint_ || !owner_) {
        return;
    }

    auto* gamePhase = GamePhaseControllerScript::GetInstance();
    if (gamePhase && gamePhase->IsLevelUpChoosing()) {
        return;
    }
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        if (areaClear->IsClearing()) {
            return;
        }
    }

    int activeArea = 0;
    const bool isGamePlay = ResolveIsGamePlayPhase(activeArea);
    if (isGamePlay) {
        playPerimeterFadeAlpha_ = (std::max)(kZero, playPerimeterFadeAlpha_ - kPlayPerimeterFadeOutSpeed);
    } else {
        playPerimeterFadeAlpha_ = (std::min)(kFullVisibleAlpha, playPerimeterFadeAlpha_ + kPlayPerimeterFadeInSpeed);
    }
    if (spawnPoint_->GetTargetArea() != activeArea) {
        return;
    }

    emitFrameCounter_++;
    EmitHazardZoneParticles(isGamePlay, didWaveWrap);
}

void EnemySpawnZoneVisualScript::EmitHazardZoneParticles(bool isGamePlay, bool didWaveWrap) {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr || !spawnPoint_ || !owner_) return;

    const bool hasTriggered = spawnPoint_->HasTriggered();
    if (isGamePlay && hasTriggered && triggerFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    const bool isRemoteTriggeredActive =
        (isGamePlay && hasTriggered && !spawnPoint_->IsUseCircleRadiusTrigger() && !ShouldFadeOutOnPlay());
    float fadeMul = isRemoteTriggeredActive
        ? kTriggeredRemoteAlphaRatio
        : ((isGamePlay && hasTriggered) ? triggerFadeAlpha_ : kFullVisibleAlpha);
    if (isGamePlay) {
        fadeMul *= kPlayDarknessAlphaScale;
    }
    if (fadeMul <= kMinVisibleAlpha) {
        return;
    }

    const Vector3 ownerPos = owner_->GetPosition();
    const float effectiveRadius = spawnPoint_->GetEffectiveRadius();
    const auto theme = spawnPoint_->GetVisualColorTheme();
    const bool isBoss = spawnPoint_->IsBoss();
    const int count = spawnPoint_->GetCount();

    bool isHoveredOnHud = false;
    if (!isGamePlay) {
        if (auto* drawHud = DrawRouteHudScript::GetInstance()) {
            isHoveredOnHud = (drawHud->GetHoveredSpawnPoint() == spawnPoint_);
        }
    }

    const Vector4 baseColor = isGamePlay ? theme.ringPlay : theme.ringEditor;
    const float orbitAngle = visualRotationAngle_ * kPerimeterOrbitSpeedMul;

    // 1. 円周境界リング粒子＋円内フロア危険オーラ＆中心コア（Play開始時は透明度を滑らかに下げて自然消滅）
    if (playPerimeterFadeAlpha_ > kMinVisibleAlpha) {
        if (auto* perimeterPool = effectMgr->GetEffect(ZonePerimeterEffectSetting::kEffectName)) {
            const float rimFadeMul = fadeMul * playPerimeterFadeAlpha_;
            const int radiusDrivenCount = static_cast<int>(std::round(effectiveRadius * kPerimeterRadiusToCountMul));
            const int emitCount = std::clamp(radiusDrivenCount, kMinPerimeterEmitDraw, kMaxPerimeterEmitDraw);

            const float baseScale = isBoss ? kPerimeterBossScaleDraw : kPerimeterScaleDraw;
            const float hoverScaleMul = isHoveredOnHud ? (kOne + kHoverRingPulseScaleAmp) : kOne;
            const float finalScale = baseScale * hoverScaleMul;

            const float angleStep = kTwoPi / static_cast<float>(emitCount);
            EffectPlayParam param;
            param.scale = { finalScale, finalScale, finalScale };

            for (int i = 0; i < emitCount; ++i) {
                const float angle = orbitAngle + angleStep * static_cast<float>(i);
                param.position = {
                    ownerPos.x + effectiveRadius * std::cos(angle),
                    kParticleElevation,
                    ownerPos.z + effectiveRadius * std::sin(angle)
                };
                Vector4 col = { baseColor.x, baseColor.y, baseColor.z, kPerimeterDrawAlpha * rimFadeMul };
                if (isHoveredOnHud) {
                    col = BlendTowardWhite(col, kHoverWhiteBlendRing, kHoverDiscAlphaBoost);
                } else if ((i % kPerimeterCoreModulo) == 0) {
                    col = BlendTowardWhite(col, kPerimeterCoreWhiteBlend, kOne);
                }
                param.colorOverride = col;
                perimeterPool->EmitAt(1, param);
            }

            // 中心警戒コア粒子（危険ゾーンの中心位置を明確に強調）
            const float coreScale = (isBoss ? kCenterCoreBossScaleDraw : kCenterCoreScaleDraw) * hoverScaleMul;
            EffectPlayParam coreParam;
            coreParam.position = { ownerPos.x, kParticleElevation, ownerPos.z };
            coreParam.scale = { coreScale, coreScale, coreScale };
            Vector4 coreCol = { theme.textColor.x, theme.textColor.y, theme.textColor.z, kPerimeterDrawAlpha * rimFadeMul };
            coreParam.colorOverride = BlendTowardWhite(
                coreCol,
                isHoveredOnHud ? kHoverWhiteBlendRing : kCenterCoreWhiteBlend,
                isHoveredOnHud ? kHoverDiscAlphaBoost : kOne);
            perimeterPool->EmitAt(1, coreParam);

            // 円内フロア危険オーラ粒子（面として危険エリアを視覚強調）
            EffectPlayParam floorParam;
            floorParam.scale = { kInnerFloorScaleDraw, kInnerFloorScaleDraw, kInnerFloorScaleDraw };
            Vector4 floorCol = {
                baseColor.x, baseColor.y, baseColor.z,
                kPerimeterDrawAlpha * kInnerFloorAlphaRatio * rimFadeMul
            };
            if (isHoveredOnHud) {
                floorCol = BlendTowardWhite(floorCol, kHoverWhiteBlendDisc, kHoverDiscAlphaBoost);
            }
            floorParam.colorOverride = floorCol;

            for (int i = 0; i < kInnerFloorEmitDraw; ++i) {
                const float seq = static_cast<float>(emitFrameCounter_ * kInnerFloorEmitDraw + i);
                const float angle = seq * kInnerFloorAngleStep + orbitAngle;
                const float frac = std::fmod(seq * kWispRadialHashMul, kOne);
                const float dist = effectiveRadius * kInnerFloorMaxRadiusRatio * std::sqrt(frac);
                floorParam.position = {
                    ownerPos.x + dist * std::cos(angle),
                    kParticleElevation,
                    ownerPos.z + dist * std::sin(angle)
                };
                perimeterPool->EmitAt(1, floorParam);
            }
        }
    }

    // 2. 立ち昇る霊気ウィスプ＆ホバー連動高高度ビーコン柱
    const int wispInterval = isGamePlay
        ? (isBoss ? kWispBossIntervalPlay : kWispIntervalPlay)
        : 1;
    if ((emitFrameCounter_ % wispInterval) == 0) {
        if (auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName)) {
            int wispCount = 1;
            if (isHoveredOnHud) {
                wispCount = kWispHoverBurstCount;
            } else if (!isGamePlay) {
                wispCount = isBoss ? kWispCountBossDraw : kWispCountNormalDraw;
                if (!isBoss && count >= kWispHeavyCountThreshold) {
                    wispCount += kWispCountHeavyBonus;
                }
            }

            const float wispScale = (isGamePlay
                ? kWispScalePlay
                : (isBoss ? kWispBossScaleDraw : kWispScaleDraw))
                * (isHoveredOnHud ? kWispHoverScaleMul : kOne);
            const float extraRiseVel = isHoveredOnHud
                ? kWispHoverExtraRiseVel
                : (isGamePlay
                    ? (isBoss ? kWispBaseExtraRiseDraw : kZero)
                    : (kWispBaseExtraRiseDraw
                        + (isBoss ? kWispBossExtraRiseVel : kZero)
                        + static_cast<float>(count) * kWispCountRiseBonus));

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
                const float dist = effectiveRadius * radialRatio;

                wispParam.position = {
                    ownerPos.x + dist * std::cos(angle),
                    kParticleElevation,
                    ownerPos.z + dist * std::sin(angle)
                };
                Vector4 wispCol = {
                    theme.textColor.x, theme.textColor.y, theme.textColor.z,
                    kPerimeterDrawAlpha * fadeMul
                };
                if (isHoveredOnHud) {
                    wispCol = BlendTowardWhite(wispCol, kHoverWhiteBlendRing, kHoverCylinderAlphaBoost);
                } else if (!isGamePlay && (i % kPerimeterCoreModulo) == 0) {
                    wispCol = BlendTowardWhite(wispCol, kPerimeterCoreWhiteBlend, kOne);
                }
                wispParam.colorOverride = wispCol;
                wispPool->EmitAt(1, wispParam);
            }
        }
    }

    // 3. 外向き拡散ソナー波紋リング（waveAnimPhase_ の 1 周期ごとに放出）
    if (didWaveWrap) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            EffectPlayParam ringParam;
            ringParam.position = { ownerPos.x, kWaveRingElevation, ownerPos.z };
            ringParam.scale = { effectiveRadius, effectiveRadius, kOne };
            const float ringAlpha = isHoveredOnHud
                ? kWaveParticleHoverAlpha
                : ((isGamePlay ? kWaveParticleAlphaPlay : kWaveParticleAlphaDraw) * fadeMul);
            Vector4 ringCol = { baseColor.x, baseColor.y, baseColor.z, ringAlpha };
            if (isHoveredOnHud) {
                ringCol = BlendTowardWhite(ringCol, kHoverWhiteBlendRing, kOne);
            }
            ringParam.colorOverride = ringCol;
            ringPool->EmitAt(1, ringParam);
        }
    }
}

void EnemySpawnZoneVisualScript::EnsureVisuals() {
    constexpr float kHalfPi = std::numbers::pi_v<float> * kHalf;

    if (!groundDisc_) {
        groundDisc_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kDiscInnerRadiusRatio);
        groundDisc_->SetAutoRegisterHierarchy(false);
        groundDisc_->Initialize(kUnlitLightingMode);
        groundDisc_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!groundRing_) {
        groundRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kRingInnerRadiusRatio);
        groundRing_->SetAutoRegisterHierarchy(false);
        groundRing_->Initialize(kUnlitLightingMode);
        groundRing_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!expandWaveRing_) {
        expandWaveRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kWaveInnerRadiusRatio);
        expandWaveRing_->SetAutoRegisterHierarchy(false);
        expandWaveRing_->Initialize(kUnlitLightingMode);
        expandWaveRing_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!risingAuraRing_) {
        risingAuraRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kRisingInnerRadiusRatio);
        risingAuraRing_->SetAutoRegisterHierarchy(false);
        risingAuraRing_->Initialize(kUnlitLightingMode);
        risingAuraRing_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!warningCylinder_) {
        warningCylinder_ = std::make_unique<CylinderObject>();
        warningCylinder_->SetAutoRegisterHierarchy(false);
        warningCylinder_->SetRadius(kUnitBaseRadius);
        warningCylinder_->SetHeight(kUnitBaseHeight);
        warningCylinder_->SetSubdivision(kCylinderSubdivisions);
        warningCylinder_->Initialize(kUnlitLightingMode);
    }

    if (owner_ && !text2D_) {
        text2D_ = owner_->GetComponent<TextRenderer2DComponent>();
        if (!text2D_) {
            text2D_ = owner_->AddComponent<TextRenderer2DComponent>();
        }
        if (text2D_) {
            text2D_->SetFontSize(kDefaultTextFontSize);
            text2D_->SetOutlineEnabled(true);
            text2D_->SetOutlineColor(kTextOutlineColor);
            text2D_->SetOutlineWidth(kTextOutlineWidth);
            text2D_->SetScreenSpace(true);
        }
    }
}

void EnemySpawnZoneVisualScript::UpdateVisuals(bool isGamePlay) {
    if (!owner_ || !spawnPoint_) return;
    EnsureVisuals();

    Vector3 ownerPos = owner_->GetPosition();
    constexpr float kHalfPi = std::numbers::pi_v<float> * kHalf;

    float effectiveRadius = spawnPoint_->GetEffectiveRadius();
    auto theme = spawnPoint_->GetVisualColorTheme();
    bool isBoss = spawnPoint_->IsBoss();
    int count = spawnPoint_->GetCount();
    bool hasTriggered = spawnPoint_->HasTriggered();
    bool isRemoteTriggeredActive = (isGamePlay && hasTriggered && !spawnPoint_->IsUseCircleRadiusTrigger() && !ShouldFadeOutOnPlay());
    float fadeMul = isRemoteTriggeredActive
        ? kTriggeredRemoteAlphaRatio
        : ((isGamePlay && hasTriggered) ? triggerFadeAlpha_ : kFullVisibleAlpha);
    if (isGamePlay) {
        fadeMul *= kPlayDarknessAlphaScale;
    }

    // DrawRoute 中の2Dミニマップ／3D上空タグホバー連動判定
    bool isHoveredOnHud = false;
    if (!isGamePlay) {
        if (auto* drawHud = DrawRouteHudScript::GetInstance()) {
            isHoveredOnHud = (drawHud->GetHoveredSpawnPoint() == spawnPoint_);
        }
    }
    const float hoverPulse = isHoveredOnHud
        ? (kHalf + kHalf * std::sin(visualRotationAngle_ * kHoverPulseFrequency))
        : kZero;
    const float hoverRingScale = isHoveredOnHud ? (kOne + kHoverRingPulseScaleAmp * hoverPulse) : kOne;

    // 1. 地面塗りつぶし円盤
    if (groundDisc_) {
        groundDisc_->SetPosition({ ownerPos.x, kGroundRingElevation, ownerPos.z });
        groundDisc_->SetScale({ effectiveRadius, effectiveRadius, kOne });
        groundDisc_->SetRotate({ kHalfPi, kZero, kZero });

        Vector4 discColor = isGamePlay ? theme.discPlay : theme.discEditor;
        discColor.w *= kDiscAlphaMultiplier * fadeMul;
        if (isHoveredOnHud) {
            discColor = BlendTowardWhite(discColor, kHoverWhiteBlendDisc, kHoverDiscAlphaBoost);
        }
        groundDisc_->SetColor(discColor);
        groundDisc_->Update();
    }

    // 2. 地面外周リング
    if (groundRing_) {
        groundRing_->SetPosition({ ownerPos.x, kGroundRingElevation + kRingZBias, ownerPos.z });
        groundRing_->SetScale({ effectiveRadius * hoverRingScale, effectiveRadius * hoverRingScale, kOne });
        groundRing_->SetRotate({ kHalfPi, kZero, kZero });

        Vector4 ringColor = isGamePlay ? theme.ringPlay : theme.ringEditor;
        ringColor.w *= fadeMul;
        if (isHoveredOnHud) {
            ringColor = BlendTowardWhite(ringColor, kHoverWhiteBlendRing, kHoverDiscAlphaBoost);
        }
        groundRing_->SetColor(ringColor);
        groundRing_->Update();
    }

    // 3. 外向き拡散ソナーリング
    if (expandWaveRing_) {
        float waveScale = effectiveRadius * (kEnemyWaveStartScaleRatio + (kOne - kEnemyWaveStartScaleRatio) * waveAnimPhase_);
        float waveAlpha = (kOne - waveAnimPhase_) * kWaveAlphaPeak * fadeMul;
        Vector4 waveColor = { theme.ringEditor.x, theme.ringEditor.y, theme.ringEditor.z, waveAlpha };
        if (isHoveredOnHud) {
            waveColor = BlendTowardWhite(waveColor, kHoverWhiteBlendRing, kHoverDiscAlphaBoost);
        }

        expandWaveRing_->SetPosition({ ownerPos.x, kGroundRingElevation + kWaveZBias, ownerPos.z });
        expandWaveRing_->SetScale({ waveScale * hoverRingScale, waveScale * hoverRingScale, kOne });
        expandWaveRing_->SetRotate({ kHalfPi, kZero, kZero });
        expandWaveRing_->SetColor(waveColor);
        expandWaveRing_->Update();
    }

    // 4. 湧き上がり浮上リング
    if (risingAuraRing_) {
        float risePhase = std::fmod(waveAnimPhase_ + kHalfCycleOffset, kWaveCycleMax);
        float maxRiseHeight = isBoss
            ? kEnemyBossRisingHeight
            : (kEnemyRisingBaseHeight + static_cast<float>(count) * kEnemyRisingCountHeightStep);
        if (isHoveredOnHud) {
            maxRiseHeight *= kHoverRisingHeightMul;
        }
        float riseY = kGroundRingElevation + risePhase * maxRiseHeight;
        float riseScale = effectiveRadius * (kEnemyRisingStartScale + (kEnemyRisingEndScale - kEnemyRisingStartScale) * risePhase);
        float riseAlpha = std::sin(risePhase * std::numbers::pi_v<float>) * kRisingAlphaPeak * fadeMul;
        Vector4 riseColor = { theme.textColor.x, theme.textColor.y, theme.textColor.z, riseAlpha };
        if (isHoveredOnHud) {
            riseColor = BlendTowardWhite(riseColor, kHoverWhiteBlendRing, kHoverDiscAlphaBoost);
        }

        risingAuraRing_->SetPosition({ ownerPos.x, riseY, ownerPos.z });
        risingAuraRing_->SetScale({ riseScale, riseScale, kOne });
        risingAuraRing_->SetRotate({ kHalfPi, kZero, kZero });
        risingAuraRing_->SetColor(riseColor);
        risingAuraRing_->Update();
    }

    // 5. 半透明オーラ円柱（DrawRoute / 待機時のみ・ホバー時は高高度ビーコン柱へ伸長強調）
    if (!isGamePlay && warningCylinder_) {
        float softHeight = isBoss
            ? kEnemyBossRisingHeight
            : (kEnemyRisingBaseHeight + static_cast<float>(count) * kEnemyRisingCountHeightStep * kCylinderSoftHeightCountRatio);
        Vector4 cylColor = theme.cylinderEditor;
        cylColor.w *= kCylinderSoftAlphaRatio;
        if (isHoveredOnHud) {
            softHeight *= kHoverCylinderHeightMul;
            cylColor = BlendTowardWhite(cylColor, kHoverWhiteBlendCylinder, kHoverCylinderAlphaBoost);
        }
        float halfHeight = softHeight * kHalf;

        warningCylinder_->SetPosition({ ownerPos.x, ownerPos.y + halfHeight + kGroundRingElevation, ownerPos.z });
        warningCylinder_->SetScale({ effectiveRadius, softHeight, effectiveRadius });
        warningCylinder_->SetRotate({ kZero, visualRotationAngle_, kZero });
        warningCylinder_->SetColor(cylColor);
        warningCylinder_->Update();
    }
}

void EnemySpawnZoneVisualScript::DrawVisuals(bool isGamePlay) {
    if (!showHazardZone_ || !spawnPoint_) return;

    if (isGamePlay && spawnPoint_->HasTriggered() && triggerFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    if (groundDisc_) {
        groundDisc_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (groundRing_) {
        groundRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (expandWaveRing_) {
        expandWaveRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (risingAuraRing_) {
        risingAuraRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (!isGamePlay && warningCylinder_) {
        warningCylinder_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
}

void EnemySpawnZoneVisualScript::UpdateText2D() {
    if (!text2D_) return;
    // 個別のTextRenderer2Dは非表示とし、DrawRoute中の3D上空IFF識別タグ描画は DrawRouteHudScript へ一本化
    text2D_->SetActive(false);
}

void EnemySpawnZoneVisualScript::Draw() {
    // 半透明補助メッシュ描画は全不透明3D描画後の DrawTransparent() で実行する
}

void EnemySpawnZoneVisualScript::UpdateAndDrawGroundDisc(bool isGamePlay) {
    if (!showHazardZone_ || !owner_ || !spawnPoint_) return;
    if (isGamePlay && spawnPoint_->HasTriggered() && triggerFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    EnsureVisuals();
    if (!groundDisc_) return;

    const Vector3 ownerPos = owner_->GetPosition();
    const float effectiveRadius = spawnPoint_->GetEffectiveRadius();
    const auto theme = spawnPoint_->GetVisualColorTheme();
    const bool hasTriggered = spawnPoint_->HasTriggered();
    const bool isRemoteTriggeredActive =
        (isGamePlay && hasTriggered && !spawnPoint_->IsUseCircleRadiusTrigger() && !ShouldFadeOutOnPlay());
    float fadeMul = isRemoteTriggeredActive
        ? kTriggeredRemoteAlphaRatio
        : ((isGamePlay && hasTriggered) ? triggerFadeAlpha_ : kFullVisibleAlpha);

    if (isGamePlay) {
        fadeMul *= kPlayDiscAlphaRatio;
        // 遠距離の地面円盤が暗闇に浮かないようカメラ距離に応じて滑らかに減衰させる
        if (auto* camMgr = CameraResource::GetCameraManager()) {
            if (auto* cam = camMgr->GetActiveCamera()) {
                const Vector3 camPos = cam->GetPosition();
                const float dx = ownerPos.x - camPos.x;
                const float dy = ownerPos.y - camPos.y;
                const float dz = ownerPos.z - camPos.z;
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
    if (!isGamePlay) {
        if (auto* drawHud = DrawRouteHudScript::GetInstance()) {
            isHoveredOnHud = (drawHud->GetHoveredSpawnPoint() == spawnPoint_);
        }
    }

    constexpr float kHalfPi = std::numbers::pi_v<float> * kHalf;
    Vector4 discColor = isGamePlay ? theme.discPlay : theme.discEditor;
    discColor.w *= kDiscAlphaMultiplier * fadeMul;
    if (isHoveredOnHud) {
        discColor = BlendTowardWhite(discColor, kHoverWhiteBlendDisc, kHoverDiscAlphaBoost);
    }

    groundDisc_->SetPosition({ ownerPos.x, kGroundRingElevation, ownerPos.z });
    groundDisc_->SetScale({ effectiveRadius, effectiveRadius, kOne });
    groundDisc_->SetRotate({ kHalfPi, kZero, kZero });
    groundDisc_->SetColor(discColor);
    groundDisc_->Update();
    groundDisc_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
}

void EnemySpawnZoneVisualScript::DrawTransparent() {
    ResolveReferences();
    if (!spawnPoint_) return;

    int activeArea = 0;
    const bool isGamePlay = ResolveIsGamePlayPhase(activeArea);
    if (spawnPoint_->GetTargetArea() != activeArea) {
        if (text2D_) {
            text2D_->SetActive(false);
        }
        return;
    }

    UpdateText2D();

    // パーティクル表現が有効な場合は、地面の半透明塗りつぶし円盤のみ描画（補助メッシュON時は全体描画）
    if (enableParticleVisuals_ && (!showGuideMeshInDrawRoute_ || isGamePlay)) {
        if (showGroundFillDisc_) {
            UpdateAndDrawGroundDisc(isGamePlay);
        }
        return;
    }

    UpdateVisuals(isGamePlay);
    DrawVisuals(isGamePlay);
}

void EnemySpawnZoneVisualScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.3f, 0.9f, 1.0f, 1.0f };
    constexpr float kMinCylinderH = 1.0f;
    constexpr float kMaxCylinderH = 15.0f;
    constexpr float kCylinderDragStep = 0.1f;

    ImGui::TextColored(kHeaderColor, "【スポーンゾーン3D可視化設定】");
    ImGui::Separator();
    ImGui::Checkbox("ゾーン可視化を表示##SpawnZoneShowHazard", &showHazardZone_);
    if (showHazardZone_) {
        ImGui::Checkbox("パーティクル表現を有効化##SpawnZoneParticles", &enableParticleVisuals_);
        ImGui::Checkbox("円内の地面塗りつぶしを表示##SpawnZoneGroundFill", &showGroundFillDisc_);
        ImGui::Checkbox("DrawRoute中に補助ガイドメッシュを併用##SpawnZoneGuideMesh", &showGuideMeshInDrawRoute_);
        if (!enableParticleVisuals_ || showGuideMeshInDrawRoute_) {
            ImGui::DragFloat(
                "シリンダー高さ##SpawnZoneCylHeight",
                &cylinderHeight_, kCylinderDragStep, kMinCylinderH, kMaxCylinderH, "%.1f m");
        }
        ImGui::TextDisabled("※DrawRoute中: 敵色塗りつぶし円＋パーティクル輪＆霊気柱で強調\n※Play中: 距離フェード連動の塗りつぶし円＋霊気パーティクル");
    }
#endif
}
