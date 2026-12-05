#include "Scripts/Director/CountdownDirectorScript.h"
#include "Scripts/Director/CombatHudScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Zuizui.h"
#include "Engine/Audio/Audio.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Debug/SceneHierarchy.h"
#include <cmath>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(CountdownDirectorScript)

CountdownDirectorScript* CountdownDirectorScript::sInstance_ = nullptr;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;

    constexpr Vector4 kCountdownNumberColor = { 255.0f / 255.0f, 220.0f / 255.0f, 50.0f / 255.0f, 1.0f };
    constexpr Vector4 kStartTextColor = { 40.0f / 255.0f, 240.0f / 255.0f, 120.0f / 255.0f, 1.0f };
    constexpr Vector4 kSubTextColor = { 235.0f / 255.0f, 245.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kSolidBlack = { 0.0f, 0.0f, 0.0f, 1.0f };

    const std::string kCountdownSubText = "GET READY...";
    const std::string kCountdownStartText = "START!!";
    const std::string kCountdownStartSubText = "GO!! GO!! GO!!";
}

CountdownDirectorScript::CountdownDirectorScript()
    : ScriptComponent("CountdownDirectorScript") {
}

CountdownDirectorScript::~CountdownDirectorScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
    subTextGen_.reset();
    subTextObj_.reset();
    mainTextGen_.reset();
    mainTextObj_.reset();
}

void CountdownDirectorScript::Awake() {
    sInstance_ = this;
    Reset();
}

void CountdownDirectorScript::Start() {
    EnsureSoundsLoaded();
    Ensure2DObjects();
}

void CountdownDirectorScript::OnUpdate() {
}

void CountdownDirectorScript::EnsureSoundsLoaded() {
    if (isSeLoaded_) return;

    if (auto* audio = Audio::GetInstance()) {
        seCountdownBeep_ = audio->LoadSound(kSeCountdownBeepPath);
        seStartSignal_ = audio->LoadSound(kSeStartSignalPath);
        seEngineBoost_ = audio->LoadSound(kSeEngineBoostPath);
        isSeLoaded_ = true;
    }
}

void CountdownDirectorScript::Ensure2DObjects() {
    if (is2DInitialized_) return;

    mainTextObj_ = std::make_unique<TextObject2D>();
    mainTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mainTextObj_.get());
    mainTextGen_ = std::make_unique<TextTextureGenerator>();

    subTextObj_ = std::make_unique<TextObject2D>();
    subTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(subTextObj_.get());
    subTextGen_ = std::make_unique<TextTextureGenerator>();

    is2DInitialized_ = true;
}

void CountdownDirectorScript::StartCountdown() {
    EnsureSoundsLoaded();
    Ensure2DObjects();

    isActive_ = true;
    countdownTimer_ = kCountdownDuration;
    lastCountdownSec_ = kInitialCountdownSec;
    pulseTimer_ = kZero;
    lastRenderedMainText_.clear();
    lastRenderedSubText_.clear();
}

void CountdownDirectorScript::Reset() {
    isActive_ = false;
    countdownTimer_ = kZero;
    lastCountdownSec_ = kInitialCountdownSec;
    pulseTimer_ = kZero;
    lastRenderedMainText_.clear();
    lastRenderedSubText_.clear();
}

bool CountdownDirectorScript::UpdateCountdown() {
    if (!isActive_) {
        return false;
    }

    countdownTimer_ -= kDeltaTime;
    pulseTimer_ += kDeltaTime;

    if (countdownTimer_ > kStartThreshold) {
        int sec = static_cast<int>(std::ceil(countdownTimer_ - kStartThreshold));
        if (sec != lastCountdownSec_) {
            lastCountdownSec_ = sec;
            pulseTimer_ = kZero;
            PlayBeepSe();
        }
    } else {
        // START!! 突入時（1回だけ発火）
        if (lastCountdownSec_ != kStartCountdownSec) {
            lastCountdownSec_ = kStartCountdownSec;
            pulseTimer_ = kZero;

            if (auto* combatHud = CombatHudScript::GetInstance()) {
                combatHud->TriggerWhiteFlash(kFlashInitialAlpha);
            }
            PlayStartSignalSe();
        }
    }

    if (countdownTimer_ <= kZero) {
        isActive_ = false;
        return true;
    }
    return false;
}

void CountdownDirectorScript::PlayBeepSe(float volume) {
    EnsureSoundsLoaded();
    if (isSeLoaded_) {
        if (auto* audio = Audio::GetInstance()) {
            audio->PlaySoundW(seCountdownBeep_, volume, false);
        }
    }
}

void CountdownDirectorScript::PlayStartSignalSe(float volume) {
    EnsureSoundsLoaded();
    if (isSeLoaded_) {
        if (auto* audio = Audio::GetInstance()) {
            audio->PlaySoundW(seStartSignal_, volume, false);
        }
    }
}

void CountdownDirectorScript::PlayEngineBoostSe(float volume) {
    EnsureSoundsLoaded();
    if (isSeLoaded_) {
        if (auto* audio = Audio::GetInstance()) {
            audio->PlaySoundW(seEngineBoost_, volume, false);
        }
    }
}

void CountdownDirectorScript::Draw2D() {
    if (!isActive_) {
        return;
    }

    Ensure2DObjects();
    if (!mainTextObj_ || !mainTextGen_ || !subTextObj_ || !subTextGen_) {
        return;
    }

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    // パルス倍率の計算（切り替わり時に大きく飛び出し、指数関数的に通常サイズへ収束）
    float pulseScale = kOne + (kPulseMaxScale - kOne) * std::exp(-pulseTimer_ * kPulseDecayRate);

    // フェード計算（秒数の終盤で次の秒数へ滑らかに遷移）
    float alphaFade = kOne;
    if (countdownTimer_ > kStartThreshold) {
        float frac = (countdownTimer_ - kStartThreshold) - std::floor(countdownTimer_ - kStartThreshold);
        if (frac < kFadeThreshold && frac > kZero) {
            alphaFade = frac / kFadeThreshold;
        }
    }

    // 表示秒数判定
    std::string mainText;
    std::string subText;
    Vector4 textColor = kCountdownNumberColor;
    float baseFontSize = kNumberFontSize;

    if (countdownTimer_ > kStartThreshold) {
        int sec = static_cast<int>(std::ceil(countdownTimer_ - kStartThreshold));
        mainText = std::to_string(sec);
        subText = kCountdownSubText;
        textColor = kCountdownNumberColor;
        baseFontSize = kNumberFontSize;
    } else {
        mainText = kCountdownStartText;
        subText = kCountdownStartSubText;
        textColor = kStartTextColor;
        baseFontSize = kStartFontSize;
    }

    // テキスト内容が変化した瞬間のみテクスチャを1度だけ生成（毎フレームのGDI再生成を排除）
    if (lastRenderedMainText_ != mainText) {
        lastRenderedMainText_ = mainText;
        mainTextGen_->Generate(
            mainText, "Yu Gothic UI", baseFontSize, kTextAlignCenter,
            true, false, true, kSolidBlack, kMainOutlineWidth, textColor);
        cachedMainTextWidth_ = static_cast<float>(mainTextGen_->GetWidth());
        cachedMainTextHeight_ = static_cast<float>(mainTextGen_->GetHeight());
    }

    if (lastRenderedSubText_ != subText) {
        lastRenderedSubText_ = subText;
        subTextGen_->Generate(
            subText, "Yu Gothic UI", kSubFontSize, kTextAlignCenter,
            true, false, true, kSolidBlack, kSubOutlineWidth, kSubTextColor);
        cachedSubTextWidth_ = static_cast<float>(subTextGen_->GetWidth());
        cachedSubTextHeight_ = static_cast<float>(subTextGen_->GetHeight());
    }

    // パルス拡縮とアルファフェードをGPUスプライト上で高速実行
    float currentW = cachedMainTextWidth_ * pulseScale;
    float currentH = cachedMainTextHeight_ * pulseScale;
    float mainTextX = (kRenderWidth - currentW) * kHalf;
    float mainTextY = (kRenderHeight * kHalf) - (currentH * kMainTextCenterYRatio);

    mainTextObj_->SetSize(currentW, currentH);
    mainTextObj_->SetPosition({ mainTextX, mainTextY, kZero });
    mainTextObj_->SetColor({ kOne, kOne, kOne, alphaFade });
    mainTextObj_->Update();
    mainTextObj_->Draw(mainTextGen_->GetGpuHandle(), true);

    // サブテキスト描画（アウトライン付き、GPUフェード）
    float subTextX = (kRenderWidth - cachedSubTextWidth_) * kHalf;
    float subTextY = mainTextY + currentH + kSubTextGapY;
    subTextObj_->SetSize(cachedSubTextWidth_, cachedSubTextHeight_);
    subTextObj_->SetPosition({ subTextX, subTextY, kZero });
    subTextObj_->SetColor({ kOne, kOne, kOne, alphaFade });
    subTextObj_->Update();
    subTextObj_->Draw(subTextGen_->GetGpuHandle(), true);
}

void CountdownDirectorScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.85f, 0.30f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【発進前カウントダウン演出】");
    ImGui::Separator();

    ImGui::Text("状態: %s | 残り時間: %.2f 秒",
        isActive_ ? "カウントダウン中" : "待機", countdownTimer_);
#endif
}
