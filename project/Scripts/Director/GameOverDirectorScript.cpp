#include "Scripts/Director/GameOverDirectorScript.h"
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

REGISTER_SCRIPT(GameOverDirectorScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kDegToRad = kPi / 180.0f;
    constexpr float kFixedDeltaTime = 1.0f / 60.0f;
    constexpr size_t kImGuiBufferLength = 128;
    constexpr int kLeftMouseButton = 0;

    // 入力ガード・フェード定数
    constexpr float kInputGuardSec = 0.30f;
    constexpr float kFadeInSpeed = 0.020f;
    constexpr float kFadeVisibleEpsilon = 0.005f;
    constexpr int kMaxCursorRestoreTries = 16;

    // 暗闇深紅フォグ＆強ビネット＆脈動 TV ノイズ定数
    constexpr Vector3 kFogColor = { 0.018f, 0.003f, 0.005f };
    constexpr float kFogDensity = 0.96f;
    constexpr float kFogStart = 9.0f;
    constexpr float kFogEnd = 48.0f;
    constexpr float kBlurStart = 16.0f;
    constexpr float kBlurEnd = 46.0f;
    constexpr float kMaxBlurPx = 6.0f;
    constexpr float kVignetteScale = 12.5f;
    constexpr float kVignetteExponent = 1.55f;
    constexpr float kNoisePulseFreq = 3.7f;
    constexpr float kNoisePulseAmp = 0.035f;
    constexpr float kNoiseSpikeFreq = 13.0f;
    constexpr float kNoiseSpikeThreshold = 0.90f;
    constexpr float kNoiseSpikeBoost = 0.055f;
    constexpr float kMaxNoiseStrength = 0.35f;

    // 傾いた大破視点カメラ定数（路上に横転した低アングル）
    constexpr float kCamBaseX = 0.0f;
    constexpr float kCamBaseY = 0.82f;
    constexpr float kCamBaseZ = -10.0f;
    constexpr float kCamBasePitch = -0.07f;
    constexpr float kCamBaseYaw = 0.02f;
    constexpr float kCamBaseRoll = 0.14f;
    constexpr float kCamBreathFreq = 0.85f;
    constexpr float kCamBreathPitchAmp = 0.012f;
    constexpr float kCamBreathRollAmp = 0.015f;
    constexpr float kCamTremorFreq = 17.0f;
    constexpr float kCamTremorAmp = 0.004f;

    // 故障明滅フラッシュライト＆緊急赤色警告灯定数
    constexpr Vector4 kBrokenLightColor = { 0.94f, 0.86f, 0.74f, 1.0f };
    constexpr Vector3 kBrokenLightPos = { 0.38f, 0.52f, -9.4f };
    constexpr Vector3 kBrokenLightDir = { -0.04f, 0.03f, 1.0f };
    constexpr float kBrokenLightBaseIntensity = 1.15f;
    constexpr float kBrokenLightDistance = 38.0f;
    constexpr float kBrokenLightDecay = 1.55f;
    constexpr float kBrokenLightInnerDeg = 7.0f;
    constexpr float kBrokenLightOuterDeg = 18.0f;
    constexpr float kFlickerFreqA = 19.0f;
    constexpr float kFlickerFreqB = 43.0f;
    constexpr float kFlickerFreqC = 7.3f;
    constexpr float kFlickerBlackoutThreshold = -0.62f;
    constexpr float kFlickerBlackoutMul = 0.08f;
    constexpr float kFlickerMinMul = 0.35f;

    constexpr Vector4 kHazardRedColor = { 1.0f, 0.08f, 0.10f, 1.0f };
    constexpr Vector3 kHazardLightPos = { -1.1f, 0.85f, -8.2f };
    constexpr float kHazardLightMaxIntensity = 2.4f;
    constexpr float kHazardLightMinIntensity = 0.25f;
    constexpr float kHazardLightRadius = 15.0f;
    constexpr float kHazardLightDecay = 1.65f;
    constexpr float kHazardLightPulseFreq = 2.6f;

    // 包囲敵 4 体の視線スポットライト定数（ボス紫紅・重装深紅・通常赤橙・狙撃不気味緑）
    constexpr Vector4 kBossEyeColor = { 0.92f, 0.16f, 1.0f, 1.0f };
    constexpr Vector3 kBossEyePos = { 0.4f, 3.65f, 14.5f };
    constexpr Vector3 kBossEyeDir = { -0.02f, -0.11f, -1.0f };
    constexpr float kBossEyeIntensity = 3.8f;
    constexpr float kBossEyeDistance = 38.0f;

    constexpr Vector4 kHeavyEyeColor = { 1.0f, 0.10f, 0.14f, 1.0f };
    constexpr Vector3 kHeavyEyePos = { -4.3f, 2.45f, 7.6f };
    constexpr Vector3 kHeavyEyeDir = { 0.24f, -0.09f, -1.0f };
    constexpr float kHeavyEyeIntensity = 3.0f;
    constexpr float kHeavyEyeDistance = 26.0f;

    constexpr Vector4 kNormalEyeColor = { 1.0f, 0.28f, 0.14f, 1.0f };
    constexpr Vector3 kNormalEyePos = { 3.9f, 1.80f, 5.8f };
    constexpr Vector3 kNormalEyeDir = { -0.25f, -0.07f, -1.0f };
    constexpr float kNormalEyeIntensity = 2.4f;
    constexpr float kNormalEyeDistance = 24.0f;

    constexpr Vector4 kShooterEyeColor = { 0.24f, 1.0f, 0.42f, 1.0f };
    constexpr Vector3 kShooterEyePos = { -2.7f, 1.85f, 21.2f };
    constexpr Vector3 kShooterEyeDir = { 0.08f, -0.04f, -1.0f };
    constexpr float kShooterEyeIntensity = 2.6f;
    constexpr float kShooterEyeDistance = 38.0f;

    constexpr float kEnemyEyeDecay = 1.60f;
    constexpr float kEnemyEyeInnerDeg = 5.5f;
    constexpr float kEnemyEyeOuterDeg = 14.5f;
    constexpr float kEnemySwayFreq = 0.72f;
    constexpr float kEnemySwayAmp = 0.09f;

    // 破損ショートスパーク＆微かな赤残光パーティクル定数
    constexpr int kSparkIntervalBase = 48;
    constexpr int kSparkIntervalMod = 37;
    constexpr int kSparkJitterStride = 17;
    constexpr uint32_t kShortSparkCount = 5;
    constexpr float kShortSparkScale = 0.95f;
    constexpr Vector3 kShortSparkPos = { 1.35f, 0.30f, -6.2f };
    constexpr Vector4 kShortSparkColor = { 1.0f, 0.58f, 0.22f, 0.95f };
    constexpr int kEmberWispInterval = 7;
    constexpr Vector3 kEmberBasePos = { -1.25f, 0.18f, -6.8f };
    constexpr float kEmberSpreadX = 1.8f;
    constexpr float kEmberScale = 1.10f;
    constexpr float kEmberRiseVel = 0.85f;
    constexpr Vector4 kEmberColor = { 0.95f, 0.14f, 0.18f, 0.55f };

    // 2D タイポグラフィ配置・カラー定数（枠・箱・横線なしの空間直置き）
    constexpr float kTitleFontSize = 76.0f;
    constexpr float kTitlePosY = 92.0f;
    constexpr float kPromptFontSize = 19.0f;
    constexpr float kPromptBottomMargin = 88.0f;
    constexpr float kPromptBlinkFreq = 2.4f;
    constexpr float kPromptAlphaBase = 0.54f;
    constexpr float kPromptAlphaAmp = 0.36f;
    constexpr float kTitleShadowOffsetX = 3.0f;
    constexpr float kTitleShadowOffsetY = 4.0f;
    constexpr float kPromptShadowOffsetX = 2.0f;
    constexpr float kPromptShadowOffsetY = 2.0f;

    constexpr Vector4 kBlackOpaque = { 0.0f, 0.0f, 0.0f, 1.0f };
    constexpr Vector4 kTitleShadowColor = { 0.0f, 0.0f, 0.0f, 0.84f };
    constexpr Vector4 kPromptShadowColor = { 0.0f, 0.0f, 0.0f, 0.76f };
    constexpr Vector4 kTitleCrimsonColor = { 0.94f, 0.24f, 0.26f, 0.96f };
    constexpr Vector4 kPromptWhiteColor = { 0.88f, 0.84f, 0.84f, 1.0f };

    constexpr const char* kFontJp = "Yu Gothic UI";
    constexpr const char* kFontEn = "Segoe UI";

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

GameOverDirectorScript::GameOverDirectorScript()
    : ScriptComponent("GameOverDirectorScript") {
}

GameOverDirectorScript::~GameOverDirectorScript() {
    CleanupSceneEffects();
}

void GameOverDirectorScript::Start() {
    elapsedSec_ = kZero;
    sceneFadeInAlpha_ = SceneTransitionManager::GetInstance()->IsTransitioning() ? kZero : kOne;
    emitFrameCounter_ = 0;
    nextSparkFrame_ = kSparkIntervalBase / 2;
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
        postProcess->SetVignetteActive(true);
        postProcess->SetVignetteScale(kVignetteScale);
        postProcess->SetVignetteExponent(kVignetteExponent);
        postProcess->SetTVNoiseActive(true);
        postProcess->SetTVNoiseStrength(tvNoiseStrength_);
        postProcess->SetDepthFogBlurActive(true);
        postProcess->SetDepthFogBlurParams(
            kFogColor, kFogDensity, kFogStart, kFogEnd, kBlurStart, kBlurEnd, kMaxBlurPx, kOne);
    }

    UpdateCameraMotion();
}

void GameOverDirectorScript::OnDestroy() {
    CleanupSceneEffects();
}

void GameOverDirectorScript::CleanupSceneEffects() {
    if (!isSceneActive_) return;
    isSceneActive_ = false;

    if (auto* lightMgr = LightResource::GetLightManager()) {
        lightMgr->ClearDynamicLights();
    }
    if (auto* effectMgr = EffectManager::GetInstance()) {
        effectMgr->SetDistanceFade(kZero, kOne, kZero);
        effectMgr->ClearEffect(RouteSparkEffectSetting::kEffectName);
        effectMgr->ClearEffect(ZoneWispEffectSetting::kEffectName);
    }
    if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
        postProcess->SetDepthFogBlurActive(false);
        postProcess->SetTVNoiseActive(false);
        postProcess->SetVignetteActive(false);
    }
}

void GameOverDirectorScript::OnUpdate() {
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

    // 脈動する控えめな故障 TV ノイズ
    if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
        float noise = tvNoiseStrength_ + std::sin(elapsedSec_ * kNoisePulseFreq) * kNoisePulseAmp;
        if (std::sin(elapsedSec_ * kNoiseSpikeFreq) > kNoiseSpikeThreshold) {
            noise += kNoiseSpikeBoost;
        }
        postProcess->SetTVNoiseStrength(std::clamp(noise, kZero, kMaxNoiseStrength));
    }

    emitFrameCounter_++;
    UpdateCameraMotion();
    EmitWreckageParticles();
}

void GameOverDirectorScript::OnLateUpdate() {
    SubmitSceneLights();
}

void GameOverDirectorScript::UpdateCameraMotion() {
    auto* camMgr = CameraResource::GetCameraManager();
    if (!camMgr) return;
    auto* cam = camMgr->GetActiveCamera();
    if (!cam) return;

    const float breath = std::sin(elapsedSec_ * kCamBreathFreq);
    const float tremor = std::sin(elapsedSec_ * kCamTremorFreq) * kCamTremorAmp;

    cam->SetPosition({ kCamBaseX, kCamBaseY, kCamBaseZ });
    cam->SetRotation({
        kCamBasePitch + breath * kCamBreathPitchAmp + tremor,
        kCamBaseYaw + tremor,
        kCamBaseRoll + breath * kCamBreathRollAmp
    });
}

void GameOverDirectorScript::EmitWreckageParticles() {
    auto* effectMgr = EffectManager::GetInstance();
    if (!effectMgr) return;

    // 1. 破損箇所からの不定期なショートスパーク
    if (emitFrameCounter_ >= nextSparkFrame_) {
        const int jitter = (emitFrameCounter_ * kSparkJitterStride) % kSparkIntervalMod;
        nextSparkFrame_ = emitFrameCounter_ + kSparkIntervalBase + jitter;
        if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
            EffectPlayParam s;
            s.position = kShortSparkPos;
            s.scale = { kShortSparkScale, kShortSparkScale, kShortSparkScale };
            s.colorOverride = kShortSparkColor;
            sparkPool->EmitAt(kShortSparkCount, s);
        }
    }

    // 2. 手前の闇へゆっくり昇る微かな赤残光
    if ((emitFrameCounter_ % kEmberWispInterval) == 0) {
        if (auto* wispPool = effectMgr->GetEffect(ZoneWispEffectSetting::kEffectName)) {
            EffectPlayParam w;
            w.position = {
                kEmberBasePos.x + std::sin(elapsedSec_) * kEmberSpreadX,
                kEmberBasePos.y,
                kEmberBasePos.z
            };
            w.scale = { kEmberScale, kEmberScale, kEmberScale };
            w.velocityOverride = { kZero, kEmberRiseVel, kZero };
            w.colorOverride = kEmberColor;
            wispPool->EmitAt(1, w);
        }
    }
}

void GameOverDirectorScript::SubmitSceneLights() {
    auto* lightMgr = LightResource::GetLightManager();
    if (!lightMgr) return;
    lightMgr->ClearDynamicLights();

    // 1. 不規則に明滅・断続消灯する故障フラッシュライト
    const float fWave = std::sin(elapsedSec_ * kFlickerFreqA) * kHalf
        + std::sin(elapsedSec_ * kFlickerFreqB) * kHalf;
    const float slowGate = std::sin(elapsedSec_ * kFlickerFreqC);
    float flickerMul = (slowGate < kFlickerBlackoutThreshold)
        ? kFlickerBlackoutMul
        : std::clamp(kOne + fWave * kHalf, kFlickerMinMul, kOne);

    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kBrokenLightColor, kBrokenLightPos, kBrokenLightDir,
        kBrokenLightBaseIntensity * flickerMul,
        kBrokenLightDistance, kBrokenLightDecay,
        kBrokenLightInnerDeg, kBrokenLightOuterDeg));

    // 2. 大破機体の緊急赤色警告点滅灯
    const float hazardWave = kHalf + kHalf * std::sin(elapsedSec_ * kHazardLightPulseFreq);
    PointLight hazardLight{};
    hazardLight.color = kHazardRedColor;
    hazardLight.position = kHazardLightPos;
    hazardLight.intensity = kHazardLightMinIntensity
        + (kHazardLightMaxIntensity - kHazardLightMinIntensity) * hazardWave * hazardWave;
    hazardLight.radius = kHazardLightRadius;
    hazardLight.decay = kHazardLightDecay;
    lightMgr->AddDynamicPointLight(hazardLight);

    // 3. 霧の中からこちらを照らす包囲敵 4 体の視線スポットライト
    const float sway = std::sin(elapsedSec_ * kEnemySwayFreq) * kEnemySwayAmp;

    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kBossEyeColor, kBossEyePos, { kBossEyeDir.x + sway * kHalf, kBossEyeDir.y, kBossEyeDir.z },
        kBossEyeIntensity, kBossEyeDistance, kEnemyEyeDecay, kEnemyEyeInnerDeg, kEnemyEyeOuterDeg));

    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kHeavyEyeColor, kHeavyEyePos, { kHeavyEyeDir.x - sway, kHeavyEyeDir.y, kHeavyEyeDir.z },
        kHeavyEyeIntensity, kHeavyEyeDistance, kEnemyEyeDecay, kEnemyEyeInnerDeg, kEnemyEyeOuterDeg));

    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kNormalEyeColor, kNormalEyePos, { kNormalEyeDir.x + sway, kNormalEyeDir.y, kNormalEyeDir.z },
        kNormalEyeIntensity, kNormalEyeDistance, kEnemyEyeDecay, kEnemyEyeInnerDeg, kEnemyEyeOuterDeg));

    lightMgr->AddDynamicSpotLight(MakeSpotLight(
        kShooterEyeColor, kShooterEyePos, { kShooterEyeDir.x - sway * kHalf, kShooterEyeDir.y, kShooterEyeDir.z },
        kShooterEyeIntensity, kShooterEyeDistance, kEnemyEyeDecay, kEnemyEyeInnerDeg, kEnemyEyeOuterDeg));
}

void GameOverDirectorScript::Draw() {
    // 3D廃墟・包囲敵・パーティクルは Scene::Draw() 側で一括描画
}

void GameOverDirectorScript::Draw2D() {
    if (!is2DInitialized_) {
        Init2DObjects();
    }
    RenderGameOverHUD();
}

void GameOverDirectorScript::Init2DObjects() {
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

void GameOverDirectorScript::RenderGameOverHUD() {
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

    // 1. 敗北見出し（枠・背景・装飾線なし、深紅ドロップシャドウで空間へ直接浮かせる）
    drawShadowedCentered(
        titleShadowObj_.get(), titleTextObj_.get(), titleTextGen_.get(),
        "作戦失敗", kFontJp, kTitleFontSize, kTitlePosY,
        kTitleCrimsonColor, kTitleShadowColor, kTitleShadowOffsetX, kTitleShadowOffsetY, true);

    // 2. 下部 操作案内（即リトライ R を先頭に配置、枠・箱なし）
    const float blinkAlpha = kPromptAlphaBase + kPromptAlphaAmp * std::sin(elapsedSec_ * kPromptBlinkFreq);
    const Vector4 promptCol = { kPromptWhiteColor.x, kPromptWhiteColor.y, kPromptWhiteColor.z, blinkAlpha };
    const Vector4 promptShadow = {
        kPromptShadowColor.x, kPromptShadowColor.y, kPromptShadowColor.z, kPromptShadowColor.w * blinkAlpha
    };
    drawShadowedCentered(
        promptShadowObj_.get(), promptTextObj_.get(), promptTextGen_.get(),
        "R : RETRY      SPACE / CLICK : TITLE", kFontEn, kPromptFontSize, kScreenH - kPromptBottomMargin,
        promptCol, promptShadow, kPromptShadowOffsetX, kPromptShadowOffsetY, true);

    // 3. シーン開始時の黒フェードインオーバーレイ
    if (sceneFadeInAlpha_ > kFadeVisibleEpsilon) {
        const Vector4 fadeColor = { kBlackOpaque.x, kBlackOpaque.y, kBlackOpaque.z, sceneFadeInAlpha_ };
        Hud2DUtils::DrawSprite(sceneFadeSprite_.get(), kZero, kZero, kScreenW, kScreenH, fadeColor);
    }
}

void GameOverDirectorScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    char buffer[kImGuiBufferLength];
    strncpy_s(buffer, nextSceneName_.c_str(), sizeof(buffer) - 1);
    if (ImGui::InputText("Next Scene", buffer, sizeof(buffer))) {
        nextSceneName_ = buffer;
    }
    if (ImGui::SliderFloat("TV Noise", &tvNoiseStrength_, kZero, kMaxNoiseStrength)) {
        if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
            postProcess->SetTVNoiseStrength(tvNoiseStrength_);
        }
    }
    ImGui::Text("R -> %s | SPACE / Click -> %s", retrySceneName_.c_str(), nextSceneName_.c_str());
#endif
}
