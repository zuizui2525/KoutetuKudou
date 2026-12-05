#include "Scripts/Director/TitleDirectorScript.h"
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

REGISTER_SCRIPT(TitleDirectorScript)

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
    constexpr float kInputGuardSec = 0.25f;
    constexpr float kFadeInSpeed = 0.024f;
    constexpr float kFadeVisibleEpsilon = 0.005f;
    constexpr int kMaxCursorRestoreTries = 16;

    // 段階的遠景靄＆ビネット設定（本編ホラー世界観と統一）
    constexpr Vector3 kFogColor = { 0.002f, 0.003f, 0.007f };
    constexpr float kFogDensity = 0.95f;
    constexpr float kFogStart = 14.0f;
    constexpr float kFogEnd = 66.0f;
    constexpr float kBlurStart = 22.0f;
    constexpr float kBlurEnd = 64.0f;
    constexpr float kMaxBlurPx = 5.0f;
    constexpr float kVignetteScale = 14.5f;
    constexpr float kVignetteExponent = 1.15f;

    // カメラワーク定数（廃墟大通りからスタートゲートを見据える緩やかな揺らぎ）
    constexpr float kCamBaseX = 0.0f;
    constexpr float kCamBaseY = 3.55f;
    constexpr float kCamBaseZ = -15.0f;
    constexpr float kCamSwayAmpX = 1.15f;
    constexpr float kCamSwayFreqX = 0.24f;
    constexpr float kCamBobAmpY = 0.18f;
    constexpr float kCamBobFreqY = 0.55f;
    constexpr float kCamBreathAmpZ = 0.65f;
    constexpr float kCamBreathFreqZ = 0.18f;
    constexpr Vector3 kCamLookTarget = { 0.0f, 3.65f, 18.0f };
    constexpr float kMinHorizDist = 0.001f;

    // 動的ライト定数（サーチライト＋スタートゲート緑2灯＋奥の敵赤眼2灯）
    constexpr Vector4 kSearchlightColor = { 0.96f, 0.92f, 0.84f, 1.0f };
    constexpr float kSearchlightIntensity = 1.35f;
    constexpr float kSearchlightDistance = 58.0f;
    constexpr float kSearchlightDecay = 1.35f;
    constexpr float kSearchlightInnerDeg = 8.5f;
    constexpr float kSearchlightOuterDeg = 21.0f;
    constexpr float kSearchlightSweepFreq = 0.42f;
    constexpr float kSearchlightSweepAmpX = 7.5f;
    constexpr float kSearchlightTargetY = 2.6f;
    constexpr float kSearchlightTargetZ = 18.0f;

    constexpr float kGatePosZ = 18.0f;
    constexpr Vector4 kGateLightColor = { 0.22f, 1.0f, 0.54f, 1.0f };
    constexpr float kGateLightHeight = 5.1f;
    constexpr float kGateLightOffsetZ = 2.2f;
    constexpr float kGateLightRadius = 26.0f;
    constexpr float kGateLightDecay = 1.30f;
    constexpr float kGateLightBaseIntensity = 3.2f;
    constexpr float kGatePulseSpeed = 2.4f;
    constexpr float kGatePulseBase = 0.88f;
    constexpr float kGatePulseAmp = 0.12f;

    constexpr Vector4 kEnemyEyeColorL = { 1.0f, 0.22f, 0.12f, 1.0f };
    constexpr Vector4 kEnemyEyeColorR = { 1.0f, 0.10f, 0.16f, 1.0f };
    constexpr Vector3 kEnemyEyePosL = { -3.1f, 1.85f, 28.4f };
    constexpr Vector3 kEnemyEyePosR = { 3.5f, 2.55f, 33.2f };
    constexpr float kEnemyEyeIntensityL = 2.6f;
    constexpr float kEnemyEyeIntensityR = 3.2f;
    constexpr float kEnemyEyeDistanceL = 28.0f;
    constexpr float kEnemyEyeDistanceR = 34.0f;
    constexpr float kEnemyEyeDecay = 1.65f;
    constexpr float kEnemyEyeInnerDeg = 5.5f;
    constexpr float kEnemyEyeOuterDeg = 14.5f;
    constexpr float kEnemyEyeSwayFreqL = 0.85f;
    constexpr float kEnemyEyeSwayFreqR = 0.62f;
    constexpr float kEnemyEyeSwayAmpX = 0.22f;
    constexpr float kEnemyEyeDirY = -0.10f;
    constexpr float kEnemyEyeDirZ = -1.0f;

    // スタートゲートパーティクル定数
    constexpr Vector4 kGateParticleColor = { 0.24f, 1.0f, 0.55f, 1.0f };
    constexpr float kGateWhiteBlend = 0.58f;
    constexpr float kGateAlpha = 0.88f;
    constexpr float kGateOrbitSpeed = 0.045f;
    constexpr float kGatePillarX = 4.45f;
    constexpr float kGatePillarBaseY = 0.35f;
    constexpr float kGatePillarHeight = 6.45f;
    constexpr float kGatePillarRiseVel = 2.15f;
    constexpr float kGatePillarScale = 1.75f;
    constexpr float kGateThresholdHalfW = 4.35f;
    constexpr float kGateThresholdY = 0.24f;
    constexpr float kGateThresholdScale = 1.45f;
    constexpr float kGateThresholdRiseVel = 1.35f;
    constexpr float kGateThresholdFreq = 2.9f;
    constexpr float kGateTowerX = 5.00f;
    constexpr float kGateTowerY = 7.35f;
    constexpr float kGateTowerScale = 2.15f;
    constexpr float kGateTowerRiseVel = 2.70f;
    constexpr int kGateTowerInterval = 2;
    constexpr int kGateWaveInterval = 64;
    constexpr float kGateWaveY = 0.08f;
    constexpr float kGateWaveRadius = 6.2f;
    constexpr float kGateWaveAlpha = 0.56f;

    // 2D タイポグラフィ配置・カラー定数（枠・箱・装飾線を廃し、暗闇空間へ直接浮かせる）
    constexpr float kLogoFontSize = 84.0f;
    constexpr float kLogoPosY = 78.0f;
    constexpr float kPromptFontSize = 20.0f;
    constexpr float kPromptBottomMargin = 92.0f;
    constexpr float kPromptBlinkFreq = 2.6f;
    constexpr float kPromptAlphaBase = 0.56f;
    constexpr float kPromptAlphaAmp = 0.36f;
    constexpr float kLogoShadowOffsetX = 3.0f;
    constexpr float kLogoShadowOffsetY = 4.0f;
    constexpr float kSmallShadowOffsetX = 2.0f;
    constexpr float kSmallShadowOffsetY = 2.0f;

    constexpr Vector4 kBlackOpaque = { 0.0f, 0.0f, 0.0f, 1.0f };
    constexpr Vector4 kLogoShadowColor = { 0.0f, 0.0f, 0.0f, 0.78f };
    constexpr Vector4 kSmallShadowColor = { 0.0f, 0.0f, 0.0f, 0.72f };
    constexpr Vector4 kLogoSilverColor = { 0.92f, 0.95f, 0.96f, 0.96f };
    constexpr Vector4 kPromptWhiteColor = { 0.90f, 0.94f, 0.92f, 1.0f };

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

TitleDirectorScript::TitleDirectorScript()
    : ScriptComponent("TitleDirectorScript") {
}

TitleDirectorScript::~TitleDirectorScript() {
    CleanupSceneEffects();
}

void TitleDirectorScript::Start() {
    elapsedSec_ = kZero;
    orbitPhase_ = kZero;
    sceneFadeInAlpha_ = SceneTransitionManager::GetInstance()->IsTransitioning() ? kZero : kOne;
    emitFrameCounter_ = 0;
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
        postProcess->SetDepthOutlineActive(false);
        postProcess->SetGrayscaleActive(false);
        postProcess->SetVignetteActive(true);
        postProcess->SetVignetteScale(kVignetteScale);
        postProcess->SetVignetteExponent(kVignetteExponent);
        postProcess->SetDepthFogBlurActive(true);
        postProcess->SetDepthFogBlurParams(
            kFogColor, kFogDensity, kFogStart, kFogEnd, kBlurStart, kBlurEnd, kMaxBlurPx, kOne);
    }

    UpdateCameraMotion();
}

void TitleDirectorScript::OnDestroy() {
    CleanupSceneEffects();
}

void TitleDirectorScript::CleanupSceneEffects() {
    if (!isSceneActive_) return;
    isSceneActive_ = false;

    if (auto* lightMgr = LightResource::GetLightManager()) {
        lightMgr->ClearDynamicLights();
    }
    if (auto* effectMgr = EffectManager::GetInstance()) {
        effectMgr->SetDistanceFade(kZero, kOne, kZero);
        effectMgr->ClearEffect(RoutePathEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZoneWispEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZoneBurstRingEffectSetting::kEffectName);
    }
    if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
        postProcess->SetDepthFogBlurActive(false);
        postProcess->SetVignetteActive(false);
    }
}

void TitleDirectorScript::OnUpdate() {
    elapsedSec_ += kFixedDeltaTime;
    if (sceneFadeInAlpha_ > kZero) {
        sceneFadeInAlpha_ = (std::max)(kZero, sceneFadeInAlpha_ - kFadeInSpeed);
    }

    // 遷移直後の誤クリック連打を短時間ガードし、1回押されたら遷移完了まで再入力を受け付けない
    if (!isTransitionRequested_ && elapsedSec_ >= kInputGuardSec) {
        auto input = InputResource::GetInput();
        if (input && (input->Trigger(DIK_SPACE) || input->MouseTrigger(kLeftMouseButton))) {
            isTransitionRequested_ = true;
            SceneManager::GetInstance()->ChangeScene(nextSceneName_);
            return;
        }
    }

    orbitPhase_ += kGateOrbitSpeed;
    if (orbitPhase_ >= kTwoPi) {
        orbitPhase_ -= kTwoPi;
    }
    emitFrameCounter_++;

    UpdateCameraMotion();
    EmitTitleGateParticles();
}

void TitleDirectorScript::OnLateUpdate() {
    SubmitSceneLights();
}

void TitleDirectorScript::UpdateCameraMotion() {
    auto* camMgr = CameraResource::GetCameraManager();
    if (!camMgr) return;
    auto* cam = camMgr->GetActiveCamera();
    if (!cam) return;

    const float cx = kCamBaseX + std::sin(elapsedSec_ * kCamSwayFreqX) * kCamSwayAmpX;
    const float cy = kCamBaseY + std::sin(elapsedSec_ * kCamBobFreqY) * kCamBobAmpY;
    const float cz = kCamBaseZ + std::sin(elapsedSec_ * kCamBreathFreqZ) * kCamBreathAmpZ;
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

void TitleDirectorScript::EmitTitleGateParticles() {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName);
    auto* dustPool = effectMgr->GetEffect(RoutePathEffectSetting::kEffectName);
    const float sideSigns[2] = { -kOne, kOne };

    // 1. スタートゲート左右門柱に沿う上昇エネルギー流
    const float normPhaseL = orbitPhase_ / kTwoPi;
    const float normPhaseR = std::fmod(normPhaseL + kHalf, kOne);
    const float phases[2] = { normPhaseL, normPhaseR };
    for (int i = 0; i < 2; ++i) {
        const float px = sideSigns[i] * kGatePillarX;
        const float py = kGatePillarBaseY + kGatePillarHeight * phases[i];
        if (wispPool) {
            EffectPlayParam p;
            p.position = { px, py, kGatePosZ };
            p.scale = { kGatePillarScale, kGatePillarScale, kGatePillarScale };
            p.velocityOverride = { kZero, kGatePillarRiseVel, kZero };
            p.colorOverride = BlendWhite(kGateParticleColor, kGateWhiteBlend, kGateAlpha);
            wispPool->EmitAt(1, p);
        }
        if (dustPool) {
            const float dustY = kGatePillarBaseY + kGatePillarHeight * (kOne - phases[i]);
            EffectPlayParam d;
            d.position = { px, dustY, kGatePosZ };
            d.scale = { kGatePillarScale, kGatePillarScale, kGatePillarScale };
            d.velocityOverride = { kZero, kGatePillarRiseVel * kHalf, kZero };
            d.colorOverride = BlendWhite(kGateParticleColor, kGateWhiteBlend, kGateAlpha);
            dustPool->EmitAt(1, d);
        }
    }

    // 2. ゲート敷居ラインの穏やかな上昇光粒
    if (wispPool) {
        const float sweepX = std::sin(orbitPhase_ * kGateThresholdFreq) * kGateThresholdHalfW;
        EffectPlayParam t;
        t.position = { sweepX, kGateThresholdY, kGatePosZ };
        t.scale = { kGateThresholdScale, kGateThresholdScale, kGateThresholdScale };
        t.velocityOverride = { kZero, kGateThresholdRiseVel, kZero };
        t.colorOverride = BlendWhite(kGateParticleColor, kGateWhiteBlend, kGateAlpha);
        wispPool->EmitAt(1, t);
    }

    // 3. 左右頂上ビーコン灯の光の柱
    if (wispPool && (emitFrameCounter_ % kGateTowerInterval) == 0) {
        EffectPlayParam b;
        b.scale = { kGateTowerScale, kGateTowerScale, kGateTowerScale };
        b.velocityOverride = { kZero, kGateTowerRiseVel, kZero };
        b.colorOverride = BlendWhite(kGateParticleColor, kGateWhiteBlend, kGateAlpha);
        for (int i = 0; i < 2; ++i) {
            b.position = { sideSigns[i] * kGateTowerX, kGateTowerY, kGatePosZ };
            wispPool->EmitAt(1, b);
        }
    }

    // 4. ゲート足元の周期拡散リング波紋
    if ((emitFrameCounter_ % kGateWaveInterval) == 0) {
        if (auto* ringPool = effectMgr->GetEffect(ZoneBurstRingEffectSetting::kEffectName)) {
            EffectPlayParam r;
            r.position = { kZero, kGateWaveY, kGatePosZ };
            r.scale = { kGateWaveRadius, kGateWaveRadius, kOne };
            r.colorOverride = BlendWhite(kGateParticleColor, kGateWhiteBlend, kGateWaveAlpha);
            ringPool->EmitAt(1, r);
        }
    }
}

void TitleDirectorScript::SubmitSceneLights() {
    auto* lightMgr = LightResource::GetLightManager();
    if (!lightMgr) return;
    lightMgr->ClearDynamicLights();

    // 1. 手前から廃墟通り＆スタートゲートを左右にゆっくり掃引する探索サーチライト
    Vector3 searchOrigin = { kCamBaseX, kCamBaseY, kCamBaseZ };
    if (auto* camMgr = CameraResource::GetCameraManager()) {
        if (auto* cam = camMgr->GetActiveCamera()) {
            searchOrigin = cam->GetPosition();
        }
    }
    const float sweepX = std::sin(elapsedSec_ * kSearchlightSweepFreq) * kSearchlightSweepAmpX;
    const Vector3 searchDir = {
        sweepX - searchOrigin.x,
        kSearchlightTargetY - searchOrigin.y,
        kSearchlightTargetZ - searchOrigin.z
    };
    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kSearchlightColor, searchOrigin, searchDir,
        kSearchlightIntensity, kSearchlightDistance, kSearchlightDecay,
        kSearchlightInnerDeg, kSearchlightOuterDeg));

    // 2. スタートゲート前後を照らすエメラルド緑のポイントライト2灯
    const float gatePulse = kGatePulseBase + kGatePulseAmp * (kHalf + kHalf * std::sin(elapsedSec_ * kGatePulseSpeed));
    const float gateIntensity = kGateLightBaseIntensity * gatePulse;

    PointLight gateFront{};
    gateFront.color = kGateLightColor;
    gateFront.position = { kZero, kGateLightHeight, kGatePosZ - kGateLightOffsetZ };
    gateFront.intensity = gateIntensity;
    gateFront.radius = kGateLightRadius;
    gateFront.decay = kGateLightDecay;
    lightMgr->AddDynamicPointLight(gateFront);

    PointLight gateBack = gateFront;
    gateBack.position = { kZero, kGateLightHeight, kGatePosZ + kGateLightOffsetZ };
    lightMgr->AddDynamicPointLight(gateBack);

    // 3. 霧の奥に潜む2体の敵シルエットから手前へ漏れる不穏な赤色視線スポットライト
    const Vector3 enemyDirL = {
        std::sin(elapsedSec_ * kEnemyEyeSwayFreqL) * kEnemyEyeSwayAmpX,
        kEnemyEyeDirY,
        kEnemyEyeDirZ
    };
    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kEnemyEyeColorL, kEnemyEyePosL, enemyDirL,
        kEnemyEyeIntensityL, kEnemyEyeDistanceL, kEnemyEyeDecay,
        kEnemyEyeInnerDeg, kEnemyEyeOuterDeg));

    const Vector3 enemyDirR = {
        -std::sin(elapsedSec_ * kEnemyEyeSwayFreqR) * kEnemyEyeSwayAmpX,
        kEnemyEyeDirY,
        kEnemyEyeDirZ
    };
    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kEnemyEyeColorR, kEnemyEyePosR, enemyDirR,
        kEnemyEyeIntensityR, kEnemyEyeDistanceR, kEnemyEyeDecay,
        kEnemyEyeInnerDeg, kEnemyEyeOuterDeg));
}

void TitleDirectorScript::Draw() {
    // 3D廃墟・ゲート・パーティクルは Scene::Draw() 側で一括描画
}

void TitleDirectorScript::Draw2D() {
    if (!is2DInitialized_) {
        Init2DObjects();
    }
    RenderTitleHUD();
}

void TitleDirectorScript::Init2DObjects() {
    if (is2DInitialized_) return;

    sceneFadeSprite_ = Hud2DUtils::CreateSprite();

    titleLogoShadowObj_ = Hud2DUtils::CreateText();
    titleLogoTextObj_ = Hud2DUtils::CreateText();
    titleLogoTextGen_ = std::make_unique<TextTextureGenerator>();

    promptShadowObj_ = Hud2DUtils::CreateText();
    promptTextObj_ = Hud2DUtils::CreateText();
    promptTextGen_ = std::make_unique<TextTextureGenerator>();

    is2DInitialized_ = true;
}

void TitleDirectorScript::RenderTitleHUD() {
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

    // 1. タイトルロゴ（枠・背景・横線なし、ドロップシャドウのみで空間に浮かせる）
    drawShadowedCentered(
        titleLogoShadowObj_.get(), titleLogoTextObj_.get(), titleLogoTextGen_.get(),
        "鋼鉄駆動", kFontJp, kLogoFontSize, kLogoPosY,
        kLogoSilverColor, kLogoShadowColor, kLogoShadowOffsetX, kLogoShadowOffsetY, true);

    // 2. 下部 開始プロンプト（枠・箱なし、緩やかな呼吸明滅のみ）
    const float blinkAlpha = kPromptAlphaBase + kPromptAlphaAmp * std::sin(elapsedSec_ * kPromptBlinkFreq);
    const Vector4 promptCol = { kPromptWhiteColor.x, kPromptWhiteColor.y, kPromptWhiteColor.z, blinkAlpha };
    const Vector4 promptShadow = {
        kSmallShadowColor.x, kSmallShadowColor.y, kSmallShadowColor.z, kSmallShadowColor.w * blinkAlpha
    };
    drawShadowedCentered(
        promptShadowObj_.get(), promptTextObj_.get(), promptTextGen_.get(),
        "PRESS SPACE OR CLICK", kFontEn, kPromptFontSize, kScreenH - kPromptBottomMargin,
        promptCol, promptShadow, kSmallShadowOffsetX, kSmallShadowOffsetY, true);

    // 3. シーン開始時の黒フェードインオーバーレイ
    if (sceneFadeInAlpha_ > kFadeVisibleEpsilon) {
        const Vector4 fadeColor = { kBlackOpaque.x, kBlackOpaque.y, kBlackOpaque.z, sceneFadeInAlpha_ };
        Hud2DUtils::DrawSprite(sceneFadeSprite_.get(), kZero, kZero, kScreenW, kScreenH, fadeColor);
    }
}

void TitleDirectorScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    char buffer[kImGuiBufferLength];
    strncpy_s(buffer, nextSceneName_.c_str(), sizeof(buffer) - 1);
    if (ImGui::InputText("Next Scene", buffer, sizeof(buffer))) {
        nextSceneName_ = buffer;
    }
    ImGui::Text("SPACE / Click -> %s", nextSceneName_.c_str());
#endif
}
