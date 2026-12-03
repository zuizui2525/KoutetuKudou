#include "Scripts/Director/DrawRouteHudScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteCameraScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Editor/Viewport/GameViewWindow.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Input/Input.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include <algorithm>
#include <cmath>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(DrawRouteHudScript)

DrawRouteHudScript* DrawRouteHudScript::sInstance_ = nullptr;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kTwo = 2.0f;
    constexpr float kPulseWrapLimit = 1000.0f;
    constexpr int kLeftMouseButton = 0;
    constexpr int kRightMouseButton = 1;
    constexpr int kTextAlignLeft = 0;
    constexpr int kTextAlignCenter = 1;

    // 枠線・フォント・レイアウト定数
    constexpr float kGuidanceBorderThickness = 2.0f;
    constexpr float kLegendBorderThickness = 1.5f;
    constexpr float kCamToggleBorderThickness = 1.5f;
    constexpr float kFreeCamHintBorderThickness = 1.2f;
    constexpr float kGoBtnFontSize = 18.0f;
    constexpr float kResetBtnFontSize = 13.0f;
    constexpr float kGuidanceFontSize = 14.0f;
    constexpr float kHeaderTopPad = 8.0f;
    constexpr float kTextOffsetFromIcon = 10.0f;
    constexpr float kHintPadX = 12.0f;
    constexpr float kGuidanceHorizontalPad = 36.0f;
    constexpr float kFullAlphaScale = 1.00f;
    constexpr float kLegendMarkRadiusCircled = 4.9f;
    constexpr float kLegendMarkRadiusUnbound = 7.6f;
    constexpr float kLegendMarkLineThickness = 1.6f;
    constexpr float kLegendCoreDotRadius = 2.6f;

    // 配色定数
    constexpr Vector4 kPanelBgColor = { 10.0f / 255.0f, 15.0f / 255.0f, 28.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kPanelBorderColor = { 55.0f / 255.0f, 200.0f / 255.0f, 255.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kPanelConnectedBorderColor = { 65.0f / 255.0f, 245.0f / 255.0f, 175.0f / 255.0f, 255.0f / 255.0f };
    constexpr Vector4 kMapBuildingFillColor = { 58.0f / 255.0f, 76.0f / 255.0f, 106.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kTextColor = { 240.0f / 255.0f, 248.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kSubTextColor = { 175.0f / 255.0f, 205.0f / 255.0f, 230.0f / 255.0f, 1.0f };
    constexpr Vector4 kSolidWhite = { 1.0f, 1.0f, 1.0f, 1.0f };

    constexpr Vector4 kGoBtnNormalBg = { 18.0f / 255.0f, 155.0f / 255.0f, 90.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kGoBtnHoverBg = { 40.0f / 255.0f, 215.0f / 255.0f, 125.0f / 255.0f, 1.0f };
    constexpr Vector4 kResetBtnNormalBg = { 24.0f / 255.0f, 34.0f / 255.0f, 54.0f / 255.0f, 238.0f / 255.0f };
    constexpr Vector4 kResetBtnHoverBg = { 55.0f / 255.0f, 75.0f / 255.0f, 110.0f / 255.0f, 250.0f / 255.0f };

    constexpr Vector4 kGuidanceBgColor = { 8.0f / 255.0f, 14.0f / 255.0f, 26.0f / 255.0f, 242.0f / 255.0f };
    constexpr Vector4 kGuidanceBorderColor = { 55.0f / 255.0f, 200.0f / 255.0f, 255.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kStartTextColor = { 95.0f / 255.0f, 250.0f / 255.0f, 190.0f / 255.0f, 1.0f };

    constexpr Vector4 kCamAutoBg = { 12.0f / 255.0f, 32.0f / 255.0f, 56.0f / 255.0f, 242.0f / 255.0f };
    constexpr Vector4 kCamAutoHoverBg = { 26.0f / 255.0f, 66.0f / 255.0f, 108.0f / 255.0f, 250.0f / 255.0f };
    constexpr Vector4 kCamFreeBg = { 46.0f / 255.0f, 20.0f / 255.0f, 68.0f / 255.0f, 242.0f / 255.0f };
    constexpr Vector4 kCamFreeHoverBg = { 78.0f / 255.0f, 38.0f / 255.0f, 114.0f / 255.0f, 250.0f / 255.0f };
    constexpr Vector4 kCamFreeBorderColor = { 225.0f / 255.0f, 130.0f / 255.0f, 255.0f / 255.0f, 248.0f / 255.0f };

    const std::string kGuidanceDrawPrompt = "左下の2DマップをドラッグしてSTART(▲)からGOAL(◈)まで線を引いてください";
    const std::string kGuidanceGoalPrompt = "ルート完成！ [SPACE]キー または [GO!] ボタンで発進します";

    // 固定 4 辺枠線描画ヘルパー
    void DrawBoxBorders(
        std::unique_ptr<Line2DObject> borders[4],
        float minX, float minY, float maxX, float maxY, const Vector4& color) {
        borders[0]->SetPoints({ minX, minY }, { maxX, minY });
        borders[1]->SetPoints({ minX, maxY }, { maxX, maxY });
        borders[2]->SetPoints({ minX, minY }, { minX, maxY });
        borders[3]->SetPoints({ maxX, minY }, { maxX, maxY });
        for (int i = 0; i < 4; ++i) {
            borders[i]->GetMaterialData()->color = color;
            borders[i]->Update();
            borders[i]->Draw("white", true);
        }
    }

    // 2D 矩形ヒット判定ヘルパー
    bool IsPointInRect(float x, float y, float minX, float minY, float maxX, float maxY) {
        return (x >= minX && x <= maxX && y >= minY && y <= maxY);
    }
}

DrawRouteHudScript::DrawRouteHudScript()
    : ScriptComponent("DrawRouteHudScript") {
}

DrawRouteHudScript::~DrawRouteHudScript() {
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

    freeCamHintLine2Gen_.reset();
    freeCamHintLine2Obj_.reset();
    freeCamHintLine1Gen_.reset();
    freeCamHintLine1Obj_.reset();
    for (int i = 0; i < kBoxBorderCount; ++i) {
        freeCamHintBorders_[i].reset();
        camToggleBtnBorders_[i].reset();
        legendBorders_[i].reset();
        guidanceBorders_[i].reset();
    }
    freeCamHintBgSprite_.reset();
    camToggleTextFreeGen_.reset();
    camToggleTextAutoGen_.reset();
    camToggleTextObj_.reset();
    camToggleBtnSprite_.reset();
    for (int i = 0; i < kLegendSlotCount; ++i) {
        legendItemTextGens_[i].reset();
        legendItemTextObjs_[i].reset();
    }
    legendBuildingIconSprite_.reset();
    legendHeaderTextGen_.reset();
    legendHeaderTextObj_.reset();
    legendBgSprite_.reset();
    guidanceTextGen_.reset();
    guidanceTextObj_.reset();
    guidanceBgSprite_.reset();
    resetBtnTextGen_.reset();
    resetBtnTextObj_.reset();
    resetBtnSprite_.reset();
    goBtnTextGen_.reset();
    goBtnTextObj_.reset();
    goBtnSprite_.reset();

    overheadTagRenderer_.ReleaseResources();
    minimapView_.ReleaseResources();
    symbolRenderer_.ReleaseResources();
}

void DrawRouteHudScript::Awake() {
    sInstance_ = this;
    pulseAnimTimer_ = kZero;
    hoveredSpawnPoint_ = nullptr;
    hoveredTrap_ = nullptr;
    lastGuidanceText_.clear();
    minimapView_.ResetState();
    InvalidateFrameCaches();
}

void DrawRouteHudScript::Start() {
    ResolveDependencies();
    Ensure2DObjects();
}

void DrawRouteHudScript::OnUpdate() {
    InvalidateFrameCaches();
    if (!routeMgr_ || !drawRouteCam_ || !spawnMgr_) {
        ResolveDependencies();
    }
    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    if (!phaseCtrl || phaseCtrl->GetCurrentPhase() != GamePhaseControllerScript::Phase::DrawRoute) {
        hoveredSpawnPoint_ = nullptr;
        hoveredTrap_ = nullptr;
    }
}

void DrawRouteHudScript::InvalidateFrameCaches() {
    hasLegendCache_ = false;
    cachedLegendArea_ = -1;
    minimapView_.InvalidateFrameCache();
    overheadTagRenderer_.InvalidateFrameCache();
}

void DrawRouteHudScript::ResolveDependencies() {
    if (!drawRouteCam_) {
        drawRouteCam_ = DrawRouteCameraScript::GetInstance();
    }
    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene && scene->GetDirector()) {
        if (!routeMgr_) {
            routeMgr_ = scene->GetDirector()->GetScript<RouteManagerScript>();
        }
        if (!drawRouteCam_) {
            drawRouteCam_ = scene->GetDirector()->GetScript<DrawRouteCameraScript>();
        }
        if (!spawnMgr_) {
            spawnMgr_ = scene->GetDirector()->GetScript<EnemySpawnManagerScript>();
        }
    }
}

void DrawRouteHudScript::Ensure2DObjects() {
    if (is2DInitialized_) return;

    minimapView_.Initialize();
    overheadTagRenderer_.Initialize();

    // 1. GOサイン＆下部リセットボタン
    goBtnSprite_ = std::make_unique<SpriteObject>();
    goBtnSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goBtnSprite_.get());
    goBtnSprite_->SetSize(kGoButtonWidth, kGoButtonHeight);
    goBtnSprite_->GetMaterialData()->color = kGoBtnNormalBg;

    goBtnTextObj_ = std::make_unique<TextObject2D>();
    goBtnTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goBtnTextObj_.get());
    goBtnTextGen_ = std::make_unique<TextTextureGenerator>();
    goBtnTextGen_->Generate("▶ LAUNCH // GO! ◀", "Yu Gothic UI", kGoBtnFontSize, kTextAlignCenter, true, false, false);
    goBtnTextObj_->SetSize(static_cast<float>(goBtnTextGen_->GetWidth()), static_cast<float>(goBtnTextGen_->GetHeight()));
    goBtnTextObj_->SetColor(kSolidWhite);

    resetBtnSprite_ = std::make_unique<SpriteObject>();
    resetBtnSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(resetBtnSprite_.get());
    resetBtnSprite_->SetSize(kResetButtonWidth, kResetButtonHeight);
    resetBtnSprite_->GetMaterialData()->color = kResetBtnNormalBg;

    resetBtnTextObj_ = std::make_unique<TextObject2D>();
    resetBtnTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(resetBtnTextObj_.get());
    resetBtnTextGen_ = std::make_unique<TextTextureGenerator>();
    resetBtnTextGen_->Generate("↺ RESET ROUTE", "Yu Gothic UI", kResetBtnFontSize, kTextAlignCenter, true, false, false);
    resetBtnTextObj_->SetSize(static_cast<float>(resetBtnTextGen_->GetWidth()), static_cast<float>(resetBtnTextGen_->GetHeight()));
    resetBtnTextObj_->SetColor(kTextColor);

    // 2. ガイダンスパネル
    guidanceBgSprite_ = std::make_unique<SpriteObject>();
    guidanceBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(guidanceBgSprite_.get());
    guidanceBgSprite_->SetSize(kGuidancePanelWidth, kGuidancePanelHeight);
    guidanceBgSprite_->GetMaterialData()->color = kGuidanceBgColor;

    for (int i = 0; i < kBoxBorderCount; ++i) {
        guidanceBorders_[i] = std::make_unique<Line2DObject>();
        guidanceBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(guidanceBorders_[i].get());
        guidanceBorders_[i]->SetThickness(kGuidanceBorderThickness);
        guidanceBorders_[i]->GetMaterialData()->color = kGuidanceBorderColor;
    }

    guidanceTextObj_ = std::make_unique<TextObject2D>();
    guidanceTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(guidanceTextObj_.get());
    guidanceTextGen_ = std::make_unique<TextTextureGenerator>();
    lastGuidanceText_.clear();

    // 3. 画面右下 ギミック凡例パネル（全 10 種事前生成）
    legendBgSprite_ = std::make_unique<SpriteObject>();
    legendBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendBgSprite_.get());
    legendBgSprite_->SetSize(kMinLegendPanelWidth, cachedLegendPanelHeight_);

    for (int i = 0; i < kBoxBorderCount; ++i) {
        legendBorders_[i] = std::make_unique<Line2DObject>();
        legendBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(legendBorders_[i].get());
        legendBorders_[i]->SetThickness(kLegendBorderThickness);
    }

    legendBuildingIconSprite_ = std::make_unique<SpriteObject>();
    legendBuildingIconSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendBuildingIconSprite_.get());
    legendBuildingIconSprite_->SetSize(kLegendIconRadius * kTwo, kLegendIconRadius * kTwo);

    legendHeaderTextObj_ = std::make_unique<TextObject2D>();
    legendHeaderTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendHeaderTextObj_.get());
    legendHeaderTextGen_ = std::make_unique<TextTextureGenerator>();
    if (legendHeaderTextGen_->Generate(
            "GIMMICK LEGEND (マップ凡例)", "Yu Gothic UI", kLegendHeaderFontSize, kTextAlignCenter, true, false, false)) {
        legendHeaderWidth_ = static_cast<float>(legendHeaderTextGen_->GetWidth());
        legendHeaderTextObj_->SetSize(legendHeaderWidth_, static_cast<float>(legendHeaderTextGen_->GetHeight()));
    }

    const char* kLegendLabels[kLegendSlotCount] = {
        "通常敵 (並走・標準)",
        "俊足敵 (高速突撃)",
        "狙撃敵 (長距離射撃)",
        "爆弾敵 (空中迎撃可)",
        "重装敵 (高HP・高火力)",
        "ボス敵 (エリア最奥)",
        "拘束トラップ (一時停止)",
        "START (出発地点)",
        "GOAL (目的地)",
        "建物 (侵入ダメージ)"
    };
    for (int i = 0; i < kLegendSlotCount; ++i) {
        legendItemTextObjs_[i] = std::make_unique<TextObject2D>();
        legendItemTextObjs_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(legendItemTextObjs_[i].get());
        legendItemTextGens_[i] = std::make_unique<TextTextureGenerator>();
        if (legendItemTextGens_[i]->Generate(kLegendLabels[i], "Yu Gothic UI", kLegendLabelFontSize, kTextAlignLeft, true, false, false)) {
            const float tw = static_cast<float>(legendItemTextGens_[i]->GetWidth());
            const float th = static_cast<float>(legendItemTextGens_[i]->GetHeight());
            legendItemTextObjs_[i]->SetSize(tw, th);
            legendItemTextWidths_[i] = tw;
            legendItemTextHeights_[i] = th;
        }
    }

    // 4. カメラモード切替ボタン＆自由カメラ操作ヒント
    camToggleBtnSprite_ = std::make_unique<SpriteObject>();
    camToggleBtnSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(camToggleBtnSprite_.get());
    camToggleBtnSprite_->SetSize(kMinLegendPanelWidth, kCamToggleBtnHeight);

    freeCamHintBgSprite_ = std::make_unique<SpriteObject>();
    freeCamHintBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintBgSprite_.get());
    freeCamHintBgSprite_->SetSize(kMinLegendPanelWidth, kCamToggleBtnHeight);

    for (int i = 0; i < kBoxBorderCount; ++i) {
        camToggleBtnBorders_[i] = std::make_unique<Line2DObject>();
        camToggleBtnBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(camToggleBtnBorders_[i].get());
        camToggleBtnBorders_[i]->SetThickness(kCamToggleBorderThickness);

        freeCamHintBorders_[i] = std::make_unique<Line2DObject>();
        freeCamHintBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(freeCamHintBorders_[i].get());
        freeCamHintBorders_[i]->SetThickness(kFreeCamHintBorderThickness);
    }

    camToggleTextObj_ = std::make_unique<TextObject2D>();
    camToggleTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(camToggleTextObj_.get());

    camToggleTextAutoGen_ = std::make_unique<TextTextureGenerator>();
    if (camToggleTextAutoGen_->Generate("[C] カメラ: 自動見回し", "Yu Gothic UI", kCamToggleFontSize, kTextAlignCenter, true, false, false)) {
        camToggleAutoW_ = static_cast<float>(camToggleTextAutoGen_->GetWidth());
        camToggleAutoH_ = static_cast<float>(camToggleTextAutoGen_->GetHeight());
    }
    camToggleTextFreeGen_ = std::make_unique<TextTextureGenerator>();
    if (camToggleTextFreeGen_->Generate("[C] カメラ: 自由操作", "Yu Gothic UI", kCamToggleFontSize, kTextAlignCenter, true, false, false)) {
        camToggleFreeW_ = static_cast<float>(camToggleTextFreeGen_->GetWidth());
        camToggleFreeH_ = static_cast<float>(camToggleTextFreeGen_->GetHeight());
    }

    freeCamHintLine1Obj_ = std::make_unique<TextObject2D>();
    freeCamHintLine1Obj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintLine1Obj_.get());
    freeCamHintLine1Gen_ = std::make_unique<TextTextureGenerator>();
    if (freeCamHintLine1Gen_->Generate(
            "左ドラッグ: 視点回転 / WASD: 移動", "Yu Gothic UI", kFreeCamHintFontSize, kTextAlignLeft, true, false, false)) {
        freeCamHintLine1W_ = static_cast<float>(freeCamHintLine1Gen_->GetWidth());
        freeCamHintLine1H_ = static_cast<float>(freeCamHintLine1Gen_->GetHeight());
        freeCamHintLine1Obj_->SetSize(freeCamHintLine1W_, freeCamHintLine1H_);
    }

    freeCamHintLine2Obj_ = std::make_unique<TextObject2D>();
    freeCamHintLine2Obj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintLine2Obj_.get());
    freeCamHintLine2Gen_ = std::make_unique<TextTextureGenerator>();
    if (freeCamHintLine2Gen_->Generate(
            "Q・E / ホイール: 高さ調整", "Yu Gothic UI", kFreeCamHintFontSize, kTextAlignLeft, true, false, false)) {
        freeCamHintLine2W_ = static_cast<float>(freeCamHintLine2Gen_->GetWidth());
        freeCamHintLine2H_ = static_cast<float>(freeCamHintLine2Gen_->GetHeight());
        freeCamHintLine2Obj_->SetSize(freeCamHintLine2W_, freeCamHintLine2H_);
    }

    is2DInitialized_ = true;
}

const std::vector<int>& DrawRouteHudScript::GetActiveLegendSlots(int currentArea) {
    if (hasLegendCache_ && cachedLegendArea_ == currentArea) {
        return cachedLegendSlots_;
    }

    bool hasNormal = false;
    bool hasFast = false;
    bool hasShooter = false;
    bool hasBomber = false;
    bool hasHeavy = false;
    bool hasBoss = false;
    bool hasTrap = false;

    if (spawnMgr_) {
        for (auto* sp : spawnMgr_->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea) continue;
            switch (DrawRouteSymbolRenderer::ClassifySpawnIconKind(sp)) {
            case DrawRouteGimmickKind::Boss:    hasBoss = true;    break;
            case DrawRouteGimmickKind::Heavy:   hasHeavy = true;   break;
            case DrawRouteGimmickKind::Bomber:  hasBomber = true;  break;
            case DrawRouteGimmickKind::Fast:    hasFast = true;    break;
            case DrawRouteGimmickKind::Shooter: hasShooter = true; break;
            default:                            hasNormal = true;  break;
            }
        }
    }

    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (trap && trap->GetTargetArea() == currentArea) {
            hasTrap = true;
            break;
        }
    }

    cachedLegendSlots_.clear();
    cachedLegendSlots_.reserve(kLegendSlotCount);
    if (hasNormal) {
        cachedLegendSlots_.push_back(kLegendSlotNormal);
    }
    if (hasFast) {
        cachedLegendSlots_.push_back(kLegendSlotFast);
    }
    if (hasShooter) {
        cachedLegendSlots_.push_back(kLegendSlotShooter);
    }
    if (hasBomber) {
        cachedLegendSlots_.push_back(kLegendSlotBomber);
    }
    if (hasHeavy) {
        cachedLegendSlots_.push_back(kLegendSlotHeavy);
    }
    if (hasBoss) {
        cachedLegendSlots_.push_back(kLegendSlotBoss);
    }
    if (hasTrap) {
        cachedLegendSlots_.push_back(kLegendSlotTrap);
    }
    cachedLegendSlots_.push_back(kLegendSlotStart);
    cachedLegendSlots_.push_back(kLegendSlotGoal);
    cachedLegendSlots_.push_back(kLegendSlotBuilding);

    hasLegendCache_ = true;
    cachedLegendArea_ = currentArea;
    return cachedLegendSlots_;
}

float DrawRouteHudScript::ComputeRightPanelWidth(const std::vector<int>& activeSlots) const {
    float maxW = kMinLegendPanelWidth;
    maxW = (std::max)(maxW, legendHeaderWidth_ + kLegendPadding * kTwo);

    const float iconAndGapW = kLegendPadding + kLegendIconRadius * kTwo + kTextOffsetFromIcon + kLegendPadding;
    for (int slot : activeSlots) {
        if (slot >= 0 && slot < kLegendSlotCount) {
            maxW = (std::max)(maxW, iconAndGapW + legendItemTextWidths_[slot]);
        }
    }

    maxW = (std::max)(maxW, (std::max)(camToggleAutoW_, camToggleFreeW_) + kLegendPadding * kTwo);
    maxW = (std::max)(maxW, (std::max)(freeCamHintLine1W_, freeCamHintLine2W_) + kHintPadX * kTwo);
    return maxW;
}

float DrawRouteHudScript::ComputeLegendPanelHeight(size_t rowCount) const {
    return kLegendHeaderHeight + static_cast<float>(rowCount) * kLegendRowHeight + kLegendBottomPadding;
}

float DrawRouteHudScript::ComputeFreeCamHintHeight() const {
    return kFreeCamHintPadY * kTwo + freeCamHintLine1H_ + kFreeCamHintLineGap + freeCamHintLine2H_;
}

void DrawRouteHudScript::UpdateHoverTarget(
    int currentArea, const DrawRouteMapPanelLayout& layout,
    float targetMouseX, float targetMouseY, bool isMouseInsideView, bool isOverAnyUI) {
    EnemySpawnPointScript* prevSpawn = hoveredSpawnPoint_;
    RestraintTrapScript* prevTrap = hoveredTrap_;
    hoveredSpawnPoint_ = nullptr;
    hoveredTrap_ = nullptr;
    if (!isMouseInsideView || !routeMgr_) {
        return;
    }

    // 1. 2D ミニマップ内ホバー判定（最優先）
    if (IsPointInRect(targetMouseX, targetMouseY, layout.innerMinX, layout.innerMinY, layout.innerMaxX, layout.innerMaxY)) {
        minimapView_.HitTestMap(currentArea, layout, targetMouseX, targetMouseY, routeMgr_, spawnMgr_, hoveredSpawnPoint_, hoveredTrap_);
        return;
    }

    // 2. 3D プレビュー上空の IFF タグへの双方向ホバー判定（他 UI 上以外で反応）
    if (!isOverAnyUI) {
        overheadTagRenderer_.HitTest(
            currentArea, spawnMgr_, routeMgr_, prevSpawn, prevTrap,
            pulseAnimTimer_, targetMouseX, targetMouseY, hoveredSpawnPoint_, hoveredTrap_);
    }
}

bool DrawRouteHudScript::UpdateInput(RouteManagerScript* routeMgr, DrawRouteCameraScript* drawRouteCam) {
    if (routeMgr) {
        routeMgr_ = routeMgr;
    }
    if (drawRouteCam) {
        drawRouteCam_ = drawRouteCam;
    }

    auto* input = InputResource::GetInput();
    if (!input || !routeMgr_) {
        if (drawRouteCam_) {
            drawRouteCam_->UpdateCamera(false, false);
        }
        return false;
    }

    const Vector2 viewSize = GameViewWindow::GetGameViewSize();
    const Vector2 mousePos = GameViewWindow::GetMousePosition();
    if (viewSize.x <= kZero || viewSize.y <= kZero) {
        if (drawRouteCam_) {
            drawRouteCam_->UpdateCamera(false, false);
        }
        return false;
    }

    // マウスがゲーム画面外の場合は入力を無視し、自動見回しのみ継続
    if (!GameViewWindow::IsGameViewVisible() || !GameViewWindow::IsMouseOnGameView() ||
        mousePos.x < kZero || mousePos.x > viewSize.x || mousePos.y < kZero || mousePos.y > viewSize.y) {
        hoveredSpawnPoint_ = nullptr;
        hoveredTrap_ = nullptr;
        if (drawRouteCam_) {
            drawRouteCam_->UpdateCamera(false, false);
        }
        return false;
    }

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    const float targetMouseX = mousePos.x * (kRenderWidth / viewSize.x);
    const float targetMouseY = mousePos.y * (kRenderHeight / viewSize.y);

    const DrawRouteMapPanelLayout layout = minimapView_.ComputeLayout();
    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    const int activeArea = phaseCtrl ? phaseCtrl->GetCurrentArea() : 0;
    const std::vector<int>& activeSlots = GetActiveLegendSlots(activeArea);
    cachedRightPanelWidth_ = ComputeRightPanelWidth(activeSlots);
    cachedLegendPanelHeight_ = ComputeLegendPanelHeight(activeSlots.size());

    const float legendMinX = kRenderWidth - kLegendMarginRight - cachedRightPanelWidth_;
    const float legendMinY = layout.panelMaxY - cachedLegendPanelHeight_;
    const float legendMaxX = legendMinX + cachedRightPanelWidth_;
    const float legendMaxY = layout.panelMaxY;

    const float camToggleMinX = legendMinX;
    const float camToggleMinY = legendMinY - kCamToggleBtnGap - kCamToggleBtnHeight;
    const float camToggleMaxX = camToggleMinX + cachedRightPanelWidth_;
    const float camToggleMaxY = camToggleMinY + kCamToggleBtnHeight;

    const bool isFreeCamActive = (drawRouteCam_ != nullptr && drawRouteCam_->IsFreeRoam());
    const float freeHintH = ComputeFreeCamHintHeight();
    const float freeHintMinX = camToggleMinX;
    const float freeHintMinY = camToggleMinY - kCamToggleBtnGap - freeHintH;
    const float freeHintMaxX = freeHintMinX + cachedRightPanelWidth_;
    const float freeHintMaxY = freeHintMinY + freeHintH;

    const float goBtnMinX = (kRenderWidth - kGoButtonWidth) * kHalf;
    const float goBtnMinY = kRenderHeight - kGoButtonMarginBottom - kGoButtonHeight;
    const float goBtnMaxX = goBtnMinX + kGoButtonWidth;
    const float goBtnMaxY = goBtnMinY + kGoButtonHeight;

    const bool hasAnyRoute = (routeMgr_->HasReachedGoal() || routeMgr_->GetRawPoints().size() >= 2);
    const float resetBtnMinX = (kRenderWidth - kResetButtonWidth) * kHalf;
    const float resetBtnMinY = routeMgr_->HasReachedGoal()
        ? (goBtnMinY - kResetButtonHeight - kResetBtnSpacing)
        : (kRenderHeight - kGoButtonMarginBottom - kResetButtonHeight);
    const float resetBtnMaxX = resetBtnMinX + kResetButtonWidth;
    const float resetBtnMaxY = resetBtnMinY + kResetButtonHeight;

    const bool isMouseOver2DMapPanel = IsPointInRect(
        targetMouseX, targetMouseY, layout.panelMinX, layout.panelMinY, layout.panelMaxX, layout.panelMaxY);
    const bool isMouseOver2DMap = IsPointInRect(
        targetMouseX, targetMouseY, layout.innerMinX, layout.innerMinY, layout.innerMaxX, layout.innerMaxY);
    const bool isMouseOverLegend = IsPointInRect(
        targetMouseX, targetMouseY, legendMinX, legendMinY, legendMaxX, legendMaxY);
    const bool isMouseOverCamToggleBtn = IsPointInRect(
        targetMouseX, targetMouseY, camToggleMinX, camToggleMinY, camToggleMaxX, camToggleMaxY);
    const bool isMouseOverFreeCamHint = isFreeCamActive &&
        IsPointInRect(targetMouseX, targetMouseY, freeHintMinX, freeHintMinY, freeHintMaxX, freeHintMaxY);
    const bool isMouseOverGoBtn = routeMgr_->HasReachedGoal() &&
        IsPointInRect(targetMouseX, targetMouseY, goBtnMinX, goBtnMinY, goBtnMaxX, goBtnMaxY);
    const bool isMouseOverResetBtn = hasAnyRoute &&
        IsPointInRect(targetMouseX, targetMouseY, resetBtnMinX, resetBtnMinY, resetBtnMaxX, resetBtnMaxY);

    const bool isTrigger = input->MouseTrigger(kLeftMouseButton);
    const bool isPress = input->MousePress(kLeftMouseButton);
    const bool isRightTrigger = input->MouseTrigger(kRightMouseButton);

    // カメラモード切替（Cキー または カメラ切替ボタン）
    if (input->Trigger(DIK_C) || (isTrigger && isMouseOverCamToggleBtn)) {
        if (drawRouteCam_) {
            drawRouteCam_->ToggleMode();
        }
    }

    // 3D マップカメラの更新後に双方向ホバー判定を実施
    const bool isOverAnyUI = (isMouseOver2DMapPanel || isMouseOverLegend || isMouseOverCamToggleBtn ||
                              isMouseOverFreeCamHint || isMouseOverGoBtn || isMouseOverResetBtn);
    if (drawRouteCam_) {
        drawRouteCam_->UpdateCamera(true, !isOverAnyUI);
    }
    UpdateHoverTarget(activeArea, layout, targetMouseX, targetMouseY, true, isOverAnyUI);

    // 常時リセット機能（Rキー、マップ上右クリック、下部 RESET ROUTE ボタン）
    if (input->Trigger(DIK_R) || (isRightTrigger && isMouseOver2DMapPanel) ||
        (isTrigger && isMouseOverResetBtn)) {
        routeMgr_->ResetRoute();
        return false;
    }

    // GO ボタンまたは SPACE キーでカウントダウン開始要求（ゴール到達時のみ）
    if (routeMgr_->HasReachedGoal()) {
        if (input->Trigger(DIK_SPACE) || (isTrigger && isMouseOverGoBtn)) {
            return true;
        }
    }

    // ルート手書きは 2D マップ内側領域のみ受け付ける
    if (isMouseOver2DMap && layout.innerW > kZero && layout.innerH > kZero) {
        const Vector3 worldPos = minimapView_.ScreenToWorld(
            layout, targetMouseX, targetMouseY, activeArea,
            routeMgr_->GetCurrentAreaStartZ(), routeMgr_->GetCurrentAreaGoalZ(), spawnMgr_);
        routeMgr_->UpdateDrawing(worldPos, isTrigger, isPress);
    }
    return false;
}

void DrawRouteHudScript::Draw2D() {
    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    if (!phaseCtrl || phaseCtrl->GetCurrentPhase() != GamePhaseControllerScript::Phase::DrawRoute) {
        hoveredSpawnPoint_ = nullptr;
        hoveredTrap_ = nullptr;
        return;
    }

    if (!routeMgr_ || !drawRouteCam_ || !spawnMgr_) {
        ResolveDependencies();
    }
    Ensure2DObjects();

    pulseAnimTimer_ += kGoalPulseStep;
    if (pulseAnimTimer_ > kPulseWrapLimit) {
        pulseAnimTimer_ = std::fmod(pulseAnimTimer_, kPulseWrapLimit);
    }
    symbolRenderer_.BeginFrame();
    overheadTagRenderer_.BeginFrame();

    const int currentArea = phaseCtrl->GetCurrentArea();
    const int maxAreas = phaseCtrl->GetMaxAreas();

    // 1. 3D 上空コンパクト IFF タグを 2D HUD より奥に描画
    overheadTagRenderer_.Render(symbolRenderer_, currentArea, spawnMgr_, routeMgr_, hoveredSpawnPoint_, hoveredTrap_, pulseAnimTimer_);

    // 2. 2D タクティカルミニマップ＆脅威サマリー＆ホバー詳細カード
    minimapView_.Render(symbolRenderer_, currentArea, maxAreas, routeMgr_, spawnMgr_, hoveredSpawnPoint_, hoveredTrap_, pulseAnimTimer_);

    // 3. 画面右下 凡例パネル＆カメラ切替ボタン＆自由カメラ操作ヒント
    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    const Vector2 viewSize = GameViewWindow::GetGameViewSize();
    const Vector2 mousePos = GameViewWindow::GetMousePosition();
    const bool isMouseInsideView = (GameViewWindow::IsGameViewVisible() &&
                                    GameViewWindow::IsMouseOnGameView() &&
                                    viewSize.x > kZero && viewSize.y > kZero &&
                                    mousePos.x >= kZero && mousePos.x <= viewSize.x &&
                                    mousePos.y >= kZero && mousePos.y <= viewSize.y);
    float targetMouseX = -kRenderWidth;
    float targetMouseY = -kRenderHeight;
    if (isMouseInsideView) {
        targetMouseX = mousePos.x * (kRenderWidth / viewSize.x);
        targetMouseY = mousePos.y * (kRenderHeight / viewSize.y);
    }
    const DrawRouteMapPanelLayout layout = minimapView_.ComputeLayout();
    RenderMapLegendDirectX(currentArea, layout.panelMaxY, targetMouseX, targetMouseY);

    // 4. 上部ガイダンスパネル＆下部 GO / RESET ボタン
    RenderGuidanceDirectX();
    if (routeMgr_ && (routeMgr_->HasReachedGoal() || routeMgr_->GetRawPoints().size() >= 2)) {
        RenderGoSignDirectX(routeMgr_->HasReachedGoal());
    }
}

void DrawRouteHudScript::RenderMapLegendDirectX(int currentArea, float mapPanelMaxY, float targetMouseX, float targetMouseY) {
    if (!legendBgSprite_) return;

    const std::vector<int>& activeSlots = GetActiveLegendSlots(currentArea);
    cachedRightPanelWidth_ = ComputeRightPanelWidth(activeSlots);
    cachedLegendPanelHeight_ = ComputeLegendPanelHeight(activeSlots.size());

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    const float panelW = cachedRightPanelWidth_;
    const float panelH = cachedLegendPanelHeight_;
    const float panelX = kRenderWidth - kLegendMarginRight - panelW;
    const float panelY = mapPanelMaxY - panelH;

    // 1. 凡例パネル背景＆枠線
    legendBgSprite_->SetPosition({ panelX, panelY, kZero });
    legendBgSprite_->SetSize(panelW, panelH);
    legendBgSprite_->GetMaterialData()->color = kPanelBgColor;
    legendBgSprite_->Update();
    legendBgSprite_->Draw("white", true);
    DrawBoxBorders(legendBorders_, panelX, panelY, panelX + panelW, panelY + panelH, kPanelBorderColor);

    // 2. ヘッダーテキスト
    if (legendHeaderTextObj_ && legendHeaderTextGen_) {
        legendHeaderTextObj_->SetPosition({ panelX + kLegendPadding, panelY + kHeaderTopPad, kZero });
        legendHeaderTextObj_->SetColor(kPanelBorderColor);
        legendHeaderTextObj_->Update();
        legendHeaderTextObj_->Draw(legendHeaderTextGen_->GetGpuHandle(), true);
    }

    // 3. 現在エリアに登場する全ギミックの動的凡例行
    const float iconCenterX = panelX + kLegendPadding + kLegendIconRadius;
    const float textX = iconCenterX + kLegendIconRadius + kTextOffsetFromIcon;
    const bool hasReachedGoal = (routeMgr_ != nullptr && routeMgr_->HasReachedGoal());

    for (size_t row = 0; row < activeSlots.size(); ++row) {
        const int slot = activeSlots[row];
        const float rowCenterY = panelY + kLegendHeaderHeight + (static_cast<float>(row) + kHalf) * kLegendRowHeight;
        const Vector2 iconCenter = { iconCenterX, rowCenterY };

        if (slot == kLegendSlotBuilding && legendBuildingIconSprite_) {
            const float boxSize = kLegendIconRadius * kTwo;
            legendBuildingIconSprite_->SetSize(boxSize, boxSize);
            legendBuildingIconSprite_->GetMaterialData()->color = kMapBuildingFillColor;
            legendBuildingIconSprite_->SetPosition({ iconCenterX - kLegendIconRadius, rowCenterY - kLegendIconRadius, kZero });
            legendBuildingIconSprite_->Update();
            legendBuildingIconSprite_->Draw("white", true);
        } else {
            const DrawRouteGimmickKind kind = static_cast<DrawRouteGimmickKind>(slot);
            const bool isUnboundMark = (kind == DrawRouteGimmickKind::Start || kind == DrawRouteGimmickKind::Goal);
            const float circleR = isUnboundMark ? kZero : kLegendIconRadius;
            const float markR = isUnboundMark ? kLegendMarkRadiusUnbound : kLegendMarkRadiusCircled;
            symbolRenderer_.DrawGimmickSymbol(
                kind, iconCenter, circleR, markR, kLegendMarkLineThickness, kLegendCoreDotRadius,
                hasReachedGoal, kFullAlphaScale, false, false, pulseAnimTimer_);
        }

        if (legendItemTextObjs_[slot] && legendItemTextGens_[slot]) {
            const float textY = rowCenterY - legendItemTextHeights_[slot] * kHalf;
            legendItemTextObjs_[slot]->SetPosition({ textX, textY, kZero });
            legendItemTextObjs_[slot]->SetColor(kTextColor);
            legendItemTextObjs_[slot]->Update();
            legendItemTextObjs_[slot]->Draw(legendItemTextGens_[slot]->GetGpuHandle(), true);
        }
    }

    // 4. カメラモード切替トグルボタン
    if (!camToggleBtnSprite_) return;

    const float btnX = panelX;
    const float btnY = panelY - kCamToggleBtnGap - kCamToggleBtnHeight;
    const bool isHoverBtn = IsPointInRect(targetMouseX, targetMouseY, btnX, btnY, btnX + panelW, btnY + kCamToggleBtnHeight);
    const bool isFree = (drawRouteCam_ != nullptr && drawRouteCam_->IsFreeRoam());

    const Vector4 btnBg = isFree ? (isHoverBtn ? kCamFreeHoverBg : kCamFreeBg)
                                 : (isHoverBtn ? kCamAutoHoverBg : kCamAutoBg);
    const Vector4 btnBorder = isFree ? kCamFreeBorderColor : kPanelBorderColor;

    camToggleBtnSprite_->SetPosition({ btnX, btnY, kZero });
    camToggleBtnSprite_->SetSize(panelW, kCamToggleBtnHeight);
    camToggleBtnSprite_->GetMaterialData()->color = btnBg;
    camToggleBtnSprite_->Update();
    camToggleBtnSprite_->Draw("white", true);
    DrawBoxBorders(camToggleBtnBorders_, btnX, btnY, btnX + panelW, btnY + kCamToggleBtnHeight, btnBorder);

    TextTextureGenerator* btnGen = isFree ? camToggleTextFreeGen_.get() : camToggleTextAutoGen_.get();
    const float textW = isFree ? camToggleFreeW_ : camToggleAutoW_;
    const float textH = isFree ? camToggleFreeH_ : camToggleAutoH_;
    if (camToggleTextObj_ && btnGen && textW > kZero) {
        camToggleTextObj_->SetSize(textW, textH);
        camToggleTextObj_->SetPosition({ btnX + (panelW - textW) * kHalf, btnY + (kCamToggleBtnHeight - textH) * kHalf, kZero });
        camToggleTextObj_->SetColor(kTextColor);
        camToggleTextObj_->Update();
        camToggleTextObj_->Draw(btnGen->GetGpuHandle(), true);
    }

    // 5. 自由カメラモード中のみ操作ガイドパネルを表示
    if (isFree && freeCamHintBgSprite_) {
        const float hintH = ComputeFreeCamHintHeight();
        const float hintX = btnX;
        const float hintY = btnY - kCamToggleBtnGap - hintH;

        freeCamHintBgSprite_->SetPosition({ hintX, hintY, kZero });
        freeCamHintBgSprite_->SetSize(panelW, hintH);
        freeCamHintBgSprite_->GetMaterialData()->color = kPanelBgColor;
        freeCamHintBgSprite_->Update();
        freeCamHintBgSprite_->Draw("white", true);
        DrawBoxBorders(freeCamHintBorders_, hintX, hintY, hintX + panelW, hintY + hintH, kCamFreeBorderColor);

        const float line1Y = hintY + kFreeCamHintPadY;
        const float line2Y = line1Y + freeCamHintLine1H_ + kFreeCamHintLineGap;
        if (freeCamHintLine1Obj_ && freeCamHintLine1Gen_) {
            freeCamHintLine1Obj_->SetPosition({ hintX + kHintPadX, line1Y, kZero });
            freeCamHintLine1Obj_->SetColor(kTextColor);
            freeCamHintLine1Obj_->Update();
            freeCamHintLine1Obj_->Draw(freeCamHintLine1Gen_->GetGpuHandle(), true);
        }
        if (freeCamHintLine2Obj_ && freeCamHintLine2Gen_) {
            freeCamHintLine2Obj_->SetPosition({ hintX + kHintPadX, line2Y, kZero });
            freeCamHintLine2Obj_->SetColor(kSubTextColor);
            freeCamHintLine2Obj_->Update();
            freeCamHintLine2Obj_->Draw(freeCamHintLine2Gen_->GetGpuHandle(), true);
        }
    }
}

void DrawRouteHudScript::RenderGoSignDirectX(bool hasReachedGoal) {
    const Vector2 viewSize = GameViewWindow::GetGameViewSize();
    const Vector2 mousePos = GameViewWindow::GetMousePosition();
    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    float targetMouseX = kZero;
    float targetMouseY = kZero;
    if (viewSize.x > kZero && viewSize.y > kZero) {
        targetMouseX = mousePos.x * (kRenderWidth / viewSize.x);
        targetMouseY = mousePos.y * (kRenderHeight / viewSize.y);
    }

    const float goBtnMinX = (kRenderWidth - kGoButtonWidth) * kHalf;
    const float goBtnMinY = kRenderHeight - kGoButtonMarginBottom - kGoButtonHeight;
    const float goBtnMaxX = goBtnMinX + kGoButtonWidth;
    const float goBtnMaxY = goBtnMinY + kGoButtonHeight;

    const float resetBtnMinX = (kRenderWidth - kResetButtonWidth) * kHalf;
    const float resetBtnMinY = hasReachedGoal
        ? (goBtnMinY - kResetButtonHeight - kResetBtnSpacing)
        : (kRenderHeight - kGoButtonMarginBottom - kResetButtonHeight);
    const float resetBtnMaxX = resetBtnMinX + kResetButtonWidth;
    const float resetBtnMaxY = resetBtnMinY + kResetButtonHeight;

    const bool isHoverReset = IsPointInRect(targetMouseX, targetMouseY, resetBtnMinX, resetBtnMinY, resetBtnMaxX, resetBtnMaxY);
    const bool isHoverGo = hasReachedGoal && IsPointInRect(targetMouseX, targetMouseY, goBtnMinX, goBtnMinY, goBtnMaxX, goBtnMaxY);

    resetBtnSprite_->SetPosition({ resetBtnMinX, resetBtnMinY, kZero });
    resetBtnSprite_->SetSize(kResetButtonWidth, kResetButtonHeight);
    resetBtnSprite_->GetMaterialData()->color = isHoverReset ? kResetBtnHoverBg : kResetBtnNormalBg;
    resetBtnSprite_->Update();
    resetBtnSprite_->Draw("white", true);

    const float rTextX = resetBtnMinX + (kResetButtonWidth - resetBtnTextGen_->GetWidth()) * kHalf;
    const float rTextY = resetBtnMinY + (kResetButtonHeight - resetBtnTextGen_->GetHeight()) * kHalf;
    resetBtnTextObj_->SetPosition({ rTextX, rTextY, kZero });
    resetBtnTextObj_->Update();
    resetBtnTextObj_->Draw(resetBtnTextGen_->GetGpuHandle(), true);

    if (hasReachedGoal) {
        goBtnSprite_->SetPosition({ goBtnMinX, goBtnMinY, kZero });
        goBtnSprite_->SetSize(kGoButtonWidth, kGoButtonHeight);
        goBtnSprite_->GetMaterialData()->color = isHoverGo ? kGoBtnHoverBg : kGoBtnNormalBg;
        goBtnSprite_->Update();
        goBtnSprite_->Draw("white", true);

        const float gTextX = goBtnMinX + (kGoButtonWidth - goBtnTextGen_->GetWidth()) * kHalf;
        const float gTextY = goBtnMinY + (kGoButtonHeight - goBtnTextGen_->GetHeight()) * kHalf;
        goBtnTextObj_->SetPosition({ gTextX, gTextY, kZero });
        goBtnTextObj_->Update();
        goBtnTextObj_->Draw(goBtnTextGen_->GetGpuHandle(), true);
    }
}

void DrawRouteHudScript::RenderGuidanceDirectX() {
    if (!guidanceBgSprite_ || !guidanceTextObj_ || !guidanceTextGen_) return;

    const bool isGoal = (routeMgr_ && routeMgr_->HasReachedGoal());
    const std::string& currentPrompt = isGoal ? kGuidanceGoalPrompt : kGuidanceDrawPrompt;
    if (lastGuidanceText_ != currentPrompt) {
        lastGuidanceText_ = currentPrompt;
        guidanceTextGen_->Generate(currentPrompt, "Yu Gothic UI", kGuidanceFontSize, kTextAlignCenter, true, false, false);
        guidanceTextObj_->SetSize(static_cast<float>(guidanceTextGen_->GetWidth()), static_cast<float>(guidanceTextGen_->GetHeight()));
    }

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    const float panelW = (std::max)(kGuidancePanelWidth, static_cast<float>(guidanceTextGen_->GetWidth()) + kGuidanceHorizontalPad);
    const float panelX = (kRenderWidth - panelW) * kHalf;
    const float panelY = kGuidancePanelMarginTop;

    const Vector4 borderColor = isGoal ? kPanelConnectedBorderColor : kGuidanceBorderColor;
    const Vector4 textColor = isGoal ? kStartTextColor : kTextColor;

    guidanceBgSprite_->SetPosition({ panelX, panelY, kZero });
    guidanceBgSprite_->SetSize(panelW, kGuidancePanelHeight);
    guidanceBgSprite_->GetMaterialData()->color = kGuidanceBgColor;
    guidanceBgSprite_->Update();
    guidanceBgSprite_->Draw("white", true);
    DrawBoxBorders(guidanceBorders_, panelX, panelY, panelX + panelW, panelY + kGuidancePanelHeight, borderColor);

    const float textX = panelX + (panelW - guidanceTextGen_->GetWidth()) * kHalf;
    const float textY = panelY + (kGuidancePanelHeight - guidanceTextGen_->GetHeight()) * kHalf;
    guidanceTextObj_->SetPosition({ textX, textY, kZero });
    guidanceTextObj_->SetColor(textColor);
    guidanceTextObj_->Update();
    guidanceTextObj_->Draw(guidanceTextGen_->GetGpuHandle(), true);
}

void DrawRouteHudScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.35f, 0.85f, 1.0f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【DrawRoute 2Dミニマップ＆UI】");
    ImGui::Separator();

    const bool hasGoal = (routeMgr_ && routeMgr_->HasReachedGoal());
    ImGui::Text("ルート状態: %s", hasGoal ? "ゴール到達済み (発進待機)" : "ルート手書き待機中");
#endif
}
