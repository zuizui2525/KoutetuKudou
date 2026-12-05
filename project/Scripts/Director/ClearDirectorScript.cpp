#include "Scripts/Director/ClearDirectorScript.h"
#include "Scripts/Director/Hud2DUtils.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/SceneTransitionManager.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include "Engine/Graphics/Objects/Light/Manager/LightManager.h"
#include "Engine/Graphics/PostProcess/PostProcess.h"
#include "Engine/Input/Input.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <Windows.h>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(ClearDirectorScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kTwoPi = 2.0f * kPi;
    constexpr float kDegToRad = kPi / 180.0f;
    constexpr float kFixedDeltaTime = 1.0f / 60.0f;
    constexpr size_t kImGuiBufferLength = 128;
    constexpr int kLeftMouseButton = 0;

    // 入力ガード・フェード定数
    constexpr float kInputGuardSec = 0.30f;
    constexpr float kFadeInSpeed = 0.022f;
    constexpr float kFadeVisibleEpsilon = 0.005f;
    constexpr int kMaxCursorRestoreTries = 16;

    // 緩やかな夜明け靄＆軽めビネット定数（暗闇からの解放感を演出）
    constexpr Vector3 kFogColor = { 0.012f, 0.022f, 0.036f };
    constexpr float kFogDensity = 0.86f;
    constexpr float kFogStart = 18.0f;
    constexpr float kFogEnd = 82.0f;
    constexpr float kBlurStart = 28.0f;
    constexpr float kBlurEnd = 80.0f;
    constexpr float kMaxBlurPx = 4.0f;
    constexpr float kVignetteScale = 15.5f;
    constexpr float kVignetteExponent = 0.82f;

    // シネマティックカメラ定数（ゴールゲートを緩やかに仰ぎ見る弧移動）
    constexpr float kGatePosZ = 16.0f;
    constexpr float kCamArcAmpX = 3.8f;
    constexpr float kCamArcFreqX = 0.18f;
    constexpr float kCamBaseY = 3.1f;
    constexpr float kCamBobAmpY = 0.35f;
    constexpr float kCamBobFreqY = 0.32f;
    constexpr float kCamBaseZ = -13.5f;
    constexpr float kCamDepthAmpZ = 1.8f;
    constexpr float kCamDepthFreqZ = 0.14f;
    constexpr Vector3 kCamLookTarget = { 0.0f, 5.4f, kGatePosZ };
    constexpr float kMinHorizDist = 0.001f;

    // 希望の動的ライト定数（ゴールゲート解放光2灯＋蒼白スポット1灯）
    constexpr Vector4 kHopeSpotColor = { 0.76f, 0.90f, 1.0f, 1.0f };
    constexpr float kHopeSpotIntensity = 1.65f;
    constexpr float kHopeSpotDistance = 72.0f;
    constexpr float kHopeSpotDecay = 1.15f;
    constexpr float kHopeSpotInnerDeg = 14.0f;
    constexpr float kHopeSpotOuterDeg = 32.0f;
    constexpr Vector3 kHopeSpotTarget = { 0.0f, 5.8f, kGatePosZ };

    constexpr Vector4 kGateEmeraldColor = { 0.32f, 1.0f, 0.72f, 1.0f };
    constexpr Vector4 kGateGoldColor = { 1.0f, 0.88f, 0.48f, 1.0f };
    constexpr float kGateFrontLightY = 6.2f;
    constexpr float kGateFrontOffsetZ = -2.4f;
    constexpr float kGateCrownLightY = 10.2f;
    constexpr float kGateCrownOffsetZ = 1.8f;
    constexpr float kGateFrontRadius = 32.0f;
    constexpr float kGateCrownRadius = 28.0f;
    constexpr float kGateLightDecay = 1.15f;
    constexpr float kGateFrontIntensity = 3.6f;
    constexpr float kGateCrownIntensity = 3.0f;
    constexpr float kGatePulseSpeed = 1.9f;
    constexpr float kGatePulseBase = 0.90f;
    constexpr float kGatePulseAmp = 0.10f;

    // ゴールゲート上昇光粒＆夜空の控えめ祝砲スパーク定数
    constexpr Vector4 kWispEmeraldColor = { 0.36f, 1.0f, 0.74f, 1.0f };
    constexpr Vector4 kWispGoldColor = { 1.0f, 0.88f, 0.46f, 1.0f };
    constexpr float kParticleWhiteBlend = 0.50f;
    constexpr float kParticleAlpha = 0.86f;
    constexpr float kOrbitSpeed = 0.042f;
    constexpr float kPillarX = 4.50f;
    constexpr float kPillarBaseY = 0.35f;
    constexpr float kPillarHeight = 8.40f;
    constexpr float kPillarRiseVel = 2.40f;
    constexpr float kPillarScale = 1.75f;
    constexpr float kTowerX = 5.05f;
    constexpr float kTowerY = 9.55f;
    constexpr float kTowerScale = 2.35f;
    constexpr float kTowerRiseVel = 3.30f;
    constexpr int kTowerInterval = 2;
    constexpr float kThresholdHalfW = 4.45f;
    constexpr float kThresholdY = 0.25f;
    constexpr float kThresholdScale = 1.50f;
    constexpr float kThresholdRiseVel = 1.50f;
    constexpr float kThresholdFreq = 2.6f;
    constexpr int kWaveInterval = 70;
    constexpr float kWaveY = 0.08f;
    constexpr float kWaveRadius = 7.0f;
    constexpr float kWaveAlpha = 0.52f;
    constexpr int kSparkIntervalFrames = 52;
    constexpr uint32_t kSkySparkCount = 12;
    constexpr float kSkySparkScale = 1.35f;
    constexpr float kSkySparkSpreadX = 11.0f;
    constexpr float kSkySparkBaseY = 12.0f;
    constexpr float kSkySparkSpanY = 4.5f;
    constexpr float kSkySparkZ = 24.0f;
    constexpr float kSkySparkPhaseMulX = 1.7f;
    constexpr float kSkySparkPhaseMulY = 2.3f;

    // 2D タイポグラフィ配置・カラー定数（枠・箱・横線なしの空間直置き）
    constexpr float kTitleFontSize = 76.0f;
    constexpr float kTitlePosY = 82.0f;
    constexpr float kPromptFontSize = 19.0f;
    constexpr float kPromptBottomMargin = 88.0f;
    constexpr float kPromptBlinkFreq = 2.5f;
    constexpr float kPromptAlphaBase = 0.58f;
    constexpr float kPromptAlphaAmp = 0.34f;
    constexpr float kTitleShadowOffsetX = 3.0f;
    constexpr float kTitleShadowOffsetY = 4.0f;
    constexpr float kPromptShadowOffsetX = 2.0f;
    constexpr float kPromptShadowOffsetY = 2.0f;

    constexpr Vector4 kBlackOpaque = { 0.0f, 0.0f, 0.0f, 1.0f };
    constexpr Vector4 kTitleShadowColor = { 0.0f, 0.0f, 0.0f, 0.76f };
    constexpr Vector4 kPromptShadowColor = { 0.0f, 0.0f, 0.0f, 0.70f };
    constexpr Vector4 kTitleGoldWhiteColor = { 0.98f, 0.94f, 0.80f, 0.98f };
    constexpr Vector4 kPromptWhiteColor = { 0.88f, 0.95f, 0.92f, 1.0f };

    constexpr const char* kFontJp = "Yu Gothic UI";
    constexpr const char* kFontEn = "Segoe UI";

    Vector4 BlendWhite(const Vector4& color, float ratio, float alpha) {
        return {
            color.x + (kOne - color.x) * ratio,
            color.y + (kOne - color.y) * ratio,
            color.z + (kOne - color.z) * ratio,
            alpha
        };
    }

    SpotLight MakeSpotLight(
        const Vector4& color,
        const Vector3& pos,
        const Vector3& dir,
        float intensity,
        float distance,
        float decay,
        float innerDeg,
        float outerDeg
    ) {
        SpotLight light{};
        light.color = color;
        light.position = pos;
        light.intensity = intensity;
        light.direction = Math::Normalize(dir);
        light.distance = distance;
        light.decay = decay;
        light.cosAngle = std::cos(outerDeg * kDegToRad);
        light.cosFalloffStart = std::cos(innerDeg * kDegToRad);
        light.padding = kZero;
        return light;
    }

    void EnsureCursorVisible() {
        constexpr int kTargetVisibleCount = 0;
        int currentCount = ShowCursor(TRUE);
        for (int i = 0; i < kMaxCursorRestoreTries && currentCount != kTargetVisibleCount; ++i) {
            if (currentCount < kTargetVisibleCount) {
                currentCount = ShowCursor(TRUE);
            } else {
                currentCount = ShowCursor(FALSE);
            }
        }
    }
}

ClearDirectorScript::ClearDirectorScript()
    : ScriptComponent("ClearDirectorScript") {
}

ClearDirectorScript::~ClearDirectorScript() {
    CleanupSceneEffects();
}

void ClearDirectorScript::Start() {
    elapsedSec_ = kZero;
    orbitPhase_ = kZero;
    sceneFadeInAlpha_ = SceneTransitionManager::GetInstance()->IsTransitioning() ? kZero : kOne;
    emitFrameCounter_ = 0;
    nextSparkFrame_ = kSparkIntervalFrames / 2;
    isSceneActive_ = true;
    isTransitionRequested_ = false;

    EnsureCursorVisible();

    if (auto* effectMgr = EffectManager::GetInstance()) {
        effectMgr->ClearEffect(RoutePathEffectSetting::kEffectName);
        effectMgr->ClearEffect(RouteSparkEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZonePerimeterEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZoneWispEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZoneBurstRingEffectSetting::kEffectName);
        effectMgr->SetDistanceFade(kFogStart, kFogEnd, kOne);
    }

    if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
        postProcess->SetClearColorMode(PostClearColorMode::Black);
        postProcess->SetRadialBlurActive(false);
        postProcess->SetVignetteActive(true);
        postProcess->SetVignetteScale(kVignetteScale);
        postProcess->SetVignetteExponent(kVignetteExponent);
        postProcess->SetDepthFogBlurActive(true);
        postProcess->SetDepthFogBlurParams(
            kFogColor, kFogDensity, kFogStart, kFogEnd, kBlurStart, kBlurEnd, kMaxBlurPx, kOne);
    }

    UpdateCameraMotion();
}

void ClearDirectorScript::OnDestroy() {
    CleanupSceneEffects();
}

void ClearDirectorScript::CleanupSceneEffects() {
    if (!isSceneActive_) return;
    isSceneActive_ = false;

    if (auto* lightMgr = LightResource::GetLightManager()) {
        lightMgr->ClearDynamicLights();
    }
    if (auto* effectMgr = EffectManager::GetInstance()) {
        effectMgr->SetDistanceFade(kZero, kOne, kZero);
        effectMgr->ClearEffect(RoutePathEffectSetting::kEffectName);
        effectMgr->ClearEffect(RouteSparkEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZoneWispEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZoneBurstRingEffectSetting::kEffectName);
    }
    if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
        postProcess->SetDepthFogBlurActive(false);
        postProcess->SetVignetteActive(false);
    }
}

void ClearDirectorScript::OnUpdate() {
    elapsedSec_ += kFixedDeltaTime;
    if (sceneFadeInAlpha_ > kZero) {
        sceneFadeInAlpha_ = (std::max)(kZero, sceneFadeInAlpha_ - kFadeInSpeed);
    }

    if (!isTransitionRequested_ && elapsedSec_ >= kInputGuardSec) {
        auto input = InputResource::GetInput();
        if (input) {
            if (input->Trigger(DIK_R)) {
                isTransitionRequested_ = true;
                SceneManager::GetInstance()->ChangeScene(retrySceneName_);
                return;
            }
            if (input->Trigger(DIK_SPACE) || input->MouseTrigger(kLeftMouseButton)) {
                isTransitionRequested_ = true;
                SceneManager::GetInstance()->ChangeScene(nextSceneName_);
                return;
            }
        }
    }

    orbitPhase_ += kOrbitSpeed;
    if (orbitPhase_ >= kTwoPi) {
        orbitPhase_ -= kTwoPi;
    }
    emitFrameCounter_++;

    UpdateCameraMotion();
    EmitVictoryParticles();
}

void ClearDirectorScript::OnLateUpdate() {
    SubmitSceneLights();
}

void ClearDirectorScript::UpdateCameraMotion() {
    auto* camMgr = CameraResource::GetCameraManager();
    if (!camMgr) return;
    auto* cam = camMgr->GetActiveCamera();
    if (!cam) return;

    const float cx = std::sin(elapsedSec_ * kCamArcFreqX) * kCamArcAmpX;
    const float cy = kCamBaseY + std::sin(elapsedSec_ * kCamBobFreqY) * kCamBobAmpY;
    const float cz = kCamBaseZ + std::sin(elapsedSec_ * kCamDepthFreqZ) * kCamDepthAmpZ;
    cam->SetPosition({ cx, cy, cz });

    const Vector3 toTarget = {
        kCamLookTarget.x - cx,
        kCamLookTarget.y - cy,
        kCamLookTarget.z - cz
    };
    const float distXZ = (std::max)(kMinHorizDist, std::sqrt(toTarget.x * toTarget.x + toTarget.z * toTarget.z));
    const float yaw = std::atan2(toTarget.x, toTarget.z);
    const float pitch = -std::atan2(toTarget.y, distXZ);
    cam->SetRotation({ pitch, yaw, kZero });
}

void ClearDirectorScript::EmitVictoryParticles() {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName);
    auto* dustPool = effectMgr->GetEffect(RoutePathEffectSetting::kEffectName);
    const float sideSigns[2] = { -kOne, kOne };

    // 1. ゴールゲート左右門柱に沿う穏やかな希望の光粒
    const float normPhaseL = orbitPhase_ / kTwoPi;
    const float normPhaseR = std::fmod(normPhaseL + kHalf, kOne);
    const float phases[2] = { normPhaseL, normPhaseR };
    for (int i = 0; i < 2; ++i) {
        const float px = sideSigns[i] * kPillarX;
        const float py = kPillarBaseY + kPillarHeight * phases[i];
        if (wispPool) {
            EffectPlayParam p;
            p.position = { px, py, kGatePosZ };
            p.scale = { kPillarScale, kPillarScale, kPillarScale };
            p.velocityOverride = { kZero, kPillarRiseVel, kZero };
            p.colorOverride = BlendWhite(kWispEmeraldColor, kParticleWhiteBlend, kParticleAlpha);
            wispPool->EmitAt(1, p);
        }
        if (dustPool) {
            const float dustY = kPillarBaseY + kPillarHeight * (kOne - phases[i]);
            EffectPlayParam d;
            d.position = { px, dustY, kGatePosZ };
            d.scale = { kPillarScale, kPillarScale, kPillarScale };
            d.velocityOverride = { kZero, kPillarRiseVel * kHalf, kZero };
            d.colorOverride = BlendWhite(kWispGoldColor, kParticleWhiteBlend, kParticleAlpha);
            dustPool->EmitAt(1, d);
        }
    }

    // 2. ゲート敷居から立ち昇る柔らかな光粒
    if (wispPool) {
        const float sweepX = std::sin(orbitPhase_ * kThresholdFreq) * kThresholdHalfW;
        EffectPlayParam t;
        t.position = { sweepX, kThresholdY, kGatePosZ };
        t.scale = { kThresholdScale, kThresholdScale, kThresholdScale };
        t.velocityOverride = { kZero, kThresholdRiseVel, kZero };
        t.colorOverride = BlendWhite(kWispEmeraldColor, kParticleWhiteBlend, kParticleAlpha);
        wispPool->EmitAt(1, t);
    }

    // 3. 左右鉄塔頂上からの黄金上昇柱
    if (wispPool && (emitFrameCounter_ % kTowerInterval) == 0) {
        EffectPlayParam b;
        b.scale = { kTowerScale, kTowerScale, kTowerScale };
        b.velocityOverride = { kZero, kTowerRiseVel, kZero };
        b.colorOverride = BlendWhite(kWispGoldColor, kParticleWhiteBlend, kParticleAlpha);
        for (int i = 0; i < 2; ++i) {
            b.position = { sideSigns[i] * kTowerX, kTowerY, kGatePosZ };
            wispPool->EmitAt(1, b);
        }
    }

    // 4. ゲート足元の静かな拡散リング
    if ((emitFrameCounter_ % kWaveInterval) == 0) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            EffectPlayParam r;
            r.position = { kZero, kWaveY, kGatePosZ };
            r.scale = { kWaveRadius, kWaveRadius, kOne };
            r.colorOverride = BlendWhite(kWispEmeraldColor, kParticleWhiteBlend, kWaveAlpha);
            ringPool->EmitAt(1, r);
        }
    }

    // 5. ゲート奥上空に控えめに開く金銀スパーク（過剰な花火ではなく余韻のある祝光）
    if (emitFrameCounter_ >= nextSparkFrame_) {
        nextSparkFrame_ = emitFrameCounter_ + kSparkIntervalFrames;
        if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
            const float sx = std::sin(elapsedSec_ * kSkySparkPhaseMulX) * kSkySparkSpreadX;
            const float sy = kSkySparkBaseY + (kHalf + kHalf * std::sin(elapsedSec_ * kSkySparkPhaseMulY)) * kSkySparkSpanY;
            EffectPlayParam s;
            s.position = { sx, sy, kSkySparkZ };
            s.scale = { kSkySparkScale, kSkySparkScale, kSkySparkScale };
            s.colorOverride = BlendWhite(kWispGoldColor, kParticleWhiteBlend, kOne);
            sparkPool->EmitAt(kSkySparkCount, s);
        }
    }
}

void ClearDirectorScript::SubmitSceneLights() {
    auto* lightMgr = LightResource::GetLightManager();
    if (!lightMgr) return;
    lightMgr->ClearDynamicLights();

    // 1. カメラ側からゴールゲートと廃墟通りを静かに照らす希望の蒼白スポットライト
    Vector3 spotOrigin = { kZero, kCamBaseY, kCamBaseZ };
    if (auto* camMgr = CameraResource::GetCameraManager()) {
        if (auto* cam = camMgr->GetActiveCamera()) {
            spotOrigin = cam->GetPosition();
        }
    }
    const Vector3 spotDir = {
        kHopeSpotTarget.x - spotOrigin.x,
        kHopeSpotTarget.y - spotOrigin.y,
        kHopeSpotTarget.z - spotOrigin.z
    };
    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kHopeSpotColor, spotOrigin, spotDir,
        kHopeSpotIntensity, kHopeSpotDistance, kHopeSpotDecay,
        kHopeSpotInnerDeg, kHopeSpotOuterDeg));

    // 2. ゴールゲート正面（エメラルド）＆頭頂（ゴールド）の解放ポイントライト2灯
    const float pulse = kGatePulseBase + kGatePulseAmp * (kHalf + kHalf * std::sin(elapsedSec_ * kGatePulseSpeed));

    PointLight gateFront{};
    gateFront.color = kGateEmeraldColor;
    gateFront.position = { kZero, kGateFrontLightY, kGatePosZ + kGateFrontOffsetZ };
    gateFront.intensity = kGateFrontIntensity * pulse;
    gateFront.radius = kGateFrontRadius;
    gateFront.decay = kGateLightDecay;
    lightMgr->AddDynamicPointLight(gateFront);

    PointLight gateCrown{};
    gateCrown.color = kGateGoldColor;
    gateCrown.position = { kZero, kGateCrownLightY, kGatePosZ + kGateCrownOffsetZ };
    gateCrown.intensity = kGateCrownIntensity * pulse;
    gateCrown.radius = kGateCrownRadius;
    gateCrown.decay = kGateLightDecay;
    lightMgr->AddDynamicPointLight(gateCrown);
}

void ClearDirectorScript::Draw() {
    // 3D廃墟・ゴールゲート・パーティクルは Scene::Draw() 側で一括描画
}

void ClearDirectorScript::Draw2D() {
    if (!is2DInitialized_) {
        Init2DObjects();
    }
    RenderVictoryHUD();
}

void ClearDirectorScript::Init2DObjects() {
    if (is2DInitialized_) return;

    sceneFadeSprite_ = Hud2DUtils::CreateSprite();

    titleShadowObj_ = Hud2DUtils::CreateText();
    titleTextObj_ = Hud2DUtils::CreateText();
    titleTextGen_ = std::make_unique<TextTextureGenerator>();

    promptShadowObj_ = Hud2DUtils::CreateText();
    promptTextObj_ = Hud2DUtils::CreateText();
    promptTextGen_ = std::make_unique<TextTextureGenerator>();

    is2DInitialized_ = true;
}

void ClearDirectorScript::RenderVictoryHUD() {
    constexpr float kScreenW = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenH = static_cast<float>(WindowApp::kClientHeight);

    auto drawShadowedCentered = [&](
        TextObject2D* shadowObj,
        TextObject2D* textObj,
        TextTextureGenerator* textGen,
        const std::string& text,
        const char* fontName,
        float fontSize,
        float posY,
        const Vector4& textColor,
        const Vector4& shadowColor,
        float shadowOffX,
        float shadowOffY,
        bool isBold
    ) {
        if (!shadowObj || !textObj || !textGen) return;
        textGen->Generate(text, fontName, fontSize, Hud2DUtils::kTextAlignCenter, isBold, false, false);
        const float tw = static_cast<float>(textGen->GetWidth());
        const float th = static_cast<float>(textGen->GetHeight());
        const float drawX = (kScreenW - tw) * kHalf;

        shadowObj->SetSize(tw, th);
        shadowObj->SetPosition({ drawX + shadowOffX, posY + shadowOffY, kZero });
        shadowObj->SetColor(shadowColor);
        shadowObj->Update();
        shadowObj->Draw(textGen->GetGpuHandle(), true);

        textObj->SetSize(tw, th);
        textObj->SetPosition({ drawX, posY, kZero });
        textObj->SetColor(textColor);
        textObj->Update();
        textObj->Draw(textGen->GetGpuHandle(), true);
    };

    // 1. クリア見出し（枠・背景・装飾線なし、ドロップシャドウのみで空間に浮かせる）
    drawShadowedCentered(
        titleShadowObj_.get(), titleTextObj_.get(), titleTextGen_.get(),
        "作戦完了", kFontJp, kTitleFontSize, kTitlePosY,
        kTitleGoldWhiteColor, kTitleShadowColor, kTitleShadowOffsetX, kTitleShadowOffsetY, true);

    // 2. 下部 操作案内（枠・箱なし、緩やかな呼吸明滅のみ）
    const float blinkAlpha = kPromptAlphaBase + kPromptAlphaAmp * std::sin(elapsedSec_ * kPromptBlinkFreq);
    const Vector4 promptCol = { kPromptWhiteColor.x, kPromptWhiteColor.y, kPromptWhiteColor.z, blinkAlpha };
    const Vector4 promptShadow = {
        kPromptShadowColor.x, kPromptShadowColor.y, kPromptShadowColor.z, kPromptShadowColor.w * blinkAlpha
    };
    drawShadowedCentered(
        promptShadowObj_.get(), promptTextObj_.get(), promptTextGen_.get(),
        "SPACE / CLICK : TITLE      R : RETRY", kFontEn, kPromptFontSize, kScreenH - kPromptBottomMargin,
        promptCol, promptShadow, kPromptShadowOffsetX, kPromptShadowOffsetY, true);

    // 3. シーン開始時の黒フェードインオーバーレイ
    if (sceneFadeInAlpha_ > kFadeVisibleEpsilon) {
        const Vector4 fadeColor = { kBlackOpaque.x, kBlackOpaque.y, kBlackOpaque.z, sceneFadeInAlpha_ };
        Hud2DUtils::DrawSprite(sceneFadeSprite_.get(), kZero, kZero, kScreenW, kScreenH, fadeColor);
    }
}

void ClearDirectorScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    char buffer[kImGuiBufferLength];
    strncpy_s(buffer, nextSceneName_.c_str(), sizeof(buffer) - 1);
    if (ImGui::InputText("Next Scene", buffer, sizeof(buffer))) {
        nextSceneName_ = buffer;
    }
    ImGui::Text("SPACE / Click -> %s | R -> %s", nextSceneName_.c_str(), retrySceneName_.c_str());
#endif
}
