#include "Scripts/Director/DrawRouteHudScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteCameraScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Circle/Circle2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Debug/GameViewWindow.h"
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
#include <cstdio>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(DrawRouteHudScript)

DrawRouteHudScript* DrawRouteHudScript::sInstance_ = nullptr;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kTwo = 2.0f;
    constexpr float kMinPositive = 0.001f;
    constexpr float kMinInnerRadius = 1.0f;
    constexpr int kLeftMouseButton = 0;
    constexpr int kRightMouseButton = 1;
    constexpr int kGridLineCount = 4;
    constexpr int kHorizontalGridCount = 3;
    constexpr int kBossDiamondEdgeCount = 4;
    constexpr size_t kTitleBufferSize = 64;
    constexpr float kColorByteMax = 255.0f;

    // テキスト・枠線・レイアウト補助定数
    constexpr float kMapBorderThickNormal = 1.5f;
    constexpr float kMapBorderThickConnected = 2.0f;
    constexpr float kMapInnerBorderThickness = 1.0f;
    constexpr float kGridLineThickness = 1.0f;
    constexpr float kGuidanceBorderThickness = 2.0f;
    constexpr float kLegendBorderThickness = 1.5f;
    constexpr float kCamToggleBorderThickness = 1.5f;
    constexpr float kFreeCamHintBorderThickness = 1.2f;
    constexpr float kMapTitleTopPad = 10.0f;
    constexpr float kMapTitleFontSize = 12.0f;
    constexpr float kMapResetBtnFontSize = 11.0f;
    constexpr float kGoBtnFontSize = 18.0f;
    constexpr float kResetBtnFontSize = 13.0f;
    constexpr float kGuidanceFontSize = 14.0f;
    constexpr int kFontWeightRegular = 0;
    constexpr int kFontWeightMedium = 1;

    // ミニマップ内ギミック描画定数
    constexpr float kMapEnemyFillAlpha = 0.24f;
    constexpr float kMapRingThickness = 1.6f;
    constexpr float kMapEnemyRingAlpha = 0.88f;
    constexpr float kMinMapCircleRadius = 6.0f;
    constexpr float kBossDiamondThickness = 1.8f;
    constexpr float kBossDiamondRadiusRatio = 0.65f;
    constexpr float kMapTrapFillAlpha = 0.28f;
    constexpr float kMapTrapRingAlpha = 0.95f;
    constexpr float kMapTrapInnerRingAlpha = 0.78f;
    constexpr float kMapTrapRingThickness = 1.8f;
    constexpr float kMapTrapInnerRingThickness = 1.3f;
    constexpr float kMinMapTrapRadius = 7.5f;
    constexpr float kMinTrapInnerRingDrawRadius = 2.0f;
    constexpr float kGoalPulseRingThickness = 1.5f;

    // 凡例・カメラボタン描画定数
    constexpr float kHeaderTopPad = 7.0f;
    constexpr float kIconRingThickness = 1.6f;
    constexpr float kTrapInnerRingThickness = 1.1f;
    constexpr float kTextOffsetFromIcon = 12.0f;
    constexpr float kHintLine1PadY = 6.0f;
    constexpr float kHintLine2PadY = 22.0f;
    constexpr float kHintPadX = 10.0f;

    // DirectX 12 2D 描画用カラー (RGBA: 0.0f - 1.0f)
    constexpr Vector4 kDxPanelBgColor = { 14.0f / 255.0f, 18.0f / 255.0f, 28.0f / 255.0f, 230.0f / 255.0f };
    constexpr Vector4 kDxPanelBorderColor = { 35.0f / 255.0f, 170.0f / 255.0f, 245.0f / 255.0f, 220.0f / 255.0f };
    constexpr Vector4 kDxPanelConnectedBorderColor = { 40.0f / 255.0f, 230.0f / 255.0f, 140.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxPanelInnerBgColor = { 8.0f / 255.0f, 12.0f / 255.0f, 18.0f / 255.0f, 200.0f / 255.0f };
    constexpr Vector4 kDxPanelInnerBorderColor = { 25.0f / 255.0f, 90.0f / 255.0f, 140.0f / 255.0f, 150.0f / 255.0f };
    constexpr Vector4 kDxMapBuildingFillColor = { 45.0f / 255.0f, 60.0f / 255.0f, 85.0f / 255.0f, 215.0f / 255.0f };
    constexpr Vector4 kDxGridLineColor = { 40.0f / 255.0f, 70.0f / 255.0f, 95.0f / 255.0f, 120.0f / 255.0f };
    constexpr Vector4 kDxStartColor = { 40.0f / 255.0f, 240.0f / 255.0f, 100.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxGoalColor = { 255.0f / 255.0f, 60.0f / 255.0f, 60.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxGoalConnectedColor = { 40.0f / 255.0f, 240.0f / 255.0f, 140.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxDrawingRouteColor = { 255.0f / 255.0f, 180.0f / 255.0f, 30.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxCompletedRouteColor = { 20.0f / 255.0f, 220.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxDangerRouteColor = { 255.0f / 255.0f, 65.0f / 255.0f, 40.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxTextColor = { 220.0f / 255.0f, 240.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxSubTextColor = { 140.0f / 255.0f, 170.0f / 255.0f, 195.0f / 255.0f, 1.0f };
    constexpr Vector4 kSolidWhite = { 1.0f, 1.0f, 1.0f, 1.0f };

    constexpr Vector4 kDxMapResetBtnNormalBg = { 45.0f / 255.0f, 55.0f / 255.0f, 75.0f / 255.0f, 220.0f / 255.0f };
    constexpr Vector4 kDxMapResetBtnHoverBg = { 75.0f / 255.0f, 95.0f / 255.0f, 130.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxGoBtnNormalBg = { 15.0f / 255.0f, 150.0f / 255.0f, 75.0f / 255.0f, 230.0f / 255.0f };
    constexpr Vector4 kDxGoBtnHoverBg = { 35.0f / 255.0f, 210.0f / 255.0f, 105.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxResetBtnNormalBg = { 40.0f / 255.0f, 50.0f / 255.0f, 65.0f / 255.0f, 200.0f / 255.0f };
    constexpr Vector4 kDxResetBtnHoverBg = { 65.0f / 255.0f, 80.0f / 255.0f, 105.0f / 255.0f, 240.0f / 255.0f };

    constexpr Vector4 kDxGuidanceBgColor = { 10.0f / 255.0f, 15.0f / 255.0f, 25.0f / 255.0f, 220.0f / 255.0f };
    constexpr Vector4 kDxGuidanceBorderColor = { 40.0f / 255.0f, 180.0f / 255.0f, 255.0f / 255.0f, 230.0f / 255.0f };
    constexpr Vector4 kDxStartTextColor = { 40.0f / 255.0f, 240.0f / 255.0f, 120.0f / 255.0f, 1.0f };

    constexpr Vector4 kLegendEnemyFill = { 1.0f, 0.45f, 0.1f, 0.28f };
    constexpr Vector4 kLegendEnemyRing = { 1.0f, 0.45f, 0.1f, 0.95f };
    constexpr Vector4 kLegendTrapFill = { 0.88f, 0.22f, 1.0f, 0.28f };
    constexpr Vector4 kLegendTrapRing = { 0.88f, 0.22f, 1.0f, 0.95f };
    constexpr Vector4 kLegendTrapInnerRing = { 0.88f, 0.22f, 1.0f, 0.78f };
    constexpr Vector4 kCamAutoBg = { 18.0f / 255.0f, 45.0f / 255.0f, 70.0f / 255.0f, 230.0f / 255.0f };
    constexpr Vector4 kCamAutoHoverBg = { 30.0f / 255.0f, 75.0f / 255.0f, 115.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kCamFreeBg = { 55.0f / 255.0f, 28.0f / 255.0f, 78.0f / 255.0f, 235.0f / 255.0f };
    constexpr Vector4 kCamFreeHoverBg = { 85.0f / 255.0f, 45.0f / 255.0f, 120.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kCamFreeBorderColor = { 215.0f / 255.0f, 120.0f / 255.0f, 255.0f / 255.0f, 240.0f / 255.0f };

    const std::string kGuidanceDrawPrompt = "左下の2Dマップをドラッグしてスタートからゴールまで線を引いてください";
    const std::string kGuidanceGoalPrompt = "ルート完成！ [SPACE]キー または [GO!] ボタンで発進します";
}

DrawRouteHudScript::DrawRouteHudScript()
    : ScriptComponent("DrawRouteHudScript") {
}

DrawRouteHudScript::~DrawRouteHudScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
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
        mapInnerBorders_[i].reset();
        mapBorders_[i].reset();
    }
    freeCamHintBgSprite_.reset();
    camToggleTextFreeGen_.reset();
    camToggleTextAutoGen_.reset();
    camToggleTextObj_.reset();
    camToggleBtnSprite_.reset();
    for (int i = 0; i < kLegendItemCount; ++i) {
        legendItemTextGens_[i].reset();
        legendItemTextObjs_[i].reset();
    }
    legendBuildingIconSprite_.reset();
    legendTrapInnerRing_.reset();
    for (int i = 0; i < kLegendRingCount; ++i) {
        legendIconRings_[i].reset();
    }
    legendEnemyCoreDot_.reset();
    for (int i = 0; i < kLegendCircleCount; ++i) {
        legendIconCircles_[i].reset();
    }
    legendHeaderTextGen_.reset();
    legendHeaderTextObj_.reset();
    legendBgSprite_.reset();
    guidanceTextGen_.reset();
    guidanceTextObj_.reset();
    guidanceBgSprite_.reset();
    mapTitleTextGen_.reset();
    mapTitleTextObj_.reset();
    resetBtnTextGen_.reset();
    resetBtnTextObj_.reset();
    resetBtnSprite_.reset();
    goBtnTextGen_.reset();
    goBtnTextObj_.reset();
    goBtnSprite_.reset();
    mapResetBtnTextGen_.reset();
    mapResetBtnTextObj_.reset();
    mapResetBtnSprite_.reset();
    mapBuildingSprites_.clear();
    mapTrapInnerRings_.clear();
    mapTrapRings_.clear();
    mapTrapCircles_.clear();
    mapBossDiamondLines_.clear();
    mapEnemyCoreDots_.clear();
    mapEnemyRings_.clear();
    mapEnemyCircles_.clear();
    routeLinePool_.clear();
    goalPulseRing_.reset();
    goalCircle_.reset();
    startCircle_.reset();
    gridLines_.clear();
    mapInnerSprite_.reset();
    mapBgSprite_.reset();
}

void DrawRouteHudScript::Awake() {
    sInstance_ = this;
    pulseAnimTimer_ = kZero;
    lastGuidanceText_.clear();
}

void DrawRouteHudScript::Start() {
    ResolveDependencies();
    Ensure2DObjects();
}

void DrawRouteHudScript::OnUpdate() {
    if (!routeMgr_ || !drawRouteCam_ || !spawnMgr_) {
        ResolveDependencies();
    }
}

void DrawRouteHudScript::ResolveDependencies() {
    if (!drawRouteCam_) {
        drawRouteCam_ = DrawRouteCameraScript::GetInstance();
    }

    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene && scene->GetDirector()) {
        if (!routeMgr_) routeMgr_ = scene->GetDirector()->GetScript<RouteManagerScript>();
        if (!drawRouteCam_) drawRouteCam_ = scene->GetDirector()->GetScript<DrawRouteCameraScript>();
        if (!spawnMgr_) spawnMgr_ = scene->GetDirector()->GetScript<EnemySpawnManagerScript>();
    }
}

void DrawRouteHudScript::Ensure2DObjects() {
    if (is2DInitialized_) return;

    // 1. パネル外枠・内枠スプライト
    mapBgSprite_ = std::make_unique<SpriteObject>();
    mapBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapBgSprite_.get());
    mapBgSprite_->SetSize(kMapPanelWidth, kMapPanelHeight);
    mapBgSprite_->GetMaterialData()->color = kDxPanelBgColor;

    mapInnerSprite_ = std::make_unique<SpriteObject>();
    mapInnerSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapInnerSprite_.get());
    mapInnerSprite_->GetMaterialData()->color = kDxPanelInnerBgColor;

    // 2. 外枠・内枠4辺
    for (int i = 0; i < kBoxBorderCount; ++i) {
        mapBorders_[i] = std::make_unique<Line2DObject>();
        mapBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(mapBorders_[i].get());
        mapBorders_[i]->SetThickness(kMapBorderThickConnected);
        mapBorders_[i]->GetMaterialData()->color = kDxPanelBorderColor;

        mapInnerBorders_[i] = std::make_unique<Line2DObject>();
        mapInnerBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(mapInnerBorders_[i].get());
        mapInnerBorders_[i]->SetThickness(kMapInnerBorderThickness);
        mapInnerBorders_[i]->GetMaterialData()->color = kDxPanelInnerBorderColor;
    }

    // 3. グリッド線 (横3本 + 中央縦1本)
    gridLines_.reserve(kGridLineCount);
    for (int i = 0; i < kGridLineCount; ++i) {
        auto line = std::make_unique<Line2DObject>();
        line->Initialize();
        SceneHierarchy::GetInstance()->Unregister(line.get());
        line->SetThickness(kGridLineThickness);
        line->GetMaterialData()->color = kDxGridLineColor;
        gridLines_.push_back(std::move(line));
    }

    // 4. スタート・ゴール・波紋円
    startCircle_ = std::make_unique<Circle2DObject>();
    startCircle_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(startCircle_.get());
    startCircle_->SetRadius(kCircleDrawRadius);
    startCircle_->GetMaterialData()->color = kDxStartColor;

    goalCircle_ = std::make_unique<Circle2DObject>();
    goalCircle_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goalCircle_.get());
    goalCircle_->SetRadius(kCircleDrawRadius);
    goalCircle_->GetMaterialData()->color = kDxGoalColor;

    goalPulseRing_ = std::make_unique<Ring2DObject>();
    goalPulseRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goalPulseRing_.get());
    goalPulseRing_->GetMaterialData()->color = kDxGoalConnectedColor;

    // 5. ミニリセットボタン (2Dマップ内右上)
    mapResetBtnSprite_ = std::make_unique<SpriteObject>();
    mapResetBtnSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapResetBtnSprite_.get());
    mapResetBtnSprite_->SetSize(kMapResetBtnWidth, kMapResetBtnHeight);
    mapResetBtnSprite_->GetMaterialData()->color = kDxMapResetBtnNormalBg;

    mapResetBtnTextObj_ = std::make_unique<TextObject2D>();
    mapResetBtnTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapResetBtnTextObj_.get());
    mapResetBtnTextGen_ = std::make_unique<TextTextureGenerator>();
    mapResetBtnTextGen_->Generate("RESET", "Yu Gothic UI", kMapResetBtnFontSize, kFontWeightMedium, true, false, false);
    mapResetBtnTextObj_->SetSize(static_cast<float>(mapResetBtnTextGen_->GetWidth()), static_cast<float>(mapResetBtnTextGen_->GetHeight()));
    mapResetBtnTextObj_->SetColor(kDxTextColor);

    // 6. GOサインボタン & 下部リセットボタン
    goBtnSprite_ = std::make_unique<SpriteObject>();
    goBtnSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goBtnSprite_.get());
    goBtnSprite_->SetSize(kGoButtonWidth, kGoButtonHeight);
    goBtnSprite_->GetMaterialData()->color = kDxGoBtnNormalBg;

    goBtnTextObj_ = std::make_unique<TextObject2D>();
    goBtnTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goBtnTextObj_.get());
    goBtnTextGen_ = std::make_unique<TextTextureGenerator>();
    goBtnTextGen_->Generate("▶ LAUNCH // GO! ◀", "Yu Gothic UI", kGoBtnFontSize, kFontWeightMedium, true, false, false);
    goBtnTextObj_->SetSize(static_cast<float>(goBtnTextGen_->GetWidth()), static_cast<float>(goBtnTextGen_->GetHeight()));
    goBtnTextObj_->SetColor(kSolidWhite);

    resetBtnSprite_ = std::make_unique<SpriteObject>();
    resetBtnSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(resetBtnSprite_.get());
    resetBtnSprite_->SetSize(kResetButtonWidth, kResetButtonHeight);
    resetBtnSprite_->GetMaterialData()->color = kDxResetBtnNormalBg;

    resetBtnTextObj_ = std::make_unique<TextObject2D>();
    resetBtnTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(resetBtnTextObj_.get());
    resetBtnTextGen_ = std::make_unique<TextTextureGenerator>();
    resetBtnTextGen_->Generate("↺ RESET ROUTE", "Yu Gothic UI", kResetBtnFontSize, kFontWeightMedium, true, false, false);
    resetBtnTextObj_->SetSize(static_cast<float>(resetBtnTextGen_->GetWidth()), static_cast<float>(resetBtnTextGen_->GetHeight()));
    resetBtnTextObj_->SetColor(kDxTextColor);

    // 7. マップタイトルテキスト
    mapTitleTextObj_ = std::make_unique<TextObject2D>();
    mapTitleTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapTitleTextObj_.get());
    mapTitleTextGen_ = std::make_unique<TextTextureGenerator>();

    // 8. ガイダンスパネル用パーツ
    guidanceBgSprite_ = std::make_unique<SpriteObject>();
    guidanceBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(guidanceBgSprite_.get());
    guidanceBgSprite_->SetSize(kGuidancePanelWidth, kGuidancePanelHeight);
    guidanceBgSprite_->GetMaterialData()->color = kDxGuidanceBgColor;

    for (int i = 0; i < kBoxBorderCount; ++i) {
        guidanceBorders_[i] = std::make_unique<Line2DObject>();
        guidanceBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(guidanceBorders_[i].get());
        guidanceBorders_[i]->SetThickness(kGuidanceBorderThickness);
        guidanceBorders_[i]->GetMaterialData()->color = kDxGuidanceBorderColor;
    }

    guidanceTextObj_ = std::make_unique<TextObject2D>();
    guidanceTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(guidanceTextObj_.get());
    guidanceTextGen_ = std::make_unique<TextTextureGenerator>();
    lastGuidanceText_.clear();

    // 9. 画面右下 ギミック一覧（GIMMICK LEGEND）パネル
    legendBgSprite_ = std::make_unique<SpriteObject>();
    legendBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendBgSprite_.get());
    legendBgSprite_->SetSize(kLegendPanelWidth, kLegendPanelHeight);

    for (int i = 0; i < kBoxBorderCount; ++i) {
        legendBorders_[i] = std::make_unique<Line2DObject>();
        legendBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(legendBorders_[i].get());
        legendBorders_[i]->SetThickness(kLegendBorderThickness);

        legendIconCircles_[i] = std::make_unique<Circle2DObject>();
        legendIconCircles_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(legendIconCircles_[i].get());
        legendIconCircles_[i]->SetRadius(kLegendIconRadius);
    }

    legendEnemyCoreDot_ = std::make_unique<Circle2DObject>();
    legendEnemyCoreDot_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendEnemyCoreDot_.get());
    legendEnemyCoreDot_->SetRadius(kMapEnemyCoreDotRadius);

    for (int i = 0; i < kLegendRingCount; ++i) {
        legendIconRings_[i] = std::make_unique<Ring2DObject>();
        legendIconRings_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(legendIconRings_[i].get());
    }

    legendTrapInnerRing_ = std::make_unique<Ring2DObject>();
    legendTrapInnerRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendTrapInnerRing_.get());

    legendBuildingIconSprite_ = std::make_unique<SpriteObject>();
    legendBuildingIconSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendBuildingIconSprite_.get());
    legendBuildingIconSprite_->SetSize(kLegendIconRadius * kTwo, kLegendIconRadius * kTwo);

    legendHeaderTextObj_ = std::make_unique<TextObject2D>();
    legendHeaderTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(legendHeaderTextObj_.get());
    legendHeaderTextGen_ = std::make_unique<TextTextureGenerator>();
    if (legendHeaderTextGen_->Generate("GIMMICK LEGEND (一覧)", "Yu Gothic UI", kLegendHeaderFontSize, kFontWeightRegular, true, false, false)) {
        legendHeaderTextObj_->SetSize(
            static_cast<float>(legendHeaderTextGen_->GetWidth()),
            static_cast<float>(legendHeaderTextGen_->GetHeight()));
    }

    const char* kLegendLabels[kLegendItemCount] = {
        "敵エリア (敵が出現)",
        "拘束トラップ (一時停止)",
        "START (出発地点)",
        "GOAL (目的地)",
        "建物 (侵入でダメージ)"
    };
    for (int i = 0; i < kLegendItemCount; ++i) {
        legendItemTextObjs_[i] = std::make_unique<TextObject2D>();
        legendItemTextObjs_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(legendItemTextObjs_[i].get());
        legendItemTextGens_[i] = std::make_unique<TextTextureGenerator>();
        if (legendItemTextGens_[i]->Generate(kLegendLabels[i], "Yu Gothic UI", kLegendLabelFontSize, kFontWeightRegular, true, false, false)) {
            float tw = static_cast<float>(legendItemTextGens_[i]->GetWidth());
            float th = static_cast<float>(legendItemTextGens_[i]->GetHeight());
            legendItemTextObjs_[i]->SetSize(tw, th);
            legendItemTextHeights_[i] = th;
        }
    }

    // 10. カメラモード切替ボタン＆自由カメラ操作ヒントUIパーツ
    camToggleBtnSprite_ = std::make_unique<SpriteObject>();
    camToggleBtnSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(camToggleBtnSprite_.get());
    camToggleBtnSprite_->SetSize(kLegendPanelWidth, kCamToggleBtnHeight);

    freeCamHintBgSprite_ = std::make_unique<SpriteObject>();
    freeCamHintBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintBgSprite_.get());
    freeCamHintBgSprite_->SetSize(kLegendPanelWidth, kFreeCamHintHeight);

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
    if (camToggleTextAutoGen_->Generate("[C] カメラ: 自動見回し", "Yu Gothic UI", kCamToggleFontSize, kFontWeightRegular, true, false, false)) {
        camToggleAutoW_ = static_cast<float>(camToggleTextAutoGen_->GetWidth());
        camToggleAutoH_ = static_cast<float>(camToggleTextAutoGen_->GetHeight());
    }
    camToggleTextFreeGen_ = std::make_unique<TextTextureGenerator>();
    if (camToggleTextFreeGen_->Generate("[C] カメラ: 自由操作", "Yu Gothic UI", kCamToggleFontSize, kFontWeightRegular, true, false, false)) {
        camToggleFreeW_ = static_cast<float>(camToggleTextFreeGen_->GetWidth());
        camToggleFreeH_ = static_cast<float>(camToggleTextFreeGen_->GetHeight());
    }

    freeCamHintLine1Obj_ = std::make_unique<TextObject2D>();
    freeCamHintLine1Obj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintLine1Obj_.get());
    freeCamHintLine1Gen_ = std::make_unique<TextTextureGenerator>();
    if (freeCamHintLine1Gen_->Generate("左ドラッグ: 視点回転 / WASD: 移動", "Yu Gothic UI", kFreeCamHintFontSize, kFontWeightRegular, true, false, false)) {
        freeCamHintLine1Obj_->SetSize(
            static_cast<float>(freeCamHintLine1Gen_->GetWidth()),
            static_cast<float>(freeCamHintLine1Gen_->GetHeight()));
    }

    freeCamHintLine2Obj_ = std::make_unique<TextObject2D>();
    freeCamHintLine2Obj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintLine2Obj_.get());
    freeCamHintLine2Gen_ = std::make_unique<TextTextureGenerator>();
    if (freeCamHintLine2Gen_->Generate("Q・E / ホイール: 高さ調整", "Yu Gothic UI", kFreeCamHintFontSize, kFontWeightRegular, true, false, false)) {
        freeCamHintLine2Obj_->SetSize(
            static_cast<float>(freeCamHintLine2Gen_->GetWidth()),
            static_cast<float>(freeCamHintLine2Gen_->GetHeight()));
    }

    is2DInitialized_ = true;
}

bool DrawRouteHudScript::UpdateInput(RouteManagerScript* routeMgr, DrawRouteCameraScript* drawRouteCam) {
    if (routeMgr) routeMgr_ = routeMgr;
    if (drawRouteCam) drawRouteCam_ = drawRouteCam;

    auto* input = InputResource::GetInput();
    if (!input || !routeMgr_) {
        if (drawRouteCam_) {
            drawRouteCam_->UpdateCamera(false, false);
        }
        return false;
    }

    Vector2 viewSize = GameViewWindow::GetGameViewSize();
    Vector2 mousePos = GameViewWindow::GetMousePosition();

    if (viewSize.x <= kZero || viewSize.y <= kZero) {
        if (drawRouteCam_) {
            drawRouteCam_->UpdateCamera(false, false);
        }
        return false;
    }

    // マウスがゲーム画面外の場合は入力を無視し、自動見回しのみ継続
    if (!GameViewWindow::IsGameViewVisible() || !GameViewWindow::IsMouseOnGameView() ||
        mousePos.x < kZero || mousePos.x > viewSize.x || mousePos.y < kZero || mousePos.y > viewSize.y) {
        if (drawRouteCam_) {
            drawRouteCam_->UpdateCamera(false, false);
        }
        return false;
    }

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    float scaleX = kRenderWidth / viewSize.x;
    float scaleY = kRenderHeight / viewSize.y;
    float targetMouseX = mousePos.x * scaleX;
    float targetMouseY = mousePos.y * scaleY;

    // 2D マップパネル領域
    float panelMinX = kMapPanelMarginLeft;
    float panelMinY = kRenderHeight - kMapPanelMarginBottom - kMapPanelHeight;
    float panelMaxX = panelMinX + kMapPanelWidth;
    float panelMaxY = panelMinY + kMapPanelHeight;

    float innerMinX = panelMinX + kMapInnerPadding;
    float innerMaxX = panelMaxX - kMapInnerPadding;
    float innerMinY = panelMinY + kHeaderHeight;
    float innerMaxY = panelMaxY - kMapInnerPadding;

    // ミニリセットボタン領域
    float mapResetBtnMinX = panelMaxX - kMapResetBtnMarginRight - kMapResetBtnWidth;
    float mapResetBtnMinY = panelMinY + kMapResetBtnMarginTop;
    float mapResetBtnMaxX = mapResetBtnMinX + kMapResetBtnWidth;
    float mapResetBtnMaxY = mapResetBtnMinY + kMapResetBtnHeight;

    // 凡例パネル＆カメラモード切替ボタン領域
    float legendMinX = kRenderWidth - kLegendMarginRight - kLegendPanelWidth;
    float legendMinY = panelMaxY - kLegendPanelHeight;
    float legendMaxX = legendMinX + kLegendPanelWidth;
    float legendMaxY = panelMaxY;

    float camToggleMinX = legendMinX;
    float camToggleMinY = legendMinY - kCamToggleBtnGap - kCamToggleBtnHeight;
    float camToggleMaxX = camToggleMinX + kLegendPanelWidth;
    float camToggleMaxY = camToggleMinY + kCamToggleBtnHeight;

    // GOサイン＆下部リセットボタン領域
    float goBtnMinX = (kRenderWidth - kGoButtonWidth) * kHalf;
    float goBtnMinY = kRenderHeight - kGoButtonMarginBottom - kGoButtonHeight;
    float goBtnMaxX = goBtnMinX + kGoButtonWidth;
    float goBtnMaxY = goBtnMinY + kGoButtonHeight;

    float resetBtnMinX = (kRenderWidth - kResetButtonWidth) * kHalf;
    float resetBtnMinY = goBtnMinY - kResetButtonHeight - kResetBtnSpacing;
    float resetBtnMaxX = resetBtnMinX + kResetButtonWidth;
    float resetBtnMaxY = resetBtnMinY + kResetButtonHeight;

    bool isMouseOver2DMapPanel = (targetMouseX >= panelMinX && targetMouseX <= panelMaxX &&
                                  targetMouseY >= panelMinY && targetMouseY <= panelMaxY);
    bool isMouseOver2DMap = (targetMouseX >= innerMinX && targetMouseX <= innerMaxX &&
                             targetMouseY >= innerMinY && targetMouseY <= innerMaxY);
    bool isMouseOverMapResetBtn = (targetMouseX >= mapResetBtnMinX && targetMouseX <= mapResetBtnMaxX &&
                                   targetMouseY >= mapResetBtnMinY && targetMouseY <= mapResetBtnMaxY);
    bool isMouseOverLegend = (targetMouseX >= legendMinX && targetMouseX <= legendMaxX &&
                              targetMouseY >= legendMinY && targetMouseY <= legendMaxY);
    bool isMouseOverCamToggleBtn = (targetMouseX >= camToggleMinX && targetMouseX <= camToggleMaxX &&
                                    targetMouseY >= camToggleMinY && targetMouseY <= camToggleMaxY);
    bool isMouseOverGoBtn = (routeMgr_->HasReachedGoal() &&
                             targetMouseX >= goBtnMinX && targetMouseX <= goBtnMaxX &&
                             targetMouseY >= goBtnMinY && targetMouseY <= goBtnMaxY);
    bool isMouseOverResetBtn = (routeMgr_->HasReachedGoal() &&
                                targetMouseX >= resetBtnMinX && targetMouseX <= resetBtnMaxX &&
                                targetMouseY >= resetBtnMinY && targetMouseY <= resetBtnMaxY);

    bool isTrigger = input->MouseTrigger(kLeftMouseButton);
    bool isPress = input->MousePress(kLeftMouseButton);
    bool isRightTrigger = input->MouseTrigger(kRightMouseButton);

    // カメラモード切替（Cキー または カメラ切替ボタン）
    if (input->Trigger(DIK_C) || (isTrigger && isMouseOverCamToggleBtn)) {
        if (drawRouteCam_) {
            drawRouteCam_->ToggleMode();
        }
    }

    // 3Dマップカメラの更新
    bool isOverAnyUI = (isMouseOver2DMapPanel || isMouseOverLegend || isMouseOverCamToggleBtn ||
                        isMouseOverGoBtn || isMouseOverResetBtn);
    if (drawRouteCam_) {
        drawRouteCam_->UpdateCamera(true, !isOverAnyUI);
    }

    // 常時リセット機能（Rキー、マップ上右クリック、ミニRESET、下部RESET）
    if (input->Trigger(DIK_R) || (isRightTrigger && isMouseOver2DMapPanel) ||
        (isTrigger && isMouseOverMapResetBtn) ||
        (isTrigger && isMouseOverResetBtn)) {
        routeMgr_->ResetRoute();
        return false;
    }

    // GOボタンまたはSPACEキーでカウントダウン開始要求（ゴール到達時のみ）
    if (routeMgr_->HasReachedGoal()) {
        if (input->Trigger(DIK_SPACE) || (isTrigger && isMouseOverGoBtn)) {
            return true;
        }
    }

    // ルート手書きは2Dマップパネル内のみ受け付ける
    if (isMouseOver2DMap && !isMouseOverMapResetBtn) {
        float innerW = innerMaxX - innerMinX;
        float innerH = innerMaxY - innerMinY;
        if (innerW > kZero && innerH > kZero) {
            float normX = (targetMouseX - innerMinX) / innerW;
            float normZ = (innerMaxY - targetMouseY) / innerH;

            float worldX = (normX - kHalf) * (kTwo * kMapBoundaryX);
            float startZ = routeMgr_->GetCurrentAreaStartZ();
            float goalZ = routeMgr_->GetCurrentAreaGoalZ();
            float worldZ = startZ + normZ * (goalZ - startZ);

            Vector3 worldPos = { worldX, kZero, worldZ };
            routeMgr_->UpdateDrawing(worldPos, isTrigger, isPress);
        }
    }
    return false;
}

void DrawRouteHudScript::Draw2D() {
    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    if (!phaseCtrl || phaseCtrl->GetCurrentPhase() != GamePhaseControllerScript::Phase::DrawRoute) {
        return;
    }

    if (!routeMgr_ || !drawRouteCam_ || !spawnMgr_) {
        ResolveDependencies();
    }
    Ensure2DObjects();

    Render2DMapDirectX(phaseCtrl->GetCurrentArea(), phaseCtrl->GetMaxAreas());
    RenderGuidanceDirectX();
    if (routeMgr_ && routeMgr_->HasReachedGoal()) {
        RenderGoSignDirectX();
    }
}

void DrawRouteHudScript::Render2DMapDirectX(int currentArea, int maxAreas) {
    if (!routeMgr_) return;

    Vector2 viewSize = GameViewWindow::GetGameViewSize();
    Vector2 mousePos = GameViewWindow::GetMousePosition();
    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    float targetMouseX = kZero;
    float targetMouseY = kZero;
    if (viewSize.x > kZero && viewSize.y > kZero) {
        targetMouseX = mousePos.x * (kRenderWidth / viewSize.x);
        targetMouseY = mousePos.y * (kRenderHeight / viewSize.y);
    }

    // パネル領域の計算
    float panelMinX = kMapPanelMarginLeft;
    float panelMinY = kRenderHeight - kMapPanelMarginBottom - kMapPanelHeight;
    float panelMaxX = panelMinX + kMapPanelWidth;
    float panelMaxY = panelMinY + kMapPanelHeight;

    float innerMinX = panelMinX + kMapInnerPadding;
    float innerMaxX = panelMaxX - kMapInnerPadding;
    float innerMinY = panelMinY + kHeaderHeight;
    float innerMaxY = panelMaxY - kMapInnerPadding;
    float innerW = innerMaxX - innerMinX;
    float innerH = innerMaxY - innerMinY;

    bool hasReachedGoal = routeMgr_->HasReachedGoal();

    // 1. パネル背景描画
    mapBgSprite_->SetPosition({ panelMinX, panelMinY, kZero });
    mapBgSprite_->SetSize(kMapPanelWidth, kMapPanelHeight);
    mapBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    mapBgSprite_->Update();
    mapBgSprite_->Draw("white", true);

    // 2. 内側マップ領域描画
    mapInnerSprite_->SetPosition({ innerMinX, innerMinY, kZero });
    mapInnerSprite_->SetSize(innerW, innerH);
    mapInnerSprite_->GetMaterialData()->color = kDxPanelInnerBgColor;
    mapInnerSprite_->Update();
    mapInnerSprite_->Draw("white", true);

    // 3. 外枠4辺描画
    Vector4 borderColor = hasReachedGoal ? kDxPanelConnectedBorderColor : kDxPanelBorderColor;
    float borderThickness = hasReachedGoal ? kMapBorderThickConnected : kMapBorderThickNormal;
    mapBorders_[0]->SetPoints({ panelMinX, panelMinY }, { panelMaxX, panelMinY });
    mapBorders_[1]->SetPoints({ panelMinX, panelMaxY }, { panelMaxX, panelMaxY });
    mapBorders_[2]->SetPoints({ panelMinX, panelMinY }, { panelMinX, panelMaxY });
    mapBorders_[3]->SetPoints({ panelMaxX, panelMinY }, { panelMaxX, panelMaxY });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        mapBorders_[i]->SetThickness(borderThickness);
        mapBorders_[i]->GetMaterialData()->color = borderColor;
        mapBorders_[i]->Update();
        mapBorders_[i]->Draw("white", true);
    }

    // 4. 内枠4辺描画
    mapInnerBorders_[0]->SetPoints({ innerMinX, innerMinY }, { innerMaxX, innerMinY });
    mapInnerBorders_[1]->SetPoints({ innerMinX, innerMaxY }, { innerMaxX, innerMaxY });
    mapInnerBorders_[2]->SetPoints({ innerMinX, innerMinY }, { innerMinX, innerMaxY });
    mapInnerBorders_[3]->SetPoints({ innerMaxX, innerMinY }, { innerMaxX, innerMaxY });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        mapInnerBorders_[i]->Update();
        mapInnerBorders_[i]->Draw("white", true);
    }

    // 5. グリッド線描画 (横3本、中央縦1本)
    constexpr float kGridRatiosH[kHorizontalGridCount] = { 0.25f, 0.5f, 0.75f };
    for (int i = 0; i < kHorizontalGridCount && i < static_cast<int>(gridLines_.size()); ++i) {
        float gy = innerMinY + innerH * kGridRatiosH[i];
        gridLines_[i]->SetPoints({ innerMinX, gy }, { innerMaxX, gy });
        gridLines_[i]->Update();
        gridLines_[i]->Draw("white", true);
    }
    if (static_cast<int>(gridLines_.size()) >= kGridLineCount) {
        float gx = innerMinX + innerW * kHalf;
        gridLines_[kHorizontalGridCount]->SetPoints({ gx, innerMinY }, { gx, innerMaxY });
        gridLines_[kHorizontalGridCount]->Update();
        gridLines_[kHorizontalGridCount]->Draw("white", true);
    }

    // 6. ヘッダータイトル描画
    char titleBuf[kTitleBufferSize];
    snprintf(titleBuf, sizeof(titleBuf), "AREA %d/%d - MAP", currentArea + 1, maxAreas);
    if (mapTitleTextGen_->Generate(titleBuf, "Yu Gothic UI", kMapTitleFontSize, kFontWeightRegular, true, false, false)) {
        mapTitleTextObj_->SetSize(static_cast<float>(mapTitleTextGen_->GetWidth()), static_cast<float>(mapTitleTextGen_->GetHeight()));
    }
    mapTitleTextObj_->SetPosition({ panelMinX + kMapInnerPadding, panelMinY + kMapTitleTopPad, kZero });
    mapTitleTextObj_->SetColor(kDxTextColor);
    mapTitleTextObj_->Update();
    mapTitleTextObj_->Draw(mapTitleTextGen_->GetGpuHandle(), true);

    // 7. ミニリセットボタン描画
    float mapResetBtnMinX = panelMaxX - kMapResetBtnMarginRight - kMapResetBtnWidth;
    float mapResetBtnMinY = panelMinY + kMapResetBtnMarginTop;
    float mapResetBtnMaxX = mapResetBtnMinX + kMapResetBtnWidth;
    float mapResetBtnMaxY = mapResetBtnMinY + kMapResetBtnHeight;

    bool isHoverMapReset = (targetMouseX >= mapResetBtnMinX && targetMouseX <= mapResetBtnMaxX &&
                            targetMouseY >= mapResetBtnMinY && targetMouseY <= mapResetBtnMaxY);
    mapResetBtnSprite_->SetPosition({ mapResetBtnMinX, mapResetBtnMinY, kZero });
    mapResetBtnSprite_->SetSize(kMapResetBtnWidth, kMapResetBtnHeight);
    mapResetBtnSprite_->GetMaterialData()->color = isHoverMapReset ? kDxMapResetBtnHoverBg : kDxMapResetBtnNormalBg;
    mapResetBtnSprite_->Update();
    mapResetBtnSprite_->Draw("white", true);

    float btnTextX = mapResetBtnMinX + (kMapResetBtnWidth - mapResetBtnTextGen_->GetWidth()) * kHalf;
    float btnTextY = mapResetBtnMinY + (kMapResetBtnHeight - mapResetBtnTextGen_->GetHeight()) * kHalf;
    mapResetBtnTextObj_->SetPosition({ btnTextX, btnTextY, kZero });
    mapResetBtnTextObj_->Update();
    mapResetBtnTextObj_->Draw(mapResetBtnTextGen_->GetGpuHandle(), true);

    // 8. 座標変換ラムダ
    float startZ = routeMgr_->GetCurrentAreaStartZ();
    float goalZ = routeMgr_->GetCurrentAreaGoalZ();
    float areaLength = goalZ - startZ;
    if (areaLength <= kMinPositive) areaLength = kDefaultAreaLength;

    auto WorldToMap2D = [&](const Vector3& worldPos) -> Vector2 {
        float normX = (worldPos.x + kMapBoundaryX) / (kTwo * kMapBoundaryX);
        float normZ = (worldPos.z - startZ) / areaLength;
        normX = std::clamp(normX, kZero, kOne);
        normZ = std::clamp(normZ, kZero, kOne);
        return Vector2{
            innerMinX + normX * innerW,
            innerMaxY - normZ * innerH
        };
    };

    // 9. ミニマップ上の市街地建物ブロック描画（水平ランレングス結合）
    size_t bldgSpriteIdx = 0;
    for (auto* mapRenderer : MapRendererScript::GetAllInstances()) {
        if (!mapRenderer || !mapRenderer->IsMapLoaded()) continue;

        const auto& mapGrid = mapRenderer->GetMapGrid();
        auto* mapOwner = mapRenderer->GetOwner();
        Vector3 basePos = mapOwner ? mapOwner->GetPosition() : Vector3{ kZero, kZero, kZero };

        const float tileSize = mapGrid.tileSize;
        const float totalW = static_cast<float>(mapGrid.width) * tileSize;
        const float totalH = static_cast<float>(mapGrid.height) * tileSize;
        const float startX = basePos.x - totalW * kHalf;
        const float mapBaseZ = basePos.z - totalH * kHalf;
        const float mapEndBaseZ = mapBaseZ + totalH;

        if (mapEndBaseZ < startZ || mapBaseZ > goalZ) continue;

        for (int gz = 0; gz < mapGrid.height; ++gz) {
            float bldgMinZ = mapBaseZ + static_cast<float>(gz) * tileSize;
            float bldgMaxZ = bldgMinZ + tileSize;
            if (bldgMaxZ < startZ || bldgMinZ > goalZ) continue;

            int gx = 0;
            while (gx < mapGrid.width) {
                if (mapGrid.GetTile(gx, gz) == kTileBuilding) {
                    int startGx = gx;
                    while (gx < mapGrid.width && mapGrid.GetTile(gx, gz) == kTileBuilding) {
                        ++gx;
                    }
                    int endGx = gx;

                    float bldgMinX = startX + static_cast<float>(startGx) * tileSize;
                    float bldgMaxX = startX + static_cast<float>(endGx) * tileSize;

                    float normMinX = std::clamp((bldgMinX + kMapBoundaryX) / (kTwo * kMapBoundaryX), kZero, kOne);
                    float normMaxX = std::clamp((bldgMaxX + kMapBoundaryX) / (kTwo * kMapBoundaryX), kZero, kOne);
                    float normMinZ = std::clamp((bldgMinZ - startZ) / areaLength, kZero, kOne);
                    float normMaxZ = std::clamp((bldgMaxZ - startZ) / areaLength, kZero, kOne);

                    float rectMinX = innerMinX + normMinX * innerW;
                    float rectMaxX = innerMinX + normMaxX * innerW;
                    float rectMinY = innerMaxY - normMaxZ * innerH;
                    float rectMaxY = innerMaxY - normMinZ * innerH;

                    float rectW = rectMaxX - rectMinX;
                    float rectH = rectMaxY - rectMinY;

                    if (rectW > kZero && rectH > kZero) {
                        while (mapBuildingSprites_.size() <= bldgSpriteIdx) {
                            auto sp = std::make_unique<SpriteObject>();
                            sp->Initialize();
                            SceneHierarchy::GetInstance()->Unregister(sp.get());
                            mapBuildingSprites_.push_back(std::move(sp));
                        }

                        auto& bldgSprite = mapBuildingSprites_[bldgSpriteIdx];
                        bldgSprite->SetPosition({ rectMinX, rectMinY, kZero });
                        bldgSprite->SetSize(rectW, rectH);
                        bldgSprite->GetMaterialData()->color = kDxMapBuildingFillColor;
                        bldgSprite->Update();
                        bldgSprite->Draw("white", true);

                        bldgSpriteIdx++;
                    }
                } else {
                    ++gx;
                }
            }
        }
    }

    // 10. ミニマップ上の敵スポーン警戒ゾーン
    if (spawnMgr_) {
        const auto& spawnPoints = spawnMgr_->GetCachedSpawnPoints();
        size_t enemyCircleIdx = 0;
        size_t enemyDotIdx = 0;
        size_t bossDiamondLineIdx = 0;

        for (auto* sp : spawnPoints) {
            if (!sp || sp->GetTargetArea() != currentArea) continue;

            auto* ownerGo = sp->GetOwner();
            if (!ownerGo) continue;

            Vector3 ownerPos = ownerGo->GetPosition();
            Vector2 spMapPos = WorldToMap2D(ownerPos);

            float radiusMeters = sp->GetEffectiveRadius();
            float radius2D = (radiusMeters / (kTwo * kMapBoundaryX)) * innerW;
            if (radius2D < kMinMapCircleRadius) radius2D = kMinMapCircleRadius;

            while (mapEnemyCircles_.size() <= enemyCircleIdx) {
                auto circle = std::make_unique<Circle2DObject>();
                circle->Initialize();
                SceneHierarchy::GetInstance()->Unregister(circle.get());
                mapEnemyCircles_.push_back(std::move(circle));
            }
            while (mapEnemyRings_.size() <= enemyCircleIdx) {
                auto ring = std::make_unique<Ring2DObject>();
                ring->Initialize();
                SceneHierarchy::GetInstance()->Unregister(ring.get());
                mapEnemyRings_.push_back(std::move(ring));
            }

            auto theme = sp->GetVisualColorTheme();

            Vector4 fillColor = { theme.ringEditor.x, theme.ringEditor.y, theme.ringEditor.z, kMapEnemyFillAlpha };
            auto& circleObj = mapEnemyCircles_[enemyCircleIdx];
            circleObj->SetRadius(radius2D);
            circleObj->GetMaterialData()->color = fillColor;
            circleObj->SetPosition({ spMapPos.x - radius2D, spMapPos.y - radius2D, kZero });
            circleObj->Update();
            circleObj->Draw("white", true);

            Vector4 ringColor = { theme.ringEditor.x, theme.ringEditor.y, theme.ringEditor.z, kMapEnemyRingAlpha };
            auto& ringObj = mapEnemyRings_[enemyCircleIdx];
            ringObj->SetRadii(radius2D, (std::max)(kMinInnerRadius, radius2D - kMapRingThickness));
            ringObj->GetMaterialData()->color = ringColor;
            ringObj->SetPosition({ spMapPos.x - radius2D, spMapPos.y - radius2D, kZero });
            ringObj->Update();
            ringObj->Draw("white", true);

            if (sp->IsBoss()) {
                while (mapBossDiamondLines_.size() < bossDiamondLineIdx + kBossDiamondEdgeCount) {
                    auto line = std::make_unique<Line2DObject>();
                    line->Initialize();
                    SceneHierarchy::GetInstance()->Unregister(line.get());
                    mapBossDiamondLines_.push_back(std::move(line));
                }
                float d = (std::min)(kMapBossDiamondHalfSize, radius2D * kBossDiamondRadiusRatio);
                Vector2 top = { spMapPos.x, spMapPos.y - d };
                Vector2 right = { spMapPos.x + d, spMapPos.y };
                Vector2 bottom = { spMapPos.x, spMapPos.y + d };
                Vector2 left = { spMapPos.x - d, spMapPos.y };
                const Vector2 ptsA[kBossDiamondEdgeCount] = { top, right, bottom, left };
                const Vector2 ptsB[kBossDiamondEdgeCount] = { right, bottom, left, top };
                for (int k = 0; k < kBossDiamondEdgeCount; ++k) {
                    auto& seg = mapBossDiamondLines_[bossDiamondLineIdx + k];
                    seg->SetPoints(ptsA[k], ptsB[k]);
                    seg->SetThickness(kBossDiamondThickness);
                    seg->GetMaterialData()->color = theme.textColor;
                    seg->Update();
                    seg->Draw("white", true);
                }
                bossDiamondLineIdx += kBossDiamondEdgeCount;
            } else {
                while (mapEnemyCoreDots_.size() <= enemyDotIdx) {
                    auto dot = std::make_unique<Circle2DObject>();
                    dot->Initialize();
                    SceneHierarchy::GetInstance()->Unregister(dot.get());
                    mapEnemyCoreDots_.push_back(std::move(dot));
                }
                auto& dotObj = mapEnemyCoreDots_[enemyDotIdx];
                dotObj->SetRadius(kMapEnemyCoreDotRadius);
                dotObj->GetMaterialData()->color = ringColor;
                dotObj->SetPosition({ spMapPos.x - kMapEnemyCoreDotRadius, spMapPos.y - kMapEnemyCoreDotRadius, kZero });
                dotObj->Update();
                dotObj->Draw("white", true);
                enemyDotIdx++;
            }

            enemyCircleIdx++;
        }
    }

    // 10-b. ミニマップ上の拘束停止円トラップ
    {
        const auto& traps = RestraintTrapScript::GetActiveTraps();
        size_t trapIdx = 0;

        for (auto* trap : traps) {
            if (!trap || trap->GetTargetArea() != currentArea) continue;

            auto* ownerGo = trap->GetOwner();
            if (!ownerGo) continue;

            Vector3 trapPos = ownerGo->GetPosition();
            Vector2 trapMapPos = WorldToMap2D(trapPos);
            float radius2D = (trap->GetTrapRadius() / (kTwo * kMapBoundaryX)) * innerW;
            if (radius2D < kMinMapTrapRadius) radius2D = kMinMapTrapRadius;

            while (mapTrapCircles_.size() <= trapIdx) {
                auto circle = std::make_unique<Circle2DObject>();
                circle->Initialize();
                SceneHierarchy::GetInstance()->Unregister(circle.get());
                mapTrapCircles_.push_back(std::move(circle));
            }
            while (mapTrapRings_.size() <= trapIdx) {
                auto ring = std::make_unique<Ring2DObject>();
                ring->Initialize();
                SceneHierarchy::GetInstance()->Unregister(ring.get());
                mapTrapRings_.push_back(std::move(ring));
            }
            while (mapTrapInnerRings_.size() <= trapIdx) {
                auto innerRing = std::make_unique<Ring2DObject>();
                innerRing->Initialize();
                SceneHierarchy::GetInstance()->Unregister(innerRing.get());
                mapTrapInnerRings_.push_back(std::move(innerRing));
            }

            Vector4 baseColor = trap->GetMapColor();

            auto& circleObj = mapTrapCircles_[trapIdx];
            circleObj->SetRadius(radius2D);
            circleObj->GetMaterialData()->color = { baseColor.x, baseColor.y, baseColor.z, kMapTrapFillAlpha };
            circleObj->SetPosition({ trapMapPos.x - radius2D, trapMapPos.y - radius2D, kZero });
            circleObj->Update();
            circleObj->Draw("white", true);

            auto& ringObj = mapTrapRings_[trapIdx];
            ringObj->SetRadii(radius2D, (std::max)(kMinInnerRadius, radius2D - kMapTrapRingThickness));
            ringObj->GetMaterialData()->color = { baseColor.x, baseColor.y, baseColor.z, kMapTrapRingAlpha };
            ringObj->SetPosition({ trapMapPos.x - radius2D, trapMapPos.y - radius2D, kZero });
            ringObj->Update();
            ringObj->Draw("white", true);

            float innerRadius = radius2D * kMapTrapInnerRingRatio;
            if (innerRadius > kMinTrapInnerRingDrawRadius) {
                auto& innerRingObj = mapTrapInnerRings_[trapIdx];
                innerRingObj->SetRadii(innerRadius, (std::max)(kMinInnerRadius, innerRadius - kMapTrapInnerRingThickness));
                innerRingObj->GetMaterialData()->color = { baseColor.x, baseColor.y, baseColor.z, kMapTrapInnerRingAlpha };
                innerRingObj->SetPosition({ trapMapPos.x - innerRadius, trapMapPos.y - innerRadius, kZero });
                innerRingObj->Update();
                innerRingObj->Draw("white", true);
            }

            trapIdx++;
        }
    }

    // 11. スタート地点・ゴール地点・到達パルスリング描画
    Vector2 start2D = WorldToMap2D({ kZero, kZero, startZ });
    Vector2 goal2D = WorldToMap2D({ kZero, kZero, goalZ });

    startCircle_->SetPosition({ start2D.x - kCircleDrawRadius, start2D.y - kCircleDrawRadius, kZero });
    startCircle_->Update();
    startCircle_->Draw("white", true);

    goalCircle_->GetMaterialData()->color = hasReachedGoal ? kDxGoalConnectedColor : kDxGoalColor;
    goalCircle_->SetPosition({ goal2D.x - kCircleDrawRadius, goal2D.y - kCircleDrawRadius, kZero });
    goalCircle_->Update();
    goalCircle_->Draw("white", true);

    if (hasReachedGoal) {
        pulseAnimTimer_ += kGoalPulseStep;
        float pulseProgress = std::fmod(pulseAnimTimer_ * kGoalPulseSpeed, kOne);
        float pulseRadius = kCircleDrawRadius + pulseProgress * kGoalPulseSpread;
        float pulseAlpha = (kOne - pulseProgress) * (kGoalPulseMaxAlpha / kColorByteMax);

        goalPulseRing_->SetRadii(pulseRadius, (std::max)(kMinInnerRadius, pulseRadius - kGoalPulseRingThickness));
        goalPulseRing_->GetMaterialData()->color = { kDxGoalConnectedColor.x, kDxGoalConnectedColor.y, kDxGoalConnectedColor.z, pulseAlpha };
        goalPulseRing_->SetPosition({ goal2D.x - pulseRadius, goal2D.y - pulseRadius, kZero });
        goalPulseRing_->Update();
        goalPulseRing_->Draw("white", true);
    }

    // 12. 手書きルート線の描画
    const auto& points = hasReachedGoal ? routeMgr_->GetPathPoints() : routeMgr_->GetRawPoints();
    float lineThickness = hasReachedGoal ? kCompletedLineThickness : kRouteLineThickness;
    const Vector4& safeColor = hasReachedGoal ? kDxCompletedRouteColor : kDxDrawingRouteColor;
    if (points.size() >= 2) {
        size_t segCount = points.size() - 1;
        while (routeLinePool_.size() < segCount) {
            auto line = std::make_unique<Line2DObject>();
            line->Initialize();
            SceneHierarchy::GetInstance()->Unregister(line.get());
            routeLinePool_.push_back(std::move(line));
        }
        for (size_t i = 0; i < segCount; ++i) {
            Vector2 p1 = WorldToMap2D(points[i]);
            Vector2 p2 = WorldToMap2D(points[i + 1]);
            auto& line = routeLinePool_[i];
            line->SetPoints(p1, p2);
            line->SetThickness(lineThickness);

            Vector3 midPoint = {
                (points[i].x + points[i + 1].x) * kHalf,
                (points[i].y + points[i + 1].y) * kHalf,
                (points[i].z + points[i + 1].z) * kHalf
            };
            bool isMidInBuilding = MapRendererScript::IsInsideBuilding(midPoint);
            line->GetMaterialData()->color = isMidInBuilding ? kDxDangerRouteColor : safeColor;

            line->Update();
            line->Draw("white", true);
        }
    }

    // 13. 画面右下のギミック一覧（LEGEND）パネルおよびカメラ切替ボタンを描画
    RenderMapLegendDirectX(panelMaxY, targetMouseX, targetMouseY);
}

void DrawRouteHudScript::RenderMapLegendDirectX(float mapPanelMaxY, float targetMouseX, float targetMouseY) {
    if (!legendBgSprite_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    float panelX = kRenderWidth - kLegendMarginRight - kLegendPanelWidth;
    float panelY = mapPanelMaxY - kLegendPanelHeight;

    // 1. 凡例パネル背景＆枠線
    legendBgSprite_->SetPosition({ panelX, panelY, kZero });
    legendBgSprite_->SetSize(kLegendPanelWidth, kLegendPanelHeight);
    legendBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    legendBgSprite_->Update();
    legendBgSprite_->Draw("white", true);

    legendBorders_[0]->SetPoints({ panelX, panelY }, { panelX + kLegendPanelWidth, panelY });
    legendBorders_[1]->SetPoints({ panelX, panelY + kLegendPanelHeight }, { panelX + kLegendPanelWidth, panelY + kLegendPanelHeight });
    legendBorders_[2]->SetPoints({ panelX, panelY }, { panelX, panelY + kLegendPanelHeight });
    legendBorders_[3]->SetPoints({ panelX + kLegendPanelWidth, panelY }, { panelX + kLegendPanelWidth, panelY + kLegendPanelHeight });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        legendBorders_[i]->GetMaterialData()->color = kDxPanelBorderColor;
        legendBorders_[i]->Update();
        legendBorders_[i]->Draw("white", true);
    }

    // 2. ヘッダーテキスト
    if (legendHeaderTextObj_ && legendHeaderTextGen_) {
        legendHeaderTextObj_->SetPosition({ panelX + kLegendPadding, panelY + kHeaderTopPad, kZero });
        legendHeaderTextObj_->SetColor(kDxPanelBorderColor);
        legendHeaderTextObj_->Update();
        legendHeaderTextObj_->Draw(legendHeaderTextGen_->GetGpuHandle(), true);
    }

    // 3. 各凡例行
    const Vector4 kCircleFillColors[kLegendCircleCount] = {
        kLegendEnemyFill,
        kLegendTrapFill,
        kDxStartColor,
        kDxGoalColor
    };
    const Vector4 kRingColors[kLegendRingCount] = {
        kLegendEnemyRing,
        kLegendTrapRing
    };

    float iconCenterX = panelX + kLegendPadding + kLegendIconRadius;
    float textX = iconCenterX + kLegendIconRadius + kTextOffsetFromIcon;

    for (int i = 0; i < kLegendItemCount; ++i) {
        float rowCenterY = panelY + kLegendHeaderHeight + (static_cast<float>(i) + kHalf) * kLegendRowHeight;

        if (i < kLegendCircleCount) {
            auto& circle = legendIconCircles_[i];
            circle->SetRadius(kLegendIconRadius);
            circle->GetMaterialData()->color = kCircleFillColors[i];
            circle->SetPosition({ iconCenterX - kLegendIconRadius, rowCenterY - kLegendIconRadius, kZero });
            circle->Update();
            circle->Draw("white", true);

            if (i < kLegendRingCount) {
                auto& ring = legendIconRings_[i];
                ring->SetRadii(kLegendIconRadius, (std::max)(kMinInnerRadius, kLegendIconRadius - kIconRingThickness));
                ring->GetMaterialData()->color = kRingColors[i];
                ring->SetPosition({ iconCenterX - kLegendIconRadius, rowCenterY - kLegendIconRadius, kZero });
                ring->Update();
                ring->Draw("white", true);
            }

            if (i == 0 && legendEnemyCoreDot_) {
                legendEnemyCoreDot_->SetRadius(kMapEnemyCoreDotRadius);
                legendEnemyCoreDot_->GetMaterialData()->color = kLegendEnemyRing;
                legendEnemyCoreDot_->SetPosition({ iconCenterX - kMapEnemyCoreDotRadius, rowCenterY - kMapEnemyCoreDotRadius, kZero });
                legendEnemyCoreDot_->Update();
                legendEnemyCoreDot_->Draw("white", true);
            } else if (i == 1 && legendTrapInnerRing_) {
                float innerR = kLegendIconRadius * kMapTrapInnerRingRatio;
                legendTrapInnerRing_->SetRadii(innerR, (std::max)(kMinInnerRadius, innerR - kTrapInnerRingThickness));
                legendTrapInnerRing_->GetMaterialData()->color = kLegendTrapInnerRing;
                legendTrapInnerRing_->SetPosition({ iconCenterX - innerR, rowCenterY - innerR, kZero });
                legendTrapInnerRing_->Update();
                legendTrapInnerRing_->Draw("white", true);
            }
        } else if (legendBuildingIconSprite_) {
            float boxSize = kLegendIconRadius * kTwo;
            legendBuildingIconSprite_->SetSize(boxSize, boxSize);
            legendBuildingIconSprite_->GetMaterialData()->color = kDxMapBuildingFillColor;
            legendBuildingIconSprite_->SetPosition({ iconCenterX - kLegendIconRadius, rowCenterY - kLegendIconRadius, kZero });
            legendBuildingIconSprite_->Update();
            legendBuildingIconSprite_->Draw("white", true);
        }

        if (legendItemTextObjs_[i] && legendItemTextGens_[i]) {
            float textY = rowCenterY - legendItemTextHeights_[i] * kHalf;
            legendItemTextObjs_[i]->SetPosition({ textX, textY, kZero });
            legendItemTextObjs_[i]->SetColor(kDxTextColor);
            legendItemTextObjs_[i]->Update();
            legendItemTextObjs_[i]->Draw(legendItemTextGens_[i]->GetGpuHandle(), true);
        }
    }

    // 4. カメラモード切替トグルボタン
    if (camToggleBtnSprite_) {
        float btnX = panelX;
        float btnY = panelY - kCamToggleBtnGap - kCamToggleBtnHeight;
        bool isHoverBtn = (targetMouseX >= btnX && targetMouseX <= btnX + kLegendPanelWidth &&
                           targetMouseY >= btnY && targetMouseY <= btnY + kCamToggleBtnHeight);
        bool isFree = (drawRouteCam_ != nullptr && drawRouteCam_->IsFreeRoam());

        Vector4 btnBg = isFree ? (isHoverBtn ? kCamFreeHoverBg : kCamFreeBg)
                               : (isHoverBtn ? kCamAutoHoverBg : kCamAutoBg);
        Vector4 btnBorder = isFree ? kCamFreeBorderColor : kDxPanelBorderColor;

        camToggleBtnSprite_->SetPosition({ btnX, btnY, kZero });
        camToggleBtnSprite_->SetSize(kLegendPanelWidth, kCamToggleBtnHeight);
        camToggleBtnSprite_->GetMaterialData()->color = btnBg;
        camToggleBtnSprite_->Update();
        camToggleBtnSprite_->Draw("white", true);

        camToggleBtnBorders_[0]->SetPoints({ btnX, btnY }, { btnX + kLegendPanelWidth, btnY });
        camToggleBtnBorders_[1]->SetPoints({ btnX, btnY + kCamToggleBtnHeight }, { btnX + kLegendPanelWidth, btnY + kCamToggleBtnHeight });
        camToggleBtnBorders_[2]->SetPoints({ btnX, btnY }, { btnX, btnY + kCamToggleBtnHeight });
        camToggleBtnBorders_[3]->SetPoints({ btnX + kLegendPanelWidth, btnY }, { btnX + kLegendPanelWidth, btnY + kCamToggleBtnHeight });
        for (int i = 0; i < kBoxBorderCount; ++i) {
            camToggleBtnBorders_[i]->GetMaterialData()->color = btnBorder;
            camToggleBtnBorders_[i]->Update();
            camToggleBtnBorders_[i]->Draw("white", true);
        }

        TextTextureGenerator* btnGen = isFree ? camToggleTextFreeGen_.get() : camToggleTextAutoGen_.get();
        float textW = isFree ? camToggleFreeW_ : camToggleAutoW_;
        float textH = isFree ? camToggleFreeH_ : camToggleAutoH_;
        if (camToggleTextObj_ && btnGen && textW > kZero) {
            camToggleTextObj_->SetSize(textW, textH);
            camToggleTextObj_->SetPosition({ btnX + (kLegendPanelWidth - textW) * kHalf, btnY + (kCamToggleBtnHeight - textH) * kHalf, kZero });
            camToggleTextObj_->SetColor(kDxTextColor);
            camToggleTextObj_->Update();
            camToggleTextObj_->Draw(btnGen->GetGpuHandle(), true);
        }

        // 5. 自由カメラモード中のみ操作ガイドパネルを表示
        if (isFree && freeCamHintBgSprite_) {
            float hintX = btnX;
            float hintY = btnY - kCamToggleBtnGap - kFreeCamHintHeight;

            freeCamHintBgSprite_->SetPosition({ hintX, hintY, kZero });
            freeCamHintBgSprite_->SetSize(kLegendPanelWidth, kFreeCamHintHeight);
            freeCamHintBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
            freeCamHintBgSprite_->Update();
            freeCamHintBgSprite_->Draw("white", true);

            freeCamHintBorders_[0]->SetPoints({ hintX, hintY }, { hintX + kLegendPanelWidth, hintY });
            freeCamHintBorders_[1]->SetPoints({ hintX, hintY + kFreeCamHintHeight }, { hintX + kLegendPanelWidth, hintY + kFreeCamHintHeight });
            freeCamHintBorders_[2]->SetPoints({ hintX, hintY }, { hintX, hintY + kFreeCamHintHeight });
            freeCamHintBorders_[3]->SetPoints({ hintX + kLegendPanelWidth, hintY }, { hintX + kLegendPanelWidth, hintY + kFreeCamHintHeight });
            for (int i = 0; i < kBoxBorderCount; ++i) {
                freeCamHintBorders_[i]->GetMaterialData()->color = kCamFreeBorderColor;
                freeCamHintBorders_[i]->Update();
                freeCamHintBorders_[i]->Draw("white", true);
            }

            if (freeCamHintLine1Obj_ && freeCamHintLine1Gen_) {
                freeCamHintLine1Obj_->SetPosition({ hintX + kHintPadX, hintY + kHintLine1PadY, kZero });
                freeCamHintLine1Obj_->SetColor(kDxTextColor);
                freeCamHintLine1Obj_->Update();
                freeCamHintLine1Obj_->Draw(freeCamHintLine1Gen_->GetGpuHandle(), true);
            }
            if (freeCamHintLine2Obj_ && freeCamHintLine2Gen_) {
                freeCamHintLine2Obj_->SetPosition({ hintX + kHintPadX, hintY + kHintLine2PadY, kZero });
                freeCamHintLine2Obj_->SetColor(kDxSubTextColor);
                freeCamHintLine2Obj_->Update();
                freeCamHintLine2Obj_->Draw(freeCamHintLine2Gen_->GetGpuHandle(), true);
            }
        }
    }
}

void DrawRouteHudScript::RenderGoSignDirectX() {
    Vector2 viewSize = GameViewWindow::GetGameViewSize();
    Vector2 mousePos = GameViewWindow::GetMousePosition();
    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    float targetMouseX = kZero;
    float targetMouseY = kZero;
    if (viewSize.x > kZero && viewSize.y > kZero) {
        targetMouseX = mousePos.x * (kRenderWidth / viewSize.x);
        targetMouseY = mousePos.y * (kRenderHeight / viewSize.y);
    }

    float goBtnMinX = (kRenderWidth - kGoButtonWidth) * kHalf;
    float goBtnMinY = kRenderHeight - kGoButtonMarginBottom - kGoButtonHeight;
    float goBtnMaxX = goBtnMinX + kGoButtonWidth;
    float goBtnMaxY = goBtnMinY + kGoButtonHeight;

    float resetBtnMinX = (kRenderWidth - kResetButtonWidth) * kHalf;
    float resetBtnMinY = goBtnMinY - kResetButtonHeight - kResetBtnSpacing;
    float resetBtnMaxX = resetBtnMinX + kResetButtonWidth;
    float resetBtnMaxY = resetBtnMinY + kResetButtonHeight;

    bool isHoverReset = (targetMouseX >= resetBtnMinX && targetMouseX <= resetBtnMaxX &&
                         targetMouseY >= resetBtnMinY && targetMouseY <= resetBtnMaxY);
    bool isHoverGo = (targetMouseX >= goBtnMinX && targetMouseX <= goBtnMaxX &&
                      targetMouseY >= goBtnMinY && targetMouseY <= goBtnMaxY);

    // 1. リセットボタン描画
    resetBtnSprite_->SetPosition({ resetBtnMinX, resetBtnMinY, kZero });
    resetBtnSprite_->SetSize(kResetButtonWidth, kResetButtonHeight);
    resetBtnSprite_->GetMaterialData()->color = isHoverReset ? kDxResetBtnHoverBg : kDxResetBtnNormalBg;
    resetBtnSprite_->Update();
    resetBtnSprite_->Draw("white", true);

    float rTextX = resetBtnMinX + (kResetButtonWidth - resetBtnTextGen_->GetWidth()) * kHalf;
    float rTextY = resetBtnMinY + (kResetButtonHeight - resetBtnTextGen_->GetHeight()) * kHalf;
    resetBtnTextObj_->SetPosition({ rTextX, rTextY, kZero });
    resetBtnTextObj_->Update();
    resetBtnTextObj_->Draw(resetBtnTextGen_->GetGpuHandle(), true);

    // 2. メイン GO ボタン描画
    goBtnSprite_->SetPosition({ goBtnMinX, goBtnMinY, kZero });
    goBtnSprite_->SetSize(kGoButtonWidth, kGoButtonHeight);
    goBtnSprite_->GetMaterialData()->color = isHoverGo ? kDxGoBtnHoverBg : kDxGoBtnNormalBg;
    goBtnSprite_->Update();
    goBtnSprite_->Draw("white", true);

    float gTextX = goBtnMinX + (kGoButtonWidth - goBtnTextGen_->GetWidth()) * kHalf;
    float gTextY = goBtnMinY + (kGoButtonHeight - goBtnTextGen_->GetHeight()) * kHalf;
    goBtnTextObj_->SetPosition({ gTextX, gTextY, kZero });
    goBtnTextObj_->Update();
    goBtnTextObj_->Draw(goBtnTextGen_->GetGpuHandle(), true);
}

void DrawRouteHudScript::RenderGuidanceDirectX() {
    if (!guidanceBgSprite_ || !guidanceTextObj_ || !guidanceTextGen_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    float panelX = (kRenderWidth - kGuidancePanelWidth) * kHalf;
    float panelY = kGuidancePanelMarginTop;

    bool isGoal = (routeMgr_ && routeMgr_->HasReachedGoal());
    const std::string& currentPrompt = isGoal ? kGuidanceGoalPrompt : kGuidanceDrawPrompt;
    Vector4 borderColor = isGoal ? kDxPanelConnectedBorderColor : kDxGuidanceBorderColor;
    Vector4 textColor = isGoal ? kDxStartTextColor : kDxTextColor;

    guidanceBgSprite_->SetPosition({ panelX, panelY, kZero });
    guidanceBgSprite_->SetSize(kGuidancePanelWidth, kGuidancePanelHeight);
    guidanceBgSprite_->GetMaterialData()->color = kDxGuidanceBgColor;
    guidanceBgSprite_->Update();
    guidanceBgSprite_->Draw("white", true);

    guidanceBorders_[0]->SetPoints({ panelX, panelY }, { panelX + kGuidancePanelWidth, panelY });
    guidanceBorders_[1]->SetPoints({ panelX, panelY + kGuidancePanelHeight }, { panelX + kGuidancePanelWidth, panelY + kGuidancePanelHeight });
    guidanceBorders_[2]->SetPoints({ panelX, panelY }, { panelX, panelY + kGuidancePanelHeight });
    guidanceBorders_[3]->SetPoints({ panelX + kGuidancePanelWidth, panelY }, { panelX + kGuidancePanelWidth, panelY + kGuidancePanelHeight });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        guidanceBorders_[i]->GetMaterialData()->color = borderColor;
        guidanceBorders_[i]->Update();
        guidanceBorders_[i]->Draw("white", true);
    }

    if (lastGuidanceText_ != currentPrompt) {
        lastGuidanceText_ = currentPrompt;
        guidanceTextGen_->Generate(currentPrompt, "Yu Gothic UI", kGuidanceFontSize, kFontWeightMedium, true, false, false);
        guidanceTextObj_->SetSize(static_cast<float>(guidanceTextGen_->GetWidth()), static_cast<float>(guidanceTextGen_->GetHeight()));
    }

    float textX = panelX + (kGuidancePanelWidth - guidanceTextGen_->GetWidth()) * kHalf;
    float textY = panelY + (kGuidancePanelHeight - guidanceTextGen_->GetHeight()) * kHalf;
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

    bool hasGoal = (routeMgr_ && routeMgr_->HasReachedGoal());
    ImGui::Text("ルート状態: %s", hasGoal ? "ゴール到達済み (発進待機)" : "ルート手書き待機中");
#endif
}
