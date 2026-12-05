#include "Scripts/Director/CombatHudScript.h"
#include "Scripts/Director/Hud2DUtils.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/PlayerWeaponScript.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Zuizui.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(CombatHudScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDouble = 2.0f;
    constexpr float kDeltaTime = 1.0f / 60.0f;
    constexpr float kPercentScale = 100.0f;
    constexpr float kOverlayAlphaThreshold = 0.005f;
    constexpr float kMinRouteDistanceEpsilon = 0.001f;
    constexpr int kTextBufferSize = 64;
    constexpr int kTextAlignLeft = 0;
    constexpr int kTextAlignCenter = 1;

    // 共通パネル＆テキストカラー（暗闇ホラー背景でクッキリ読める高コントラスト配色）
    constexpr Vector4 kDxPanelBgColor = { 10.0f / 255.0f, 15.0f / 255.0f, 24.0f / 255.0f, 224.0f / 255.0f };
    constexpr Vector4 kDxPanelBorderColor = { 55.0f / 255.0f, 185.0f / 255.0f, 245.0f / 255.0f, 210.0f / 255.0f };
    constexpr Vector4 kDxTextColor = { 235.0f / 255.0f, 246.0f / 255.0f, 255.0f / 255.0f, 1.0f };

    // 走行戦闘HUD用カラー・閾値
    constexpr Vector4 kDxHudHpBarBg = { 8.0f / 255.0f, 12.0f / 255.0f, 18.0f / 255.0f, 235.0f / 255.0f };
    constexpr Vector4 kDxHpGreen = { 52.0f / 255.0f, 232.0f / 255.0f, 126.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxHpYellow = { 248.0f / 255.0f, 204.0f / 255.0f, 48.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxHpRed = { 248.0f / 255.0f, 64.0f / 255.0f, 64.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxAmmoBarNormal = { 72.0f / 255.0f, 212.0f / 255.0f, 255.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxAmmoAlert = { 255.0f / 255.0f, 148.0f / 255.0f, 38.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxReloadingColor = { 255.0f / 255.0f, 96.0f / 255.0f, 96.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxEmptyAmmoColor = { 1.0f, 0.30f, 0.30f, 1.0f };
    constexpr Vector4 kDxAreaBarFill = { 65.0f / 255.0f, 225.0f / 255.0f, 255.0f / 255.0f, 235.0f / 255.0f };
    constexpr float kHudBorderThickness = 1.5f;
    constexpr float kHpHighRatioThreshold = 0.5f;
    constexpr float kHpMidRatioThreshold = 0.25f;
    constexpr float kHpLabelFontSize = 12.5f;
    constexpr float kHpValueFontSize = 13.0f;
    constexpr float kHpTextAreaTopPad = 4.0f;
    constexpr float kHpTextToBarGap = 2.0f;
    constexpr float kAmmoFontSize = 14.5f;
    constexpr float kAmmoTextTopPad = 6.0f;
    constexpr float kAreaFontSize = 13.0f;
    constexpr float kAreaTextTopPad = 3.0f;
    constexpr float kBarMinVisibleWidth = 1.0f;
    constexpr int kAmmoLowAlertThreshold = 5;
    constexpr float kBlinkBase = 0.65f;
    constexpr float kBlinkAmp = 0.35f;
    constexpr float kReloadBlinkFreq = 8.0f;
    constexpr float kNoAmmoBlinkFreq = 10.0f;

    // コンパスHUD用定数
    constexpr Vector4 kCompassBgColor = { 10.0f / 255.0f, 16.0f / 255.0f, 26.0f / 255.0f, 210.0f / 255.0f };
    constexpr Vector4 kCompassBorderColor = { 35.0f / 255.0f, 170.0f / 255.0f, 245.0f / 255.0f, 200.0f / 255.0f };
    constexpr Vector4 kCompassCenterMarkerColor = { 40.0f / 255.0f, 240.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kCompassTickColor = { 140.0f / 255.0f, 180.0f / 255.0f, 210.0f / 255.0f, 180.0f / 255.0f };
    constexpr float kCompassBorderThickness = 1.5f;
    constexpr float kCompassCenterMarkerThickness = 2.5f;
    constexpr float kCompassCenterMarkerHeight = 8.0f;
    constexpr float kCompassTickThickness = 1.0f;
    constexpr float kCompassLabelFontSize = 11.0f;
    constexpr float kCompassTickEdgeInset = 4.0f;
    constexpr float kCompassLabelEdgeInset = 16.0f;
    constexpr float kCompassLabelOffsetY = 2.0f;
    constexpr int kCompassMinDeg = -180;
    constexpr int kCompassMaxDeg = 180;
    constexpr int kCompassTickStepDeg = 15;
    constexpr int kCompassMajorTickStepDeg = 45;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kTwoPi = kPi * kDouble;
    constexpr float kHalfCircleDeg = 180.0f;
    constexpr float kFullCircleDeg = 360.0f;
    constexpr Vector3 kDefaultForwardDir = { 0.0f, 0.0f, 1.0f };

    // 拘束停止トラップ警告HUD用定数
    constexpr Vector4 kDxRestraintBgColor = { 28.0f / 255.0f, 10.0f / 255.0f, 34.0f / 255.0f, 225.0f / 255.0f };
    constexpr Vector4 kDxRestraintBorderColor = { 255.0f / 255.0f, 55.0f / 255.0f, 130.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxRestraintBarBgColor = { 18.0f / 255.0f, 8.0f / 255.0f, 22.0f / 255.0f, 220.0f / 255.0f };
    constexpr Vector4 kDxRestraintBarFillColor = { 245.0f / 255.0f, 50.0f / 255.0f, 160.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxRestraintTitleColor = { 255.0f / 255.0f, 120.0f / 255.0f, 200.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxRestraintTimerColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kDxRestraintEdgeColor = { 255.0f / 255.0f, 45.0f / 255.0f, 125.0f / 255.0f, 0.70f };
    constexpr float kRestraintBorderThickness = 2.0f;
    constexpr float kRestraintPulseBase = 0.65f;
    constexpr float kRestraintPulseAmp = 0.35f;
    constexpr float kRestraintTitleTopOffset = 8.0f;
    constexpr float kRestraintTimerTopOffset = 30.0f;
    constexpr float kRestraintBarBottomMargin = 10.0f;
    constexpr float kRestraintEdgeInset = 2.0f;

    // HUDポップアップ＆全画面オーバーレイ用定数
    constexpr float kPopupFontSize = 18.0f;
    constexpr float kPopupPadX = 24.0f;
    constexpr float kPopupPadY = 8.0f;
    constexpr float kPopupFadeStartProgress = 0.65f;
    constexpr float kPopupFadeSpan = 0.35f;
    constexpr Vector4 kPopupBgColor = { 0.04f, 0.07f, 0.12f, 0.78f };
    constexpr Vector4 kBuildingSmokeRgb = { 0.08f, 0.07f, 0.06f, 0.0f };
    constexpr Vector4 kWhiteRgb = { 1.0f, 1.0f, 1.0f, 0.0f };
    constexpr Vector4 kBlackRgb = { 0.0f, 0.0f, 0.0f, 0.0f };

    constexpr const char* kUiFontName = "Yu Gothic UI";
    constexpr const char* kWhiteTextureName = "white";
    constexpr const char* kPlayerObjectName = "Player";
}

CombatHudScript::CombatHudScript()
    : ScriptComponent("CombatHudScript") {
}

CombatHudScript::~CombatHudScript() {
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
}

void CombatHudScript::Awake() {
    sInstance_ = this;
    hudBlinkTimer_ = kZero;
    flashAlpha_ = kZero;
    hudPopupTimer_ = 0;
    hudPopupText_.clear();
    lastRenderedRestraintTimerText_.clear();
}

void CombatHudScript::Start() {
    ResolveReferences();
    Init2DObjects();
}

void CombatHudScript::OnUpdate() {
    ResolveReferences();
    if (!phaseCtrl_) return;

    auto phase = phaseCtrl_->GetCurrentPhase();
    bool isClearing = (areaClearCinematic_ != nullptr && areaClearCinematic_->IsClearing());

    if (phase == GamePhaseControllerScript::Phase::Countdown) {
        if (flashAlpha_ > kZero) {
            flashAlpha_ = (std::max)(kZero, flashAlpha_ - kFlashFadeSpeed * kDeltaTime);
        }
    } else if (phase == GamePhaseControllerScript::Phase::Play && !isClearing) {
        hudBlinkTimer_ += kDeltaTime;
        if (flashAlpha_ > kZero) {
            flashAlpha_ = (std::max)(kZero, flashAlpha_ - kFlashFadeSpeed * kDeltaTime);
        }
        if (hudPopupTimer_ > 0) {
            hudPopupTimer_--;
        }
    }

    if (!phaseCtrl_->IsRestrained() && !lastRenderedRestraintTimerText_.empty()) {
        lastRenderedRestraintTimerText_.clear();
    }
}

void CombatHudScript::TriggerHudPopup(const std::string& text, const Vector4& color) {
    hudPopupText_ = text;
    hudPopupColor_ = color;
    hudPopupTimer_ = kHudPopupDurationFrames;
}

void CombatHudScript::TriggerWhiteFlash(float alpha) {
    flashAlpha_ = (std::max)(flashAlpha_, alpha);
}

void CombatHudScript::ResetWhiteFlash() {
    flashAlpha_ = kZero;
}

void CombatHudScript::ResetForDraw() {
    flashAlpha_ = kZero;
    hudPopupTimer_ = 0;
    hudPopupText_.clear();
    lastRenderedRestraintTimerText_.clear();
}

void CombatHudScript::ResetForPlay() {
    hudBlinkTimer_ = kZero;
}

void CombatHudScript::ResolveReferences() {
    if (!phaseCtrl_) {
        phaseCtrl_ = GamePhaseControllerScript::GetInstance();
    }
    if (!areaClearCinematic_) {
        areaClearCinematic_ = AreaClearCinematicScript::GetInstance();
    }

    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene && scene->GetDirector()) {
        if (!phaseCtrl_) {
            phaseCtrl_ = scene->GetDirector()->GetScript<GamePhaseControllerScript>();
        }
        if (!routeMgr_) {
            routeMgr_ = scene->GetDirector()->GetScript<RouteManagerScript>();
        }
        if (!areaClearCinematic_) {
            areaClearCinematic_ = scene->GetDirector()->GetScript<AreaClearCinematicScript>();
        }
    }

    if (scene && (!playerScript_ || !playerHealthScript_ || !playerWeaponScript_)) {
        for (const auto& obj : scene->GetGameObjects()) {
            if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                if (!playerScript_) {
                    playerScript_ = obj->GetComponent<PlayerControllerScript>();
                }
                if (!playerHealthScript_) {
                    playerHealthScript_ = obj->GetComponent<PlayerHealthScript>();
                }
                if (!playerWeaponScript_) {
                    playerWeaponScript_ = obj->GetComponent<PlayerWeaponScript>();
                }
                break;
            }
        }
    }
}

void CombatHudScript::Draw2D() {
    if (!is2DInitialized_) {
        Init2DObjects();
    }
    ResolveReferences();
    if (!phaseCtrl_) return;

    // 走行戦闘フェーズ（3択アップグレード選択中は戦闘HUD・拘束警告・ポップアップを非表示）
    if (phaseCtrl_->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play && !phaseCtrl_->IsLevelUpChoosing()) {
        RenderPlayHUDDirectX();

        bool isClearing = (areaClearCinematic_ != nullptr && areaClearCinematic_->IsClearing());
        if (phaseCtrl_->IsRestrained() && !isClearing) {
            RenderRestraintWarningDirectX();
        }
        if (hudPopupTimer_ > 0) {
            RenderHudPopupDirectX();
        }
    }

    // 全フェーズ共通の最前面オーバーレイ（建物スモーク → 白フラッシュ → 新エリア明転黒フェードイン）
    RenderScreenOverlaysDirectX();
}

void CombatHudScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.4f, 0.85f, 1.0f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【戦闘HUD・画面演出】");
    ImGui::Separator();
    ImGui::Checkbox("上部方位コンパス表示##CombatHudEnableCompass", &isCompassEnabled_);
    ImGui::Text("白フラッシュ Alpha: %.2f | ポップアップ残フレーム: %d", flashAlpha_, hudPopupTimer_);
#endif
}

void CombatHudScript::Init2DObjects() {
    if (is2DInitialized_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    // 1. 自機HPパネル用パーツ
    hudHpBgSprite_ = Hud2DUtils::CreateSprite();
    hudHpBgSprite_->SetSize(kHudStatusPanelWidth, kHudHpPanelHeight);
    hudHpBgSprite_->GetMaterialData()->color = kDxPanelBgColor;

    hudHpBarBgSprite_ = Hud2DUtils::CreateSprite();
    hudHpBarBgSprite_->SetSize(kHudStatusPanelWidth - kHudHpBarPadding * kDouble, kHudHpBarHeight);
    hudHpBarBgSprite_->GetMaterialData()->color = kDxHudHpBarBg;

    hudHpBarFillSprite_ = Hud2DUtils::CreateSprite();
    hudHpBarFillSprite_->SetSize(kHudStatusPanelWidth - kHudHpBarPadding * kDouble, kHudHpBarHeight);
    hudHpBarFillSprite_->GetMaterialData()->color = kDxHpGreen;

    Hud2DUtils::InitBorders(hudHpBorders_, kHudBorderThickness);
    hudHpTextObj_ = Hud2DUtils::CreateText();
    hudHpTextGen_ = std::make_unique<TextTextureGenerator>();
    hudHpValueTextObj_ = Hud2DUtils::CreateText();
    hudHpValueTextGen_ = std::make_unique<TextTextureGenerator>();

    // 2. 残弾数パネル用パーツ
    hudAmmoBgSprite_ = Hud2DUtils::CreateSprite();
    hudAmmoBgSprite_->SetSize(kHudAmmoPanelWidth, kHudAmmoPanelHeight);
    hudAmmoBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    hudAmmoBarBgSprite_ = Hud2DUtils::CreateSprite();
    hudAmmoBarFillSprite_ = Hud2DUtils::CreateSprite();
    Hud2DUtils::InitBorders(hudAmmoBorders_, kHudBorderThickness);
    hudAmmoTextObj_ = Hud2DUtils::CreateText();
    hudAmmoTextGen_ = std::make_unique<TextTextureGenerator>();

    // 3. エリア進行度パネル用パーツ
    hudAreaBgSprite_ = Hud2DUtils::CreateSprite();
    hudAreaBgSprite_->SetSize(kHudAreaPanelWidth, kHudAreaPanelHeight);
    hudAreaBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    hudAreaBarBgSprite_ = Hud2DUtils::CreateSprite();
    hudAreaBarFillSprite_ = Hud2DUtils::CreateSprite();
    Hud2DUtils::InitBorders(hudAreaBorders_, kHudBorderThickness);
    hudAreaTextObj_ = Hud2DUtils::CreateText();
    hudAreaTextGen_ = std::make_unique<TextTextureGenerator>();

    // 4. 画面上部コンパスHUD（方位バー）用パーツ
    compassBgSprite_ = Hud2DUtils::CreateSprite();
    compassBgSprite_->SetSize(kCompassBarWidth, kCompassBarHeight);
    compassBgSprite_->GetMaterialData()->color = kCompassBgColor;
    Hud2DUtils::InitBorders(compassBorders_, kCompassBorderThickness);

    compassCenterMarker_ = Hud2DUtils::CreateLine(kCompassCenterMarkerThickness);
    compassCenterMarker_->GetMaterialData()->color = kCompassCenterMarkerColor;

    compassTickLines_.clear();
    compassTickLines_.reserve(kCompassTickPoolSize);
    for (int i = 0; i < kCompassTickPoolSize; ++i) {
        auto line = Hud2DUtils::CreateLine(kCompassTickThickness);
        line->GetMaterialData()->color = kCompassTickColor;
        compassTickLines_.push_back(std::move(line));
    }

    struct LabelDef { float angle; const char* text; Vector4 color; };
    const LabelDef kLabelDefs[] = {
        { 0.0f,    "▲ FWD",  { 40.0f / 255.0f, 240.0f / 255.0f, 255.0f / 255.0f, 1.0f } },
        { 45.0f,   "R45",    { 200.0f / 255.0f, 220.0f / 255.0f, 240.0f / 255.0f, 0.9f } },
        { 90.0f,   "R90",    { 230.0f / 255.0f, 240.0f / 255.0f, 255.0f / 255.0f, 1.0f } },
        { 135.0f,  "R135",   { 200.0f / 255.0f, 220.0f / 255.0f, 240.0f / 255.0f, 0.9f } },
        { 180.0f,  "▼ BACK", { 255.0f / 255.0f, 140.0f / 255.0f, 40.0f / 255.0f, 1.0f } },
        { -135.0f, "L135",   { 200.0f / 255.0f, 220.0f / 255.0f, 240.0f / 255.0f, 0.9f } },
        { -90.0f,  "L90",    { 230.0f / 255.0f, 240.0f / 255.0f, 255.0f / 255.0f, 1.0f } },
        { -45.0f,  "L45",    { 200.0f / 255.0f, 220.0f / 255.0f, 240.0f / 255.0f, 0.9f } }
    };

    compassLabels_.clear();
    for (const auto& def : kLabelDefs) {
        CompassLabelItem item;
        item.angleDeg = def.angle;
        item.text = def.text;
        item.color = def.color;
        item.textObj = Hud2DUtils::CreateText();
        item.textGen = std::make_unique<TextTextureGenerator>();
        if (item.textGen->Generate(def.text, kUiFontName, kCompassLabelFontSize, kTextAlignCenter, true, false, false)) {
            item.textWidth = static_cast<float>(item.textGen->GetWidth());
            item.textHeight = static_cast<float>(item.textGen->GetHeight());
            item.textObj->SetSize(item.textWidth, item.textHeight);
        }
        compassLabels_.push_back(std::move(item));
    }

    // 5. 拘束停止円トラップ警告HUDパーツ
    restraintPanelBgSprite_ = Hud2DUtils::CreateSprite();
    restraintPanelBgSprite_->SetSize(kRestraintPanelWidth, kRestraintPanelHeight);
    Hud2DUtils::InitBorders(restraintPanelBorders_, kRestraintBorderThickness);
    Hud2DUtils::InitBorders(restraintScreenEdges_, kRestraintEdgeThickness);
    restraintBarBgSprite_ = Hud2DUtils::CreateSprite();
    restraintBarFillSprite_ = Hud2DUtils::CreateSprite();

    restraintTitleTextObj_ = Hud2DUtils::CreateText();
    restraintTitleTextGen_ = std::make_unique<TextTextureGenerator>();
    if (restraintTitleTextGen_->Generate(
            "! MOVEMENT LOCKED - 拘束中 !", kUiFontName, kRestraintTitleFontSize, kTextAlignLeft, true, false, false)) {
        cachedRestraintTitleWidth_ = static_cast<float>(restraintTitleTextGen_->GetWidth());
        cachedRestraintTitleHeight_ = static_cast<float>(restraintTitleTextGen_->GetHeight());
        restraintTitleTextObj_->SetSize(cachedRestraintTitleWidth_, cachedRestraintTitleHeight_);
    }
    restraintRushTitleTextGen_ = std::make_unique<TextTextureGenerator>();
    if (restraintRushTitleTextGen_->Generate(
            "! LOCKED - ENEMY RUSH 周囲警戒 !", kUiFontName, kRestraintTitleFontSize, kTextAlignLeft, true, false, false)) {
        cachedRestraintRushTitleWidth_ = static_cast<float>(restraintRushTitleTextGen_->GetWidth());
        cachedRestraintRushTitleHeight_ = static_cast<float>(restraintRushTitleTextGen_->GetHeight());
    }

    restraintTimerTextObj_ = Hud2DUtils::CreateText();
    restraintTimerTextGen_ = std::make_unique<TextTextureGenerator>();

    // 6. HUDポップアップパーツ
    hudPopupBgSprite_ = Hud2DUtils::CreateSprite();
    hudPopupTextObj_ = Hud2DUtils::CreateText();
    hudPopupTextGen_ = std::make_unique<TextTextureGenerator>();

    // 7. 全画面オーバーレイ用スプライト（建物スモーク・白フラッシュ・新エリア明転黒フェードイン）
    buildingBlindSprite_ = Hud2DUtils::CreateSprite();
    buildingBlindSprite_->SetSize(kRenderWidth, kRenderHeight);
    buildingBlindSprite_->GetMaterialData()->color = kBuildingSmokeRgb;

    flashSprite_ = Hud2DUtils::CreateSprite();
    flashSprite_->SetSize(kRenderWidth, kRenderHeight);
    flashSprite_->GetMaterialData()->color = kWhiteRgb;

    transitionBlackSprite_ = Hud2DUtils::CreateSprite();
    transitionBlackSprite_->SetSize(kRenderWidth, kRenderHeight);
    transitionBlackSprite_->GetMaterialData()->color = kBlackRgb;

    is2DInitialized_ = true;
}

void CombatHudScript::RenderPlayHUDDirectX() {
    if (!playerScript_ || !phaseCtrl_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    RenderHpPanelDirectX(kRenderHeight);
    RenderAmmoPanelDirectX(kRenderWidth, kRenderHeight);
    RenderAreaPanelDirectX(kRenderWidth);

    if (isCompassEnabled_) {
        RenderCompassDirectX();
    }
}

void CombatHudScript::RenderHpPanelDirectX(float renderHeight) {
    // 下段の経験値バー（UpgradeHudScript 描画）のすぐ上に幅を揃えて配置
    const float hpPanelX = kHudStatusMarginLeft;
    const float hpPanelY = renderHeight - kHudStatusMarginBottom - kHudExpPanelHeight - kHudStatusPanelGap - kHudHpPanelHeight;

    Hud2DUtils::DrawSprite(hudHpBgSprite_.get(), hpPanelX, hpPanelY, kHudStatusPanelWidth, kHudHpPanelHeight, kDxPanelBgColor);
    Hud2DUtils::DrawBorders(hudHpBorders_, hpPanelX, hpPanelY, kHudStatusPanelWidth, kHudHpPanelHeight, kDxPanelBorderColor);

    const float barX = hpPanelX + kHudHpBarPadding;
    const float barY = hpPanelY + kHudHpPanelHeight - kHudHpBarPadding - kHudHpBarHeight;
    const float barFullWidth = kHudStatusPanelWidth - kHudHpBarPadding * kDouble;
    Hud2DUtils::DrawSprite(hudHpBarBgSprite_.get(), barX, barY, barFullWidth, kHudHpBarHeight, kDxHudHpBarBg);

    const int hp = playerHealthScript_ ? playerHealthScript_->GetHp() : 0;
    const int maxHp = playerHealthScript_ ? playerHealthScript_->GetMaxHp() : 0;
    const float hpRatio = (maxHp > 0) ? std::clamp(static_cast<float>(hp) / static_cast<float>(maxHp), kZero, kOne) : kZero;
    const Vector4 hpColor = (hpRatio > kHpHighRatioThreshold)
        ? kDxHpGreen
        : ((hpRatio > kHpMidRatioThreshold) ? kDxHpYellow : kDxHpRed);

    const float barCurrentWidth = barFullWidth * hpRatio;
    if (barCurrentWidth > kBarMinVisibleWidth) {
        Hud2DUtils::DrawSprite(hudHpBarFillSprite_.get(), barX, barY, barCurrentWidth, kHudHpBarHeight, hpColor);
    }

    const float textAreaY = hpPanelY + kHpTextAreaTopPad;
    const float textAreaH = barY - textAreaY - kHpTextToBarGap;

    hudHpTextGen_->Generate("体力 (HP)", kUiFontName, kHpLabelFontSize, kTextAlignLeft, true, false, false);
    const float labelW = static_cast<float>(hudHpTextGen_->GetWidth());
    const float labelH = static_cast<float>(hudHpTextGen_->GetHeight());
    hudHpTextObj_->SetSize(labelW, labelH);
    hudHpTextObj_->SetPosition({ barX, textAreaY + (textAreaH - labelH) * kHalf, kZero });
    hudHpTextObj_->SetColor(kDxTextColor);
    hudHpTextObj_->Update();
    hudHpTextObj_->Draw(hudHpTextGen_->GetGpuHandle(), true);

    char hpValBuf[kTextBufferSize];
    snprintf(hpValBuf, sizeof(hpValBuf), "%d / %d", hp, maxHp);
    hudHpValueTextGen_->Generate(hpValBuf, kUiFontName, kHpValueFontSize, kTextAlignLeft, true, false, false);
    const float valW = static_cast<float>(hudHpValueTextGen_->GetWidth());
    const float valH = static_cast<float>(hudHpValueTextGen_->GetHeight());
    hudHpValueTextObj_->SetSize(valW, valH);
    hudHpValueTextObj_->SetPosition({ barX + barFullWidth - valW, textAreaY + (textAreaH - valH) * kHalf, kZero });
    hudHpValueTextObj_->SetColor(hpColor);
    hudHpValueTextObj_->Update();
    hudHpValueTextObj_->Draw(hudHpValueTextGen_->GetGpuHandle(), true);
}

void CombatHudScript::RenderAmmoPanelDirectX(float renderWidth, float renderHeight) {
    const float ammoPanelX = renderWidth - kHudAmmoMarginRight - kHudAmmoPanelWidth;
    const float ammoPanelY = renderHeight - kHudAmmoMarginBottom - kHudAmmoPanelHeight;

    Hud2DUtils::DrawSprite(hudAmmoBgSprite_.get(), ammoPanelX, ammoPanelY, kHudAmmoPanelWidth, kHudAmmoPanelHeight, kDxPanelBgColor);
    Hud2DUtils::DrawBorders(hudAmmoBorders_, ammoPanelX, ammoPanelY, kHudAmmoPanelWidth, kHudAmmoPanelHeight, kDxPanelBorderColor);

    const bool isReloading = playerWeaponScript_ ? playerWeaponScript_->IsReloading() : false;
    const int ammo = playerWeaponScript_ ? playerWeaponScript_->GetAmmo() : 0;
    const int maxAmmo = playerWeaponScript_ ? playerWeaponScript_->GetMaxAmmo() : 0;
    char ammoBuf[kTextBufferSize];
    Vector4 ammoColor = kDxTextColor;
    Vector4 barFillColor = kDxAmmoBarNormal;
    float barRatio = (maxAmmo > 0) ? std::clamp(static_cast<float>(ammo) / static_cast<float>(maxAmmo), kZero, kOne) : kZero;

    if (isReloading) {
        const int rTimer = playerWeaponScript_ ? playerWeaponScript_->GetReloadTimer() : 0;
        const int rDuration = playerWeaponScript_ ? playerWeaponScript_->GetReloadDuration() : 0;
        barRatio = (rDuration > 0)
            ? std::clamp(kOne - static_cast<float>(rTimer) / static_cast<float>(rDuration), kZero, kOne)
            : kZero;
        const int reloadPercent = static_cast<int>(barRatio * kPercentScale);
        snprintf(ammoBuf, sizeof(ammoBuf), "リロード中... %d%%", reloadPercent);
        const float blink = kBlinkBase + kBlinkAmp * std::sin(hudBlinkTimer_ * kReloadBlinkFreq);
        ammoColor = { kDxReloadingColor.x, kDxReloadingColor.y, kDxReloadingColor.z, blink };
        barFillColor = kDxReloadingColor;
    } else if (ammo <= 0) {
        snprintf(ammoBuf, sizeof(ammoBuf), "弾切れ！ [R] リロード");
        const float blink = kBlinkBase + kBlinkAmp * std::sin(hudBlinkTimer_ * kNoAmmoBlinkFreq);
        ammoColor = { kDxEmptyAmmoColor.x, kDxEmptyAmmoColor.y, kDxEmptyAmmoColor.z, blink };
        barFillColor = kDxEmptyAmmoColor;
        barRatio = kZero;
    } else {
        snprintf(ammoBuf, sizeof(ammoBuf), "弾薬  %d / %d", ammo, maxAmmo);
        const bool isLow = (ammo <= kAmmoLowAlertThreshold);
        ammoColor = isLow ? kDxAmmoAlert : kDxTextColor;
        barFillColor = isLow ? kDxAmmoAlert : kDxAmmoBarNormal;
    }

    const float textAreaH = kHudAmmoPanelHeight - kHudAmmoBarHeight - kHudAmmoBarPadding - kAmmoTextTopPad;
    Hud2DUtils::DrawTextCentered(
        hudAmmoTextObj_.get(), hudAmmoTextGen_.get(), ammoBuf, kUiFontName, kAmmoFontSize,
        ammoPanelX, ammoPanelY + kAmmoTextTopPad * kHalf, kHudAmmoPanelWidth, textAreaH, ammoColor);

    const float barX = ammoPanelX + kHudAmmoBarPadding;
    const float barY = ammoPanelY + kHudAmmoPanelHeight - kHudAmmoBarPadding - kHudAmmoBarHeight;
    const float barFullW = kHudAmmoPanelWidth - kHudAmmoBarPadding * kDouble;
    Hud2DUtils::DrawSprite(hudAmmoBarBgSprite_.get(), barX, barY, barFullW, kHudAmmoBarHeight, kDxHudHpBarBg);
    const float barFillW = barFullW * barRatio;
    if (barFillW > kBarMinVisibleWidth) {
        Hud2DUtils::DrawSprite(hudAmmoBarFillSprite_.get(), barX, barY, barFillW, kHudAmmoBarHeight, barFillColor);
    }
}

void CombatHudScript::RenderAreaPanelDirectX(float renderWidth) {
    const float areaPanelX = (renderWidth - kHudAreaPanelWidth) * kHalf;
    const float areaPanelY = isCompassEnabled_ ? (kCompassBarY + kCompassBarHeight + kHudAreaBelowCompassGap) : kHudAreaMarginTop;

    Hud2DUtils::DrawSprite(hudAreaBgSprite_.get(), areaPanelX, areaPanelY, kHudAreaPanelWidth, kHudAreaPanelHeight, kDxPanelBgColor);
    Hud2DUtils::DrawBorders(hudAreaBorders_, areaPanelX, areaPanelY, kHudAreaPanelWidth, kHudAreaPanelHeight, kDxPanelBorderColor);

    const float totalLen = routeMgr_ ? routeMgr_->GetTotalDistance() : kZero;
    const float progressRatio = (totalLen > kMinRouteDistanceEpsilon)
        ? std::clamp(phaseCtrl_->GetCurrentDistance() / totalLen, kZero, kOne)
        : kZero;
    const float progressPercent = progressRatio * kPercentScale;
    char areaBuf[kTextBufferSize];
    snprintf(
        areaBuf, sizeof(areaBuf), "AREA %d/%d   %3.0f%%",
        phaseCtrl_->GetCurrentArea() + 1, phaseCtrl_->GetMaxAreas(), progressPercent);

    const float textAreaH = kHudAreaPanelHeight - kHudAreaBarHeight - kHudAreaBarBottomPad - kAreaTextTopPad;
    Hud2DUtils::DrawTextCentered(
        hudAreaTextObj_.get(), hudAreaTextGen_.get(), areaBuf, kUiFontName, kAreaFontSize,
        areaPanelX, areaPanelY + kAreaTextTopPad * kHalf, kHudAreaPanelWidth, textAreaH, kDxTextColor);

    const float barX = areaPanelX + kHudAreaBarPadding;
    const float barY = areaPanelY + kHudAreaPanelHeight - kHudAreaBarBottomPad - kHudAreaBarHeight;
    const float barFullW = kHudAreaPanelWidth - kHudAreaBarPadding * kDouble;
    Hud2DUtils::DrawSprite(hudAreaBarBgSprite_.get(), barX, barY, barFullW, kHudAreaBarHeight, kDxHudHpBarBg);
    const float barFillW = barFullW * progressRatio;
    if (barFillW > kBarMinVisibleWidth) {
        Hud2DUtils::DrawSprite(hudAreaBarFillSprite_.get(), barX, barY, barFillW, kHudAreaBarHeight, kDxAreaBarFill);
    }
}

void CombatHudScript::RenderCompassDirectX() {
    auto* cameraMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    Vector3 dir = playerScript_ ? playerScript_->GetDirection() : kDefaultForwardDir;
    float baseYaw = std::atan2(dir.x, dir.z);
    float camYaw = camera->GetRotation().y;
    float diffYaw = camYaw - baseYaw;

    while (diffYaw > kPi) diffYaw -= kTwoPi;
    while (diffYaw < -kPi) diffYaw += kTwoPi;
    float relAngleDeg = diffYaw * (kHalfCircleDeg / kPi);

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    float centerX = kRenderWidth * kHalf;
    float barLeft = centerX - kCompassBarWidth * kHalf;
    float barRight = centerX + kCompassBarWidth * kHalf;
    float barTop = kCompassBarY;
    float barBottom = barTop + kCompassBarHeight;

    Hud2DUtils::DrawSprite(compassBgSprite_.get(), barLeft, barTop, kCompassBarWidth, kCompassBarHeight, kCompassBgColor);
    Hud2DUtils::DrawBorders(compassBorders_, barLeft, barTop, kCompassBarWidth, kCompassBarHeight, kCompassBorderColor);

    float pxPerDegree = kCompassBarWidth / kCompassFovDegrees;
    size_t tickIndex = 0;
    for (int deg = kCompassMinDeg; deg < kCompassMaxDeg; deg += kCompassTickStepDeg) {
        float delta = static_cast<float>(deg) - relAngleDeg;
        while (delta > kHalfCircleDeg) delta -= kFullCircleDeg;
        while (delta < -kHalfCircleDeg) delta += kFullCircleDeg;

        float screenX = centerX + delta * pxPerDegree;
        if (screenX >= barLeft + kCompassTickEdgeInset && screenX <= barRight - kCompassTickEdgeInset) {
            if (tickIndex < compassTickLines_.size()) {
                bool isMajor = (deg % kCompassMajorTickStepDeg == 0);
                float tickH = isMajor ? kCompassTickMajorHeight : kCompassTickMinorHeight;
                auto& line = compassTickLines_[tickIndex++];
                line->SetPoints({ screenX, barBottom - tickH }, { screenX, barBottom });
                line->Update();
                line->Draw(kWhiteTextureName, true);
            }
        }
    }

    for (auto& item : compassLabels_) {
        float delta = item.angleDeg - relAngleDeg;
        while (delta > kHalfCircleDeg) delta -= kFullCircleDeg;
        while (delta < -kHalfCircleDeg) delta += kFullCircleDeg;

        float screenX = centerX + delta * pxPerDegree;
        if (screenX >= barLeft + kCompassLabelEdgeInset && screenX <= barRight - kCompassLabelEdgeInset) {
            float textX = screenX - item.textWidth * kHalf;
            float textY = barTop + kCompassLabelOffsetY;
            item.textObj->SetPosition({ textX, textY, kZero });
            item.textObj->SetColor(item.color);
            item.textObj->Update();
            item.textObj->Draw(item.textGen->GetGpuHandle(), true);
        }
    }

    if (compassCenterMarker_) {
        compassCenterMarker_->SetPoints({ centerX, barTop }, { centerX, barTop + kCompassCenterMarkerHeight });
        compassCenterMarker_->Update();
        compassCenterMarker_->Draw(kWhiteTextureName, true);
    }
}

void CombatHudScript::RenderRestraintWarningDirectX() {
    if (!phaseCtrl_ || !phaseCtrl_->IsRestrained() || !restraintPanelBgSprite_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    float pulse = kRestraintPulseBase + kRestraintPulseAmp * std::sin(phaseCtrl_->GetRestraintPulseTimer());
    float remainRatio = phaseCtrl_->GetRestraintRemainingRatio();

    // 1. 画面四辺のパルス警告フレーム
    Vector4 edgeColor = kDxRestraintEdgeColor;
    edgeColor.w *= pulse;
    Hud2DUtils::DrawBorders(
        restraintScreenEdges_,
        kRestraintEdgeInset,
        kRestraintEdgeInset,
        kRenderWidth - kRestraintEdgeInset * kDouble,
        kRenderHeight - kRestraintEdgeInset * kDouble,
        edgeColor);

    // 2. 画面上部中央の警告パネル背景＆点滅枠線
    float panelX = (kRenderWidth - kRestraintPanelWidth) * kHalf;
    float panelY = kRestraintPanelTopMargin;
    Hud2DUtils::DrawSprite(restraintPanelBgSprite_.get(), panelX, panelY, kRestraintPanelWidth, kRestraintPanelHeight, kDxRestraintBgColor);

    Vector4 borderColor = kDxRestraintBorderColor;
    borderColor.w *= pulse;
    Hud2DUtils::DrawBorders(restraintPanelBorders_, panelX, panelY, kRestraintPanelWidth, kRestraintPanelHeight, borderColor);

    // 3. 警告タイトルテキスト
    bool isRushActive = phaseCtrl_->IsRestraintRushActive();
    TextTextureGenerator* activeTitleGen = isRushActive
        ? restraintRushTitleTextGen_.get()
        : restraintTitleTextGen_.get();
    float activeTitleW = isRushActive ? cachedRestraintRushTitleWidth_ : cachedRestraintTitleWidth_;
    float activeTitleH = isRushActive ? cachedRestraintRushTitleHeight_ : cachedRestraintTitleHeight_;
    if (restraintTitleTextObj_ && activeTitleGen && activeTitleW > kZero) {
        float titleX = panelX + (kRestraintPanelWidth - activeTitleW) * kHalf;
        float titleY = panelY + kRestraintTitleTopOffset;
        Vector4 titleColor = kDxRestraintTitleColor;
        titleColor.w = pulse;
        restraintTitleTextObj_->SetSize(activeTitleW, activeTitleH);
        restraintTitleTextObj_->SetPosition({ titleX, titleY, kZero });
        restraintTitleTextObj_->SetColor(titleColor);
        restraintTitleTextObj_->Update();
        restraintTitleTextObj_->Draw(activeTitleGen->GetGpuHandle(), true);
    }

    // 4. 残り時間カウントダウンテキスト（変化時のみテクスチャ再生成）
    if (restraintTimerTextObj_ && restraintTimerTextGen_) {
        float remainSec = phaseCtrl_->GetRestraintRemainingSeconds();
        char timerBuf[kTextBufferSize];
        snprintf(timerBuf, sizeof(timerBuf), "UNLOCK IN %.1f s", remainSec);
        std::string timerStr(timerBuf);

        if (timerStr != lastRenderedRestraintTimerText_) {
            if (restraintTimerTextGen_->Generate(timerStr, kUiFontName, kRestraintTimerFontSize, kTextAlignLeft, true, false, false)) {
                cachedRestraintTimerWidth_ = static_cast<float>(restraintTimerTextGen_->GetWidth());
                cachedRestraintTimerHeight_ = static_cast<float>(restraintTimerTextGen_->GetHeight());
                restraintTimerTextObj_->SetSize(cachedRestraintTimerWidth_, cachedRestraintTimerHeight_);
                lastRenderedRestraintTimerText_ = timerStr;
            }
        }
        if (cachedRestraintTimerWidth_ > kZero) {
            float timerX = panelX + (kRestraintPanelWidth - cachedRestraintTimerWidth_) * kHalf;
            float timerY = panelY + kRestraintTimerTopOffset;
            restraintTimerTextObj_->SetPosition({ timerX, timerY, kZero });
            restraintTimerTextObj_->SetColor(kDxRestraintTimerColor);
            restraintTimerTextObj_->Update();
            restraintTimerTextObj_->Draw(restraintTimerTextGen_->GetGpuHandle(), true);
        }
    }

    // 5. 解除カウントダウン・プログレスバー
    float barX = panelX + kRestraintBarPadding;
    float barY = panelY + kRestraintPanelHeight - kRestraintBarBottomMargin - kRestraintBarHeight;
    float barFullWidth = kRestraintPanelWidth - kRestraintBarPadding * kDouble;

    if (restraintBarBgSprite_) {
        restraintBarBgSprite_->SetPosition({ barX, barY, kZero });
        restraintBarBgSprite_->SetSize(barFullWidth, kRestraintBarHeight);
        restraintBarBgSprite_->GetMaterialData()->color = kDxRestraintBarBgColor;
        restraintBarBgSprite_->Update();
        restraintBarBgSprite_->Draw(kWhiteTextureName, true);
    }

    float currentBarWidth = barFullWidth * remainRatio;
    if (restraintBarFillSprite_ && currentBarWidth > kZero) {
        restraintBarFillSprite_->SetPosition({ barX, barY, kZero });
        restraintBarFillSprite_->SetSize(currentBarWidth, kRestraintBarHeight);
        restraintBarFillSprite_->GetMaterialData()->color = kDxRestraintBarFillColor;
        restraintBarFillSprite_->Update();
        restraintBarFillSprite_->Draw(kWhiteTextureName, true);
    }
}

void CombatHudScript::RenderHudPopupDirectX() {
    if (hudPopupTimer_ <= 0 || hudPopupText_.empty()) return;
    if (!hudPopupTextGen_ || !hudPopupTextObj_ || !hudPopupBgSprite_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);

    float progress = kOne - static_cast<float>(hudPopupTimer_) / static_cast<float>(kHudPopupDurationFrames);
    float fadeAlpha = (progress > kPopupFadeStartProgress)
        ? std::clamp((kOne - progress) / kPopupFadeSpan, kZero, kOne)
        : kOne;
    float popupY = kHudPopupBaseY - progress * kHudPopupRiseDist;

    hudPopupTextGen_->Generate(hudPopupText_, kUiFontName, kPopupFontSize, kTextAlignCenter, true, false, false);
    float tw = static_cast<float>(hudPopupTextGen_->GetWidth());
    float th = static_cast<float>(hudPopupTextGen_->GetHeight());

    float bgW = tw + kPopupPadX * kDouble;
    float bgH = th + kPopupPadY * kDouble;
    float bgX = (kRenderWidth - bgW) * kHalf;

    hudPopupBgSprite_->SetPosition({ bgX, popupY, kZero });
    hudPopupBgSprite_->SetSize(bgW, bgH);
    hudPopupBgSprite_->GetMaterialData()->color = { kPopupBgColor.x, kPopupBgColor.y, kPopupBgColor.z, kPopupBgColor.w * fadeAlpha };
    hudPopupBgSprite_->Update();
    hudPopupBgSprite_->Draw(kWhiteTextureName, true);

    Vector4 textCol = hudPopupColor_;
    textCol.w *= fadeAlpha;
    hudPopupTextObj_->SetSize(tw, th);
    hudPopupTextObj_->SetPosition({ bgX + kPopupPadX, popupY + kPopupPadY, kZero });
    hudPopupTextObj_->SetColor(textCol);
    hudPopupTextObj_->Update();
    hudPopupTextObj_->Draw(hudPopupTextGen_->GetGpuHandle(), true);
}

void CombatHudScript::RenderScreenOverlaysDirectX() {
    if (!phaseCtrl_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    // 1. 建物突入時の視界悪化スモーク
    float buildingBlindAlpha = phaseCtrl_->GetBuildingBlindAlpha();
    if (buildingBlindSprite_ && buildingBlindAlpha > kOverlayAlphaThreshold) {
        const Vector4 smokeColor = { kBuildingSmokeRgb.x, kBuildingSmokeRgb.y, kBuildingSmokeRgb.z, buildingBlindAlpha };
        Hud2DUtils::DrawSprite(buildingBlindSprite_.get(), kZero, kZero, kRenderWidth, kRenderHeight, smokeColor);
    }

    // 2. 発進・強化祝福の白フラッシュ
    if (flashSprite_ && flashAlpha_ > kOverlayAlphaThreshold) {
        flashSprite_->SetPosition({ kZero, kZero, kZero });
        flashSprite_->SetSize(kRenderWidth, kRenderHeight);
        flashSprite_->GetMaterialData()->color = { kWhiteRgb.x, kWhiteRgb.y, kWhiteRgb.z, flashAlpha_ };
        flashSprite_->Update();
        flashSprite_->Draw(kWhiteTextureName, true);
    }

    // 3. 新エリア開始時の暗転黒フェードイン（エリアクリア暗転は AreaClearCinematicScript が最前面担当）
    float drawPhaseFadeAlpha = phaseCtrl_->GetDrawPhaseFadeAlpha();
    if (transitionBlackSprite_ && drawPhaseFadeAlpha > kOverlayAlphaThreshold) {
        transitionBlackSprite_->SetPosition({ kZero, kZero, kZero });
        transitionBlackSprite_->SetSize(kRenderWidth, kRenderHeight);
        transitionBlackSprite_->GetMaterialData()->color = { kBlackRgb.x, kBlackRgb.y, kBlackRgb.z, drawPhaseFadeAlpha };
        transitionBlackSprite_->Update();
        transitionBlackSprite_->Draw(kWhiteTextureName, true);
    }
}
