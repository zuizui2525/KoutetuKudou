#include "Scripts/Director/CombatHudScript.h"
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
#ifdef _USEIMGUI
#include <imgui.h>
#endif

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
    constexpr int kFontWeightRegular = 0;
    constexpr int kFontWeightMedium = 1;

    // 共通パネル＆テキストカラー
    constexpr Vector4 kDxPanelBgColor = { 14.0f / 255.0f, 18.0f / 255.0f, 28.0f / 255.0f, 230.0f / 255.0f };
    constexpr Vector4 kDxPanelBorderColor = { 35.0f / 255.0f, 170.0f / 255.0f, 245.0f / 255.0f, 220.0f / 255.0f };
    constexpr Vector4 kDxTextColor = { 220.0f / 255.0f, 240.0f / 255.0f, 255.0f / 255.0f, 1.0f };

    // 走行戦闘HUD用カラー・閾値
    constexpr Vector4 kDxHudHpBarBg = { 10.0f / 255.0f, 15.0f / 255.0f, 20.0f / 255.0f, 220.0f / 255.0f };
    constexpr Vector4 kDxHpGreen = { 40.0f / 255.0f, 230.0f / 255.0f, 110.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxHpYellow = { 240.0f / 255.0f, 200.0f / 255.0f, 40.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxHpRed = { 240.0f / 255.0f, 50.0f / 255.0f, 50.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxAmmoAlert = { 255.0f / 255.0f, 140.0f / 255.0f, 30.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxReloadingColor = { 255.0f / 255.0f, 80.0f / 255.0f, 80.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxEmptyAmmoColor = { 1.0f, 0.25f, 0.25f, 1.0f };
    constexpr float kHudBorderThickness = 1.5f;
    constexpr float kHpHighRatioThreshold = 0.5f;
    constexpr float kHpMidRatioThreshold = 0.25f;
    constexpr float kHpLabelFontSize = 12.0f;
    constexpr float kHpLabelOffsetY = 5.0f;
    constexpr float kAmmoFontSize = 13.0f;
    constexpr float kAreaFontSize = 13.0f;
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
    constexpr float kPi = 3.1415926535f;
    constexpr float kTwoPi = 6.283185307f;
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

REGISTER_SCRIPT(CombatHudScript)

CombatHudScript::CombatHudScript()
    : ScriptComponent("CombatHudScript") {
}

CombatHudScript::~CombatHudScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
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
        if (!phaseCtrl_) phaseCtrl_ = scene->GetDirector()->GetScript<GamePhaseControllerScript>();
        if (!routeMgr_) routeMgr_ = scene->GetDirector()->GetScript<RouteManagerScript>();
        if (!areaClearCinematic_) areaClearCinematic_ = scene->GetDirector()->GetScript<AreaClearCinematicScript>();
    }

    if (scene && (!playerScript_ || !playerHealthScript_ || !playerWeaponScript_)) {
        for (const auto& obj : scene->GetGameObjects()) {
            if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                if (!playerScript_) playerScript_ = obj->GetComponent<PlayerControllerScript>();
                if (!playerHealthScript_) playerHealthScript_ = obj->GetComponent<PlayerHealthScript>();
                if (!playerWeaponScript_) playerWeaponScript_ = obj->GetComponent<PlayerWeaponScript>();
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
    hudHpBgSprite_ = std::make_unique<SpriteObject>();
    hudHpBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudHpBgSprite_.get());
    hudHpBgSprite_->SetSize(kHudHpPanelWidth, kHudHpPanelHeight);
    hudHpBgSprite_->GetMaterialData()->color = kDxPanelBgColor;

    hudHpBarBgSprite_ = std::make_unique<SpriteObject>();
    hudHpBarBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudHpBarBgSprite_.get());
    hudHpBarBgSprite_->SetSize(kHudHpPanelWidth - kHudHpBarPadding * kDouble, kHudHpBarHeight);
    hudHpBarBgSprite_->GetMaterialData()->color = kDxHudHpBarBg;

    hudHpBarFillSprite_ = std::make_unique<SpriteObject>();
    hudHpBarFillSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudHpBarFillSprite_.get());
    hudHpBarFillSprite_->SetSize(kHudHpPanelWidth - kHudHpBarPadding * kDouble, kHudHpBarHeight);
    hudHpBarFillSprite_->GetMaterialData()->color = kDxHpGreen;

    for (int i = 0; i < kBorderCount; ++i) {
        hudHpBorders_[i] = std::make_unique<Line2DObject>();
        hudHpBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(hudHpBorders_[i].get());
        hudHpBorders_[i]->SetThickness(kHudBorderThickness);
        hudHpBorders_[i]->GetMaterialData()->color = kDxPanelBorderColor;
    }

    hudHpTextObj_ = std::make_unique<TextObject2D>();
    hudHpTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudHpTextObj_.get());
    hudHpTextGen_ = std::make_unique<TextTextureGenerator>();

    // 2. 残弾数パネル用パーツ
    hudAmmoBgSprite_ = std::make_unique<SpriteObject>();
    hudAmmoBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudAmmoBgSprite_.get());
    hudAmmoBgSprite_->SetSize(kHudAmmoPanelWidth, kHudAmmoPanelHeight);
    hudAmmoBgSprite_->GetMaterialData()->color = kDxPanelBgColor;

    for (int i = 0; i < kBorderCount; ++i) {
        hudAmmoBorders_[i] = std::make_unique<Line2DObject>();
        hudAmmoBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(hudAmmoBorders_[i].get());
        hudAmmoBorders_[i]->SetThickness(kHudBorderThickness);
        hudAmmoBorders_[i]->GetMaterialData()->color = kDxPanelBorderColor;
    }

    hudAmmoTextObj_ = std::make_unique<TextObject2D>();
    hudAmmoTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudAmmoTextObj_.get());
    hudAmmoTextGen_ = std::make_unique<TextTextureGenerator>();

    // 3. エリア進行度パネル用パーツ
    hudAreaBgSprite_ = std::make_unique<SpriteObject>();
    hudAreaBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudAreaBgSprite_.get());
    hudAreaBgSprite_->SetSize(kHudAreaPanelWidth, kHudAreaPanelHeight);
    hudAreaBgSprite_->GetMaterialData()->color = kDxPanelBgColor;

    for (int i = 0; i < kBorderCount; ++i) {
        hudAreaBorders_[i] = std::make_unique<Line2DObject>();
        hudAreaBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(hudAreaBorders_[i].get());
        hudAreaBorders_[i]->SetThickness(kHudBorderThickness);
        hudAreaBorders_[i]->GetMaterialData()->color = kDxPanelBorderColor;
    }

    hudAreaTextObj_ = std::make_unique<TextObject2D>();
    hudAreaTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudAreaTextObj_.get());
    hudAreaTextGen_ = std::make_unique<TextTextureGenerator>();

    // 4. 画面上部コンパスHUD（方位バー）用パーツ
    compassBgSprite_ = std::make_unique<SpriteObject>();
    compassBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(compassBgSprite_.get());
    compassBgSprite_->SetSize(kCompassBarWidth, kCompassBarHeight);
    compassBgSprite_->GetMaterialData()->color = kCompassBgColor;

    for (int i = 0; i < kBorderCount; ++i) {
        compassBorders_[i] = std::make_unique<Line2DObject>();
        compassBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(compassBorders_[i].get());
        compassBorders_[i]->SetThickness(kCompassBorderThickness);
        compassBorders_[i]->GetMaterialData()->color = kCompassBorderColor;
    }

    compassCenterMarker_ = std::make_unique<Line2DObject>();
    compassCenterMarker_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(compassCenterMarker_.get());
    compassCenterMarker_->SetThickness(kCompassCenterMarkerThickness);
    compassCenterMarker_->GetMaterialData()->color = kCompassCenterMarkerColor;

    compassTickLines_.clear();
    compassTickLines_.reserve(kCompassTickPoolSize);
    for (int i = 0; i < kCompassTickPoolSize; ++i) {
        auto line = std::make_unique<Line2DObject>();
        line->Initialize();
        SceneHierarchy::GetInstance()->Unregister(line.get());
        line->SetThickness(kCompassTickThickness);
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
        item.textObj = std::make_unique<TextObject2D>();
        item.textObj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(item.textObj.get());
        item.textGen = std::make_unique<TextTextureGenerator>();
        if (item.textGen->Generate(def.text, kUiFontName, kCompassLabelFontSize, kFontWeightMedium, true, false, false)) {
            item.textWidth = static_cast<float>(item.textGen->GetWidth());
            item.textHeight = static_cast<float>(item.textGen->GetHeight());
            item.textObj->SetSize(item.textWidth, item.textHeight);
        }
        compassLabels_.push_back(std::move(item));
    }

    // 5. 拘束停止円トラップ警告HUDパーツ
    restraintPanelBgSprite_ = std::make_unique<SpriteObject>();
    restraintPanelBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(restraintPanelBgSprite_.get());
    restraintPanelBgSprite_->SetSize(kRestraintPanelWidth, kRestraintPanelHeight);

    for (int i = 0; i < kBorderCount; ++i) {
        restraintPanelBorders_[i] = std::make_unique<Line2DObject>();
        restraintPanelBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(restraintPanelBorders_[i].get());
        restraintPanelBorders_[i]->SetThickness(kRestraintBorderThickness);

        restraintScreenEdges_[i] = std::make_unique<Line2DObject>();
        restraintScreenEdges_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(restraintScreenEdges_[i].get());
        restraintScreenEdges_[i]->SetThickness(kRestraintEdgeThickness);
    }

    restraintBarBgSprite_ = std::make_unique<SpriteObject>();
    restraintBarBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(restraintBarBgSprite_.get());

    restraintBarFillSprite_ = std::make_unique<SpriteObject>();
    restraintBarFillSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(restraintBarFillSprite_.get());

    restraintTitleTextObj_ = std::make_unique<TextObject2D>();
    restraintTitleTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(restraintTitleTextObj_.get());
    restraintTitleTextGen_ = std::make_unique<TextTextureGenerator>();
    if (restraintTitleTextGen_->Generate("! MOVEMENT LOCKED - 拘束中 !", kUiFontName, kRestraintTitleFontSize, kFontWeightRegular, true, false, false)) {
        cachedRestraintTitleWidth_ = static_cast<float>(restraintTitleTextGen_->GetWidth());
        cachedRestraintTitleHeight_ = static_cast<float>(restraintTitleTextGen_->GetHeight());
        restraintTitleTextObj_->SetSize(cachedRestraintTitleWidth_, cachedRestraintTitleHeight_);
    }
    restraintRushTitleTextGen_ = std::make_unique<TextTextureGenerator>();
    if (restraintRushTitleTextGen_->Generate("! LOCKED - ENEMY RUSH 周囲警戒 !", kUiFontName, kRestraintTitleFontSize, kFontWeightRegular, true, false, false)) {
        cachedRestraintRushTitleWidth_ = static_cast<float>(restraintRushTitleTextGen_->GetWidth());
        cachedRestraintRushTitleHeight_ = static_cast<float>(restraintRushTitleTextGen_->GetHeight());
    }

    restraintTimerTextObj_ = std::make_unique<TextObject2D>();
    restraintTimerTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(restraintTimerTextObj_.get());
    restraintTimerTextGen_ = std::make_unique<TextTextureGenerator>();

    // 6. HUDポップアップパーツ
    hudPopupBgSprite_ = std::make_unique<SpriteObject>();
    hudPopupBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudPopupBgSprite_.get());

    hudPopupTextObj_ = std::make_unique<TextObject2D>();
    hudPopupTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hudPopupTextObj_.get());
    hudPopupTextGen_ = std::make_unique<TextTextureGenerator>();

    // 7. 全画面オーバーレイ用スプライト（建物スモーク・白フラッシュ・新エリア明転黒フェードイン）
    buildingBlindSprite_ = std::make_unique<SpriteObject>();
    buildingBlindSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(buildingBlindSprite_.get());
    buildingBlindSprite_->SetSize(kRenderWidth, kRenderHeight);
    buildingBlindSprite_->GetMaterialData()->color = kBuildingSmokeRgb;

    flashSprite_ = std::make_unique<SpriteObject>();
    flashSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(flashSprite_.get());
    flashSprite_->SetSize(kRenderWidth, kRenderHeight);
    flashSprite_->GetMaterialData()->color = kWhiteRgb;

    transitionBlackSprite_ = std::make_unique<SpriteObject>();
    transitionBlackSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(transitionBlackSprite_.get());
    transitionBlackSprite_->SetSize(kRenderWidth, kRenderHeight);
    transitionBlackSprite_->GetMaterialData()->color = kBlackRgb;

    is2DInitialized_ = true;
}

void CombatHudScript::RenderPlayHUDDirectX() {
    if (!playerScript_ || !phaseCtrl_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    // 1. 自機HPパネル描画（画面左下）
    float hpPanelX = kHudHpMarginLeft;
    float hpPanelY = kRenderHeight - kHudHpMarginBottom - kHudHpPanelHeight;

    hudHpBgSprite_->SetPosition({ hpPanelX, hpPanelY, kZero });
    hudHpBgSprite_->SetSize(kHudHpPanelWidth, kHudHpPanelHeight);
    hudHpBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    hudHpBgSprite_->Update();
    hudHpBgSprite_->Draw(kWhiteTextureName, true);

    hudHpBorders_[0]->SetPoints({ hpPanelX, hpPanelY }, { hpPanelX + kHudHpPanelWidth, hpPanelY });
    hudHpBorders_[1]->SetPoints({ hpPanelX, hpPanelY + kHudHpPanelHeight }, { hpPanelX + kHudHpPanelWidth, hpPanelY + kHudHpPanelHeight });
    hudHpBorders_[2]->SetPoints({ hpPanelX, hpPanelY }, { hpPanelX, hpPanelY + kHudHpPanelHeight });
    hudHpBorders_[3]->SetPoints({ hpPanelX + kHudHpPanelWidth, hpPanelY }, { hpPanelX + kHudHpPanelWidth, hpPanelY + kHudHpPanelHeight });
    for (int i = 0; i < kBorderCount; ++i) {
        hudHpBorders_[i]->Update();
        hudHpBorders_[i]->Draw(kWhiteTextureName, true);
    }

    float barX = hpPanelX + kHudHpBarPadding;
    float barY = hpPanelY + kHudHpPanelHeight - kHudHpBarPadding - kHudHpBarHeight;
    float barFullWidth = kHudHpPanelWidth - kHudHpBarPadding * kDouble;
    hudHpBarBgSprite_->SetPosition({ barX, barY, kZero });
    hudHpBarBgSprite_->SetSize(barFullWidth, kHudHpBarHeight);
    hudHpBarBgSprite_->Update();
    hudHpBarBgSprite_->Draw(kWhiteTextureName, true);

    int hp = playerHealthScript_ ? playerHealthScript_->GetHp() : 0;
    int maxHp = playerHealthScript_ ? playerHealthScript_->GetMaxHp() : 0;
    float hpRatio = (maxHp > 0) ? std::clamp(static_cast<float>(hp) / static_cast<float>(maxHp), kZero, kOne) : kZero;
    float barCurrentWidth = barFullWidth * hpRatio;
    if (barCurrentWidth > kZero) {
        hudHpBarFillSprite_->SetPosition({ barX, barY, kZero });
        hudHpBarFillSprite_->SetSize(barCurrentWidth, kHudHpBarHeight);
        Vector4 hpColor = (hpRatio > kHpHighRatioThreshold) ? kDxHpGreen : ((hpRatio > kHpMidRatioThreshold) ? kDxHpYellow : kDxHpRed);
        hudHpBarFillSprite_->GetMaterialData()->color = hpColor;
        hudHpBarFillSprite_->Update();
        hudHpBarFillSprite_->Draw(kWhiteTextureName, true);
    }

    if (hudHpTextGen_->Generate("HP", kUiFontName, kHpLabelFontSize, kFontWeightRegular, true, false, false)) {
        hudHpTextObj_->SetSize(static_cast<float>(hudHpTextGen_->GetWidth()), static_cast<float>(hudHpTextGen_->GetHeight()));
    }
    hudHpTextObj_->SetPosition({ barX, hpPanelY + kHpLabelOffsetY, kZero });
    hudHpTextObj_->SetColor(kDxTextColor);
    hudHpTextObj_->Update();
    hudHpTextObj_->Draw(hudHpTextGen_->GetGpuHandle(), true);

    // 2. 残弾数パネル描画（画面右下）
    float ammoPanelX = kRenderWidth - kHudAmmoMarginRight - kHudAmmoPanelWidth;
    float ammoPanelY = kRenderHeight - kHudAmmoMarginBottom - kHudAmmoPanelHeight;

    hudAmmoBgSprite_->SetPosition({ ammoPanelX, ammoPanelY, kZero });
    hudAmmoBgSprite_->SetSize(kHudAmmoPanelWidth, kHudAmmoPanelHeight);
    hudAmmoBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    hudAmmoBgSprite_->Update();
    hudAmmoBgSprite_->Draw(kWhiteTextureName, true);

    hudAmmoBorders_[0]->SetPoints({ ammoPanelX, ammoPanelY }, { ammoPanelX + kHudAmmoPanelWidth, ammoPanelY });
    hudAmmoBorders_[1]->SetPoints({ ammoPanelX, ammoPanelY + kHudAmmoPanelHeight }, { ammoPanelX + kHudAmmoPanelWidth, ammoPanelY + kHudAmmoPanelHeight });
    hudAmmoBorders_[2]->SetPoints({ ammoPanelX, ammoPanelY }, { ammoPanelX, ammoPanelY + kHudAmmoPanelHeight });
    hudAmmoBorders_[3]->SetPoints({ ammoPanelX + kHudAmmoPanelWidth, ammoPanelY }, { ammoPanelX + kHudAmmoPanelWidth, ammoPanelY + kHudAmmoPanelHeight });
    for (int i = 0; i < kBorderCount; ++i) {
        hudAmmoBorders_[i]->Update();
        hudAmmoBorders_[i]->Draw(kWhiteTextureName, true);
    }

    bool isReloading = playerWeaponScript_ ? playerWeaponScript_->IsReloading() : false;
    int ammo = playerWeaponScript_ ? playerWeaponScript_->GetAmmo() : 0;
    int maxAmmo = playerWeaponScript_ ? playerWeaponScript_->GetMaxAmmo() : 0;
    char ammoBuf[kTextBufferSize];
    Vector4 ammoColor = kDxTextColor;

    if (isReloading) {
        int rTimer = playerWeaponScript_ ? playerWeaponScript_->GetReloadTimer() : 0;
        int rDuration = playerWeaponScript_ ? playerWeaponScript_->GetReloadDuration() : 0;
        float reloadProgress = (rDuration > 0) ? std::clamp(kOne - static_cast<float>(rTimer) / static_cast<float>(rDuration), kZero, kOne) : kZero;
        int reloadPercent = static_cast<int>(reloadProgress * kPercentScale);
        snprintf(ammoBuf, sizeof(ammoBuf), "RELOADING... %d%%", reloadPercent);
        float blink = kBlinkBase + kBlinkAmp * std::sin(hudBlinkTimer_ * kReloadBlinkFreq);
        ammoColor = { kDxReloadingColor.x, kDxReloadingColor.y, kDxReloadingColor.z, blink };
    } else if (ammo <= 0) {
        snprintf(ammoBuf, sizeof(ammoBuf), "EMPTY! [R] RELOAD");
        float blink = kBlinkBase + kBlinkAmp * std::sin(hudBlinkTimer_ * kNoAmmoBlinkFreq);
        ammoColor = { kDxEmptyAmmoColor.x, kDxEmptyAmmoColor.y, kDxEmptyAmmoColor.z, blink };
    } else {
        snprintf(ammoBuf, sizeof(ammoBuf), "AMMO: %d / %d", ammo, maxAmmo);
        ammoColor = (ammo <= kAmmoLowAlertThreshold) ? kDxAmmoAlert : kDxTextColor;
    }

    if (hudAmmoTextGen_->Generate(ammoBuf, kUiFontName, kAmmoFontSize, kFontWeightMedium, true, false, false)) {
        hudAmmoTextObj_->SetSize(static_cast<float>(hudAmmoTextGen_->GetWidth()), static_cast<float>(hudAmmoTextGen_->GetHeight()));
    }
    float ammoTextX = ammoPanelX + (kHudAmmoPanelWidth - hudAmmoTextGen_->GetWidth()) * kHalf;
    float ammoTextY = ammoPanelY + (kHudAmmoPanelHeight - hudAmmoTextGen_->GetHeight()) * kHalf;
    hudAmmoTextObj_->SetPosition({ ammoTextX, ammoTextY, kZero });
    hudAmmoTextObj_->SetColor(ammoColor);
    hudAmmoTextObj_->Update();
    hudAmmoTextObj_->Draw(hudAmmoTextGen_->GetGpuHandle(), true);

    // 3. エリア進行度パネル描画（画面上部中央）
    float areaPanelX = (kRenderWidth - kHudAreaPanelWidth) * kHalf;
    float areaPanelY = isCompassEnabled_ ? (kCompassBarY + kCompassBarHeight + kHudAreaBelowCompassGap) : kHudAreaMarginTop;

    hudAreaBgSprite_->SetPosition({ areaPanelX, areaPanelY, kZero });
    hudAreaBgSprite_->SetSize(kHudAreaPanelWidth, kHudAreaPanelHeight);
    hudAreaBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    hudAreaBgSprite_->Update();
    hudAreaBgSprite_->Draw(kWhiteTextureName, true);

    hudAreaBorders_[0]->SetPoints({ areaPanelX, areaPanelY }, { areaPanelX + kHudAreaPanelWidth, areaPanelY });
    hudAreaBorders_[1]->SetPoints({ areaPanelX, areaPanelY + kHudAreaPanelHeight }, { areaPanelX + kHudAreaPanelWidth, areaPanelY + kHudAreaPanelHeight });
    hudAreaBorders_[2]->SetPoints({ areaPanelX, areaPanelY }, { areaPanelX, areaPanelY + kHudAreaPanelHeight });
    hudAreaBorders_[3]->SetPoints({ areaPanelX + kHudAreaPanelWidth, areaPanelY }, { areaPanelX + kHudAreaPanelWidth, areaPanelY + kHudAreaPanelHeight });
    for (int i = 0; i < kBorderCount; ++i) {
        hudAreaBorders_[i]->Update();
        hudAreaBorders_[i]->Draw(kWhiteTextureName, true);
    }

    float totalLen = routeMgr_ ? routeMgr_->GetTotalDistance() : kZero;
    float progress = (totalLen > kMinRouteDistanceEpsilon)
        ? std::clamp((phaseCtrl_->GetCurrentDistance() / totalLen) * kPercentScale, kZero, kPercentScale)
        : kZero;
    char areaBuf[kTextBufferSize];
    snprintf(areaBuf, sizeof(areaBuf), "AREA %d/%d  [ %3.0f%% ]", phaseCtrl_->GetCurrentArea() + 1, phaseCtrl_->GetMaxAreas(), progress);
    if (hudAreaTextGen_->Generate(areaBuf, kUiFontName, kAreaFontSize, kFontWeightMedium, true, false, false)) {
        hudAreaTextObj_->SetSize(static_cast<float>(hudAreaTextGen_->GetWidth()), static_cast<float>(hudAreaTextGen_->GetHeight()));
    }
    float areaTextX = areaPanelX + (kHudAreaPanelWidth - hudAreaTextGen_->GetWidth()) * kHalf;
    float areaTextY = areaPanelY + (kHudAreaPanelHeight - hudAreaTextGen_->GetHeight()) * kHalf;
    hudAreaTextObj_->SetPosition({ areaTextX, areaTextY, kZero });
    hudAreaTextObj_->SetColor(kDxTextColor);
    hudAreaTextObj_->Update();
    hudAreaTextObj_->Draw(hudAreaTextGen_->GetGpuHandle(), true);

    // 4. 画面上部コンパスHUD（方位バー）の描画
    if (isCompassEnabled_) {
        RenderCompassDirectX();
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

    if (compassBgSprite_) {
        compassBgSprite_->SetPosition({ barLeft, barTop, kZero });
        compassBgSprite_->SetSize(kCompassBarWidth, kCompassBarHeight);
        compassBgSprite_->Update();
        compassBgSprite_->Draw(kWhiteTextureName, true);
    }

    if (compassBorders_[0]) {
        compassBorders_[0]->SetPoints({ barLeft, barTop }, { barRight, barTop });
        compassBorders_[1]->SetPoints({ barLeft, barBottom }, { barRight, barBottom });
        compassBorders_[2]->SetPoints({ barLeft, barTop }, { barLeft, barBottom });
        compassBorders_[3]->SetPoints({ barRight, barTop }, { barRight, barBottom });
        for (int i = 0; i < kBorderCount; ++i) {
            compassBorders_[i]->Update();
            compassBorders_[i]->Draw(kWhiteTextureName, true);
        }
    }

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
    restraintScreenEdges_[0]->SetPoints({ kRestraintEdgeInset, kRestraintEdgeInset }, { kRenderWidth - kRestraintEdgeInset, kRestraintEdgeInset });
    restraintScreenEdges_[1]->SetPoints({ kRestraintEdgeInset, kRenderHeight - kRestraintEdgeInset }, { kRenderWidth - kRestraintEdgeInset, kRenderHeight - kRestraintEdgeInset });
    restraintScreenEdges_[2]->SetPoints({ kRestraintEdgeInset, kRestraintEdgeInset }, { kRestraintEdgeInset, kRenderHeight - kRestraintEdgeInset });
    restraintScreenEdges_[3]->SetPoints({ kRenderWidth - kRestraintEdgeInset, kRestraintEdgeInset }, { kRenderWidth - kRestraintEdgeInset, kRenderHeight - kRestraintEdgeInset });
    for (int i = 0; i < kBorderCount; ++i) {
        restraintScreenEdges_[i]->GetMaterialData()->color = edgeColor;
        restraintScreenEdges_[i]->Update();
        restraintScreenEdges_[i]->Draw(kWhiteTextureName, true);
    }

    // 2. 画面上部中央の警告パネル背景＆点滅枠線
    float panelX = (kRenderWidth - kRestraintPanelWidth) * kHalf;
    float panelY = kRestraintPanelTopMargin;

    restraintPanelBgSprite_->SetPosition({ panelX, panelY, kZero });
    restraintPanelBgSprite_->SetSize(kRestraintPanelWidth, kRestraintPanelHeight);
    restraintPanelBgSprite_->GetMaterialData()->color = kDxRestraintBgColor;
    restraintPanelBgSprite_->Update();
    restraintPanelBgSprite_->Draw(kWhiteTextureName, true);

    Vector4 borderColor = kDxRestraintBorderColor;
    borderColor.w *= pulse;
    restraintPanelBorders_[0]->SetPoints({ panelX, panelY }, { panelX + kRestraintPanelWidth, panelY });
    restraintPanelBorders_[1]->SetPoints({ panelX, panelY + kRestraintPanelHeight }, { panelX + kRestraintPanelWidth, panelY + kRestraintPanelHeight });
    restraintPanelBorders_[2]->SetPoints({ panelX, panelY }, { panelX, panelY + kRestraintPanelHeight });
    restraintPanelBorders_[3]->SetPoints({ panelX + kRestraintPanelWidth, panelY }, { panelX + kRestraintPanelWidth, panelY + kRestraintPanelHeight });
    for (int i = 0; i < kBorderCount; ++i) {
        restraintPanelBorders_[i]->GetMaterialData()->color = borderColor;
        restraintPanelBorders_[i]->Update();
        restraintPanelBorders_[i]->Draw(kWhiteTextureName, true);
    }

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
            if (restraintTimerTextGen_->Generate(timerStr, kUiFontName, kRestraintTimerFontSize, kFontWeightRegular, true, false, false)) {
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

    hudPopupTextGen_->Generate(hudPopupText_, kUiFontName, kPopupFontSize, kFontWeightMedium, true, false, false);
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
        buildingBlindSprite_->SetPosition({ kZero, kZero, kZero });
        buildingBlindSprite_->SetSize(kRenderWidth, kRenderHeight);
        buildingBlindSprite_->GetMaterialData()->color = { kBuildingSmokeRgb.x, kBuildingSmokeRgb.y, kBuildingSmokeRgb.z, buildingBlindAlpha };
        buildingBlindSprite_->Update();
        buildingBlindSprite_->Draw(kWhiteTextureName, true);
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
