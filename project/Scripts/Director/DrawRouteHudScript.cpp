#include "Scripts/Director/DrawRouteHudScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteCameraScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Circle/Circle2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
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
#include <limits>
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
    constexpr float kPulseWrapLimit = 1000.0f;
    constexpr int kLeftMouseButton = 0;
    constexpr int kRightMouseButton = 1;
    constexpr int kGridLineCount = 4;
    constexpr int kHorizontalGridCount = 3;
    constexpr int kDiamondEdgeCount = 4;
    constexpr size_t kTitleBufferSize = 64;
    constexpr size_t kSummaryBufferSize = 128;
    constexpr size_t kCardBufferSize = 160;
    constexpr float kColorByteMax = 255.0f;

    // テキスト・枠線・レイアウト補助定数
    constexpr float kMapBorderThickNormal = 1.5f;
    constexpr float kMapBorderThickConnected = 2.0f;
    constexpr float kMapInnerBorderThickness = 1.0f;
    constexpr float kSummaryBorderThickness = 1.2f;
    constexpr float kHoverCardBorderThickness = 1.6f;
    constexpr float kHoverConnectorThickness = 1.6f;
    constexpr float kGridLineThickness = 1.0f;
    constexpr float kGuidanceBorderThickness = 2.0f;
    constexpr float kLegendBorderThickness = 1.5f;
    constexpr float kCamToggleBorderThickness = 1.5f;
    constexpr float kFreeCamHintBorderThickness = 1.2f;
    constexpr float kMapTitleTopPad = 9.0f;
    constexpr float kMapTitleFontSize = 12.0f;
    constexpr float kSummaryFontSize = 11.5f;
    constexpr float kSummaryHorizontalPad = 10.0f;
    constexpr float kGoBtnFontSize = 18.0f;
    constexpr float kResetBtnFontSize = 13.0f;
    constexpr float kGuidanceFontSize = 14.0f;
    constexpr int kFontWeightRegular = 0;
    constexpr int kFontWeightMedium = 1;

    // 共通アイコン描画＆ミニマップハイライト定数
    constexpr float kIconFillAlphaNormal = 0.22f;
    constexpr float kIconFillAlphaTriggered = 0.30f;
    constexpr float kIconFillAlphaHovered = 0.38f;
    constexpr float kIconRingAlphaNormal = 0.86f;
    constexpr float kIconRingAlphaTriggered = 0.96f;
    constexpr float kIconRingAlphaHovered = 1.00f;
    constexpr float kIconInnerRingAlpha = 0.84f;
    constexpr float kAvoidedAlphaScale = 0.44f;
    constexpr float kFullAlphaScale = 1.00f;
    constexpr float kMapRingThickness = 1.7f;
    constexpr float kMapInnerRingThickness = 1.3f;
    constexpr float kMinMapCircleRadius = 8.0f;
    constexpr float kMinMapTrapRadius = 8.5f;
    constexpr float kMinTrapInnerRingDrawRadius = 2.2f;
    constexpr float kMapMarkRadiusRatio = 0.36f;
    constexpr float kMinMapMarkRadius = 4.8f;
    constexpr float kMaxMapMarkRadius = 8.5f;
    constexpr float kMapMarkLineThickness = 1.8f;
    constexpr float kMapCoreDotRadius = 3.0f;
    constexpr float kMapStartGoalMarkRadius = 9.5f;
    constexpr float kMapStartGoalLineThickness = 2.1f;
    constexpr float kLegendMarkRadiusCircled = 4.9f;
    constexpr float kLegendMarkRadiusUnbound = 7.6f;
    constexpr float kLegendMarkLineThickness = 1.6f;
    constexpr float kLegendCoreDotRadius = 2.6f;
    constexpr float kChevronTopRatio = 0.78f;
    constexpr float kChevronHalfWidthRatio = 0.90f;
    constexpr float kChevronBottomRatio = 0.62f;
    constexpr float kDiagMarkRatio = 0.72f;
    constexpr float kInnerDiamondRatio = 0.52f;
    constexpr float kStartTriHalfWRatio = 0.82f;
    constexpr float kStartTriBotRatio = 0.72f;
    constexpr float kCoreDotSmallRatio = 0.82f;
    constexpr float kTriggeredRingOffset = 2.4f;
    constexpr float kHoveredRingOffset = 3.6f;
    constexpr float kTriggeredRingThickness = 1.8f;
    constexpr float kHoveredRingThickness = 2.4f;
    constexpr float kTriggeredRingAlpha = 0.92f;
    constexpr float kHoverHaloSpread = 7.0f;
    constexpr float kHoverHaloThickness = 1.5f;
    constexpr float kHoverHaloMaxAlpha = 0.85f;
    constexpr float kGoalPulseRingThickness = 1.5f;
    constexpr float kHoverCardConnectorPadY = 12.0f;
    constexpr float kDefaultTileSizeFallback = 4.0f;

    // 3D上空コンパクト IFF 識別タグ描画定数
    constexpr float kOverheadNearClipW = 0.25f;
    constexpr float kOverheadMaxDistW = 195.0f;
    constexpr float kOverheadFadeStartW = 65.0f;
    constexpr float kOverheadFarMinAlpha = 0.68f;
    constexpr float kOverheadScreenCullMargin = 90.0f;
    constexpr float kOverheadGroundAnchorY = 0.25f;
    constexpr float kOverheadHoverBobAmpY = 0.45f;
    constexpr float kOverheadHoverBobSpeed = 3.2f;
    constexpr float kOverheadTagBgAlpha = 236.0f / 255.0f;
    constexpr float kOverheadTagHoverBgAlpha = 248.0f / 255.0f;
    constexpr float kOverheadTagBorderThickNormal = 1.4f;
    constexpr float kOverheadTagBorderThickHovered = 2.2f;
    constexpr float kOverheadTagMarkRadius = 3.6f;
    constexpr float kOverheadTagMarkThickness = 1.4f;
    constexpr float kOverheadTagDotRadius = 2.1f;
    constexpr float kOverheadGuideLineThickNormal = 1.2f;
    constexpr float kOverheadGuideLineThickTriggered = 1.6f;
    constexpr float kOverheadGuideLineThickHovered = 2.4f;
    constexpr float kOverheadGuideAlphaNormal = 0.56f;
    constexpr float kOverheadGuideAlphaTriggered = 0.86f;
    constexpr float kOverheadGroundDotRadiusNormal = 2.6f;
    constexpr float kOverheadGroundDotRadiusHovered = 4.0f;
    constexpr float kOverheadGroundHoverRingBase = 6.0f;
    constexpr float kOverheadGroundHoverRingSpread = 9.0f;
    constexpr float kOverheadGroundHoverRingThick = 1.7f;
    constexpr Vector4 kOverheadTagBgRgb = { 8.0f / 255.0f, 13.0f / 255.0f, 24.0f / 255.0f, 1.0f };

    // 凡例・カメラボタン描画定数
    constexpr float kHeaderTopPad = 8.0f;
    constexpr float kTextOffsetFromIcon = 10.0f;
    constexpr float kHintPadX = 12.0f;
    constexpr float kGuidanceHorizontalPad = 36.0f;

    // DirectX 12 2D 描画用カラー (高コントラスト戦術ダークグラス配色：白ビル屋根上でも高可読性)
    constexpr Vector4 kDxPanelBgColor = { 10.0f / 255.0f, 15.0f / 255.0f, 28.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxPanelBorderColor = { 55.0f / 255.0f, 200.0f / 255.0f, 255.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxPanelConnectedBorderColor = { 65.0f / 255.0f, 245.0f / 255.0f, 175.0f / 255.0f, 255.0f / 255.0f };
    constexpr Vector4 kDxPanelInnerBgColor = { 6.0f / 255.0f, 10.0f / 255.0f, 19.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxPanelInnerBorderColor = { 35.0f / 255.0f, 115.0f / 255.0f, 170.0f / 255.0f, 190.0f / 255.0f };
    constexpr Vector4 kDxSummaryBgColor = { 8.0f / 255.0f, 14.0f / 255.0f, 26.0f / 255.0f, 246.0f / 255.0f };
    constexpr Vector4 kDxHoverCardBgColor = { 8.0f / 255.0f, 13.0f / 255.0f, 24.0f / 255.0f, 246.0f / 255.0f };
    constexpr Vector4 kDxMapBuildingFillColor = { 58.0f / 255.0f, 76.0f / 255.0f, 106.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kDxGridLineColor = { 45.0f / 255.0f, 82.0f / 255.0f, 115.0f / 255.0f, 130.0f / 255.0f };
    constexpr Vector4 kDxStartColor = { 210.0f / 255.0f, 248.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxGoalColor = { 255.0f / 255.0f, 245.0f / 255.0f, 195.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxGoalConnectedColor = { 100.0f / 255.0f, 255.0f / 255.0f, 225.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxDrawingRouteColor = { 255.0f / 255.0f, 195.0f / 255.0f, 50.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxCompletedRouteColor = { 55.0f / 255.0f, 232.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxDangerRouteColor = { 255.0f / 255.0f, 65.0f / 255.0f, 40.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxWarningTextColor = { 255.0f / 255.0f, 110.0f / 255.0f, 85.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxTextColor = { 240.0f / 255.0f, 248.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxSubTextColor = { 175.0f / 255.0f, 205.0f / 255.0f, 230.0f / 255.0f, 1.0f };
    constexpr Vector4 kSolidWhite = { 1.0f, 1.0f, 1.0f, 1.0f };

    constexpr Vector4 kDxGoBtnNormalBg = { 18.0f / 255.0f, 155.0f / 255.0f, 90.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxGoBtnHoverBg = { 40.0f / 255.0f, 215.0f / 255.0f, 125.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxResetBtnNormalBg = { 24.0f / 255.0f, 34.0f / 255.0f, 54.0f / 255.0f, 238.0f / 255.0f };
    constexpr Vector4 kDxResetBtnHoverBg = { 55.0f / 255.0f, 75.0f / 255.0f, 110.0f / 255.0f, 250.0f / 255.0f };

    constexpr Vector4 kDxGuidanceBgColor = { 8.0f / 255.0f, 14.0f / 255.0f, 26.0f / 255.0f, 242.0f / 255.0f };
    constexpr Vector4 kDxGuidanceBorderColor = { 55.0f / 255.0f, 200.0f / 255.0f, 255.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kDxStartTextColor = { 95.0f / 255.0f, 250.0f / 255.0f, 190.0f / 255.0f, 1.0f };

    // 全種統一カラー＆中心マークハイライト色（ミニマップ・凡例・ホバーカードで完全共有）
    struct GimmickIconPalette {
        Vector4 accent;
        Vector4 mark;
    };

    constexpr GimmickIconPalette kPaletteNormal  = { { 1.00f, 0.45f, 0.10f, 1.00f }, { 1.00f, 0.90f, 0.48f, 1.00f } };
    constexpr GimmickIconPalette kPaletteFast    = { { 0.15f, 0.78f, 1.00f, 1.00f }, { 0.74f, 0.96f, 1.00f, 1.00f } };
    constexpr GimmickIconPalette kPaletteShooter = { { 0.15f, 0.95f, 0.45f, 1.00f }, { 0.72f, 1.00f, 0.84f, 1.00f } };
    constexpr GimmickIconPalette kPaletteBomber  = { { 1.00f, 0.94f, 0.10f, 1.00f }, { 1.00f, 0.99f, 0.62f, 1.00f } };
    constexpr GimmickIconPalette kPaletteHeavy   = { { 0.95f, 0.18f, 0.22f, 1.00f }, { 1.00f, 0.68f, 0.68f, 1.00f } };
    constexpr GimmickIconPalette kPaletteBoss    = { { 0.90f, 0.15f, 0.96f, 1.00f }, { 1.00f, 0.72f, 1.00f, 1.00f } };
    constexpr GimmickIconPalette kPaletteTrap    = { { 0.88f, 0.24f, 1.00f, 1.00f }, { 0.98f, 0.76f, 1.00f, 1.00f } };

    constexpr Vector4 kCamAutoBg = { 12.0f / 255.0f, 32.0f / 255.0f, 56.0f / 255.0f, 242.0f / 255.0f };
    constexpr Vector4 kCamAutoHoverBg = { 26.0f / 255.0f, 66.0f / 255.0f, 108.0f / 255.0f, 250.0f / 255.0f };
    constexpr Vector4 kCamFreeBg = { 46.0f / 255.0f, 20.0f / 255.0f, 68.0f / 255.0f, 242.0f / 255.0f };
    constexpr Vector4 kCamFreeHoverBg = { 78.0f / 255.0f, 38.0f / 255.0f, 114.0f / 255.0f, 250.0f / 255.0f };
    constexpr Vector4 kCamFreeBorderColor = { 225.0f / 255.0f, 130.0f / 255.0f, 255.0f / 255.0f, 248.0f / 255.0f };

    const std::string kGuidanceDrawPrompt = "左下の2DマップをドラッグしてSTART(▲)からGOAL(◈)まで線を引いてください";
    const std::string kGuidanceGoalPrompt = "ルート完成！ [SPACE]キー または [GO!] ボタンで発進します";

    // XZ平面上の点と線分の最小二乗距離
    float PointToSegmentDistSqXZ(const Vector3& p, const Vector3& a, const Vector3& b) {
        const float abX = b.x - a.x;
        const float abZ = b.z - a.z;
        const float apX = p.x - a.x;
        const float apZ = p.z - a.z;
        const float abLenSq = abX * abX + abZ * abZ;
        if (abLenSq <= kMinPositive * kMinPositive) {
            return apX * apX + apZ * apZ;
        }
        const float t = std::clamp((apX * abX + apZ * abZ) / abLenSq, kZero, kOne);
        const float closestX = a.x + abX * t;
        const float closestZ = a.z + abZ * t;
        const float dx = p.x - closestX;
        const float dz = p.z - closestZ;
        return dx * dx + dz * dz;
    }

    // 描画ルートが敵スポーン地点を発動させるか（EnemySpawnPointScript::CheckAndTrigger と完全一致）
    bool DoesRouteTriggerSpawn(const EnemySpawnPointScript* sp, const std::vector<Vector3>& routePts) {
        if (!sp || !sp->GetOwner() || routePts.size() < 2) {
            return false;
        }
        const Vector3 center = sp->GetOwner()->GetPosition();
        if (sp->IsUseCircleRadiusTrigger()) {
            const float trigR = sp->GetEffectiveRadius() + sp->GetTriggerMarginRadius();
            const float trigRSq = trigR * trigR;
            for (size_t i = 0; i + 1 < routePts.size(); ++i) {
                if (PointToSegmentDistSqXZ(center, routePts[i], routePts[i + 1]) <= trigRSq) {
                    return true;
                }
            }
            return false;
        }
        const float triggerZ = sp->GetTriggerZ();
        for (const auto& pt : routePts) {
            if (pt.z >= triggerZ) {
                return true;
            }
        }
        return false;
    }

    // 描画ルートが拘束トラップを発動させるか（RestraintTrapScript と完全一致）
    bool DoesRouteTriggerTrap(const RestraintTrapScript* trap, const std::vector<Vector3>& routePts) {
        if (!trap || !trap->GetOwner() || routePts.size() < 2) {
            return false;
        }
        const Vector3 center = trap->GetOwner()->GetPosition();
        const float trigR = trap->GetTrapRadius();
        const float trigRSq = trigR * trigR;
        for (size_t i = 0; i + 1 < routePts.size(); ++i) {
            if (PointToSegmentDistSqXZ(center, routePts[i], routePts[i + 1]) <= trigRSq) {
                return true;
            }
        }
        return false;
    }

    // 3Dワールド座標を2Dクライアントスクリーン座標へ投影（カメラ背面時は false）
    bool ProjectWorldToScreen(const Vector3& worldPos, const Matrix4x4& viewProj,
                              float renderWidth, float renderHeight,
                              Vector2& outScreen, float& outClipW) {
        const float w = worldPos.x * viewProj.m[0][3] + worldPos.y * viewProj.m[1][3] +
                        worldPos.z * viewProj.m[2][3] + viewProj.m[3][3];
        outClipW = w;
        if (w <= kOverheadNearClipW) {
            return false;
        }
        const float invW = kOne / w;
        const float ndcX = (worldPos.x * viewProj.m[0][0] + worldPos.y * viewProj.m[1][0] +
                            worldPos.z * viewProj.m[2][0] + viewProj.m[3][0]) * invW;
        const float ndcY = (worldPos.x * viewProj.m[0][1] + worldPos.y * viewProj.m[1][1] +
                            worldPos.z * viewProj.m[2][1] + viewProj.m[3][1]) * invW;
        outScreen.x = (ndcX * kHalf + kHalf) * renderWidth;
        outScreen.y = (-ndcY * kHalf + kHalf) * renderHeight;
        return true;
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
        hoverCardBorders_[i].reset();
        threatSummaryBorders_[i].reset();
        mapInnerBorders_[i].reset();
        mapBorders_[i].reset();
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
    mapTitleTextGen_.reset();
    mapTitleTextObj_.reset();
    resetBtnTextGen_.reset();
    resetBtnTextObj_.reset();
    resetBtnSprite_.reset();
    goBtnTextGen_.reset();
    goBtnTextObj_.reset();
    goBtnSprite_.reset();
    hoverCardTipGen_.reset();
    hoverCardTipObj_.reset();
    hoverCardStatGen_.reset();
    hoverCardStatObj_.reset();
    hoverCardTitleGen_.reset();
    hoverCardTitleObj_.reset();
    hoverCardConnectorLine_.reset();
    hoverCardAccentSprite_.reset();
    hoverCardBgSprite_.reset();
    threatSummaryTextGen_.reset();
    threatSummaryTextObj_.reset();
    threatSummaryBgSprite_.reset();
    overheadTagTextObjPool_.clear();
    overheadTagBgPool_.clear();
    for (int i = 0; i < kOverheadTagKindCount; ++i) {
        overheadTagTextGens_[i].reset();
    }
    iconLinePool_.clear();
    iconRingPool_.clear();
    iconCirclePool_.clear();
    mapBuildingSprites_.clear();
    routeLinePool_.clear();
    goalPulseRing_.reset();
    gridLines_.clear();
    mapInnerSprite_.reset();
    mapBgSprite_.reset();
}

void DrawRouteHudScript::Awake() {
    sInstance_ = this;
    pulseAnimTimer_ = kZero;
    hoveredSpawnPoint_ = nullptr;
    hoveredTrap_ = nullptr;
    lastGuidanceText_.clear();
    lastMapTitleText_.clear();
    lastThreatSummaryText_.clear();
    lastHoverCardKey_.clear();
}

void DrawRouteHudScript::Start() {
    ResolveDependencies();
    Ensure2DObjects();
}

void DrawRouteHudScript::OnUpdate() {
    if (!routeMgr_ || !drawRouteCam_ || !spawnMgr_) {
        ResolveDependencies();
    }
    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    if (!phaseCtrl || phaseCtrl->GetCurrentPhase() != GamePhaseControllerScript::Phase::DrawRoute) {
        hoveredSpawnPoint_ = nullptr;
        hoveredTrap_ = nullptr;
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

    // 2. 外枠・内枠・サマリー枠・ホバーカード枠4辺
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

        threatSummaryBorders_[i] = std::make_unique<Line2DObject>();
        threatSummaryBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(threatSummaryBorders_[i].get());
        threatSummaryBorders_[i]->SetThickness(kSummaryBorderThickness);
        threatSummaryBorders_[i]->GetMaterialData()->color = kDxPanelInnerBorderColor;

        hoverCardBorders_[i] = std::make_unique<Line2DObject>();
        hoverCardBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(hoverCardBorders_[i].get());
        hoverCardBorders_[i]->SetThickness(kHoverCardBorderThickness);
        hoverCardBorders_[i]->GetMaterialData()->color = kDxPanelBorderColor;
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

    // 4. ゴール到達波紋リング
    goalPulseRing_ = std::make_unique<Ring2DObject>();
    goalPulseRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goalPulseRing_.get());
    goalPulseRing_->GetMaterialData()->color = kDxGoalConnectedColor;

    // 4-b. 脅威サマリーバー（マップ下部）
    threatSummaryBgSprite_ = std::make_unique<SpriteObject>();
    threatSummaryBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(threatSummaryBgSprite_.get());
    threatSummaryBgSprite_->GetMaterialData()->color = kDxSummaryBgColor;

    threatSummaryTextObj_ = std::make_unique<TextObject2D>();
    threatSummaryTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(threatSummaryTextObj_.get());
    threatSummaryTextGen_ = std::make_unique<TextTextureGenerator>();
    lastThreatSummaryText_.clear();

    // 4-c. ホバー詳細情報カード（マップ右側）
    hoverCardBgSprite_ = std::make_unique<SpriteObject>();
    hoverCardBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hoverCardBgSprite_.get());
    hoverCardBgSprite_->GetMaterialData()->color = kDxHoverCardBgColor;

    hoverCardAccentSprite_ = std::make_unique<SpriteObject>();
    hoverCardAccentSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hoverCardAccentSprite_.get());

    hoverCardConnectorLine_ = std::make_unique<Line2DObject>();
    hoverCardConnectorLine_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hoverCardConnectorLine_.get());
    hoverCardConnectorLine_->SetThickness(kHoverConnectorThickness);

    hoverCardTitleObj_ = std::make_unique<TextObject2D>();
    hoverCardTitleObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hoverCardTitleObj_.get());
    hoverCardTitleGen_ = std::make_unique<TextTextureGenerator>();

    hoverCardStatObj_ = std::make_unique<TextObject2D>();
    hoverCardStatObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hoverCardStatObj_.get());
    hoverCardStatGen_ = std::make_unique<TextTextureGenerator>();

    hoverCardTipObj_ = std::make_unique<TextObject2D>();
    hoverCardTipObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hoverCardTipObj_.get());
    hoverCardTipGen_ = std::make_unique<TextTextureGenerator>();
    lastHoverCardKey_.clear();

    // 5. GOサインボタン & 下部リセットボタン（リセットは下部中央1箇所へ一本化）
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
    lastMapTitleText_.clear();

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

    // 9. 画面右下 ギミック一覧（GIMMICK LEGEND）パネル（全10種事前生成＆現在エリア自動フィルタ）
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
    if (legendHeaderTextGen_->Generate("GIMMICK LEGEND (マップ凡例)", "Yu Gothic UI", kLegendHeaderFontSize, kFontWeightMedium, true, false, false)) {
        legendHeaderWidth_ = static_cast<float>(legendHeaderTextGen_->GetWidth());
        legendHeaderTextObj_->SetSize(
            legendHeaderWidth_,
            static_cast<float>(legendHeaderTextGen_->GetHeight()));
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
        if (legendItemTextGens_[i]->Generate(kLegendLabels[i], "Yu Gothic UI", kLegendLabelFontSize, kFontWeightRegular, true, false, false)) {
            float tw = static_cast<float>(legendItemTextGens_[i]->GetWidth());
            float th = static_cast<float>(legendItemTextGens_[i]->GetHeight());
            legendItemTextObjs_[i]->SetSize(tw, th);
            legendItemTextWidths_[i] = tw;
            legendItemTextHeights_[i] = th;
        }
    }

    // 10. カメラモード切替ボタン＆自由カメラ操作ヒントUIパーツ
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
    if (camToggleTextAutoGen_->Generate("[C] カメラ: 自動見回し", "Yu Gothic UI", kCamToggleFontSize, kFontWeightMedium, true, false, false)) {
        camToggleAutoW_ = static_cast<float>(camToggleTextAutoGen_->GetWidth());
        camToggleAutoH_ = static_cast<float>(camToggleTextAutoGen_->GetHeight());
    }
    camToggleTextFreeGen_ = std::make_unique<TextTextureGenerator>();
    if (camToggleTextFreeGen_->Generate("[C] カメラ: 自由操作", "Yu Gothic UI", kCamToggleFontSize, kFontWeightMedium, true, false, false)) {
        camToggleFreeW_ = static_cast<float>(camToggleTextFreeGen_->GetWidth());
        camToggleFreeH_ = static_cast<float>(camToggleTextFreeGen_->GetHeight());
    }

    freeCamHintLine1Obj_ = std::make_unique<TextObject2D>();
    freeCamHintLine1Obj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintLine1Obj_.get());
    freeCamHintLine1Gen_ = std::make_unique<TextTextureGenerator>();
    if (freeCamHintLine1Gen_->Generate("左ドラッグ: 視点回転 / WASD: 移動", "Yu Gothic UI", kFreeCamHintFontSize, kFontWeightRegular, true, false, false)) {
        freeCamHintLine1W_ = static_cast<float>(freeCamHintLine1Gen_->GetWidth());
        freeCamHintLine1H_ = static_cast<float>(freeCamHintLine1Gen_->GetHeight());
        freeCamHintLine1Obj_->SetSize(freeCamHintLine1W_, freeCamHintLine1H_);
    }

    freeCamHintLine2Obj_ = std::make_unique<TextObject2D>();
    freeCamHintLine2Obj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(freeCamHintLine2Obj_.get());
    freeCamHintLine2Gen_ = std::make_unique<TextTextureGenerator>();
    if (freeCamHintLine2Gen_->Generate("Q・E / ホイール: 高さ調整", "Yu Gothic UI", kFreeCamHintFontSize, kFontWeightRegular, true, false, false)) {
        freeCamHintLine2W_ = static_cast<float>(freeCamHintLine2Gen_->GetWidth());
        freeCamHintLine2H_ = static_cast<float>(freeCamHintLine2Gen_->GetHeight());
        freeCamHintLine2Obj_->SetSize(freeCamHintLine2W_, freeCamHintLine2H_);
    }

    // 11. 3D上空コンパクト IFF 識別タグ用テキスト事前生成（DrawRoute専用・7種1回限り生成）
    const char* kOverheadTagLabels[kOverheadTagKindCount] = {
        "通常",
        "俊足",
        "狙撃",
        "爆弾",
        "重装",
        "★BOSS",
        "拘束"
    };
    for (int i = 0; i < kOverheadTagKindCount; ++i) {
        overheadTagTextGens_[i] = std::make_unique<TextTextureGenerator>();
        if (overheadTagTextGens_[i]->Generate(kOverheadTagLabels[i], "Yu Gothic UI", kOverheadTagFontSize, kFontWeightMedium, true, false, false)) {
            overheadTagTextWidths_[i] = static_cast<float>(overheadTagTextGens_[i]->GetWidth());
            overheadTagTextHeights_[i] = static_cast<float>(overheadTagTextGens_[i]->GetHeight());
        }
    }

    is2DInitialized_ = true;
}

DrawRouteHudScript::MapPanelLayout DrawRouteHudScript::ComputeMapPanelLayout() const {
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    MapPanelLayout layout{};
    layout.panelMinX = kMapPanelMarginLeft;
    layout.panelMinY = kRenderHeight - kMapPanelMarginBottom - kMapPanelHeight;
    layout.panelMaxX = layout.panelMinX + kMapPanelWidth;
    layout.panelMaxY = layout.panelMinY + kMapPanelHeight;

    layout.innerMinX = layout.panelMinX + kMapInnerPadding;
    layout.innerMaxX = layout.panelMaxX - kMapInnerPadding;
    layout.innerMinY = layout.panelMinY + kHeaderHeight;
    layout.summaryMaxY = layout.panelMaxY - kMapInnerPadding;
    layout.summaryMinY = layout.summaryMaxY - kThreatSummaryHeight;
    layout.innerMaxY = layout.summaryMinY - kThreatSummaryGap;
    layout.innerW = layout.innerMaxX - layout.innerMinX;
    layout.innerH = layout.innerMaxY - layout.innerMinY;
    return layout;
}

void DrawRouteHudScript::ComputeMapFocusBoundsX(
    int currentArea, float startZ, float goalZ, float innerW, float innerH,
    float& outMinX, float& outMaxX) const {
    float roadMinX = (std::numeric_limits<float>::max)();
    float roadMaxX = (std::numeric_limits<float>::lowest)();
    float detectedTileSize = kDefaultTileSizeFallback;
    bool foundWalkable = false;

    for (auto* mapRenderer : MapRendererScript::GetAllInstances()) {
        if (!mapRenderer || !mapRenderer->IsMapLoaded()) continue;
        const auto& mapGrid = mapRenderer->GetMapGrid();
        auto* mapOwner = mapRenderer->GetOwner();
        const Vector3 basePos = mapOwner ? mapOwner->GetPosition() : Vector3{ kZero, kZero, kZero };
        const float tileSize = mapGrid.tileSize;
        const float totalW = static_cast<float>(mapGrid.width) * tileSize;
        const float totalH = static_cast<float>(mapGrid.height) * tileSize;
        const float startX = basePos.x - totalW * kHalf;
        const float mapBaseZ = basePos.z - totalH * kHalf;
        if (mapBaseZ + totalH < startZ || mapBaseZ > goalZ) continue;

        detectedTileSize = tileSize;
        for (int gz = 0; gz < mapGrid.height; ++gz) {
            const float tileMinZ = mapBaseZ + static_cast<float>(gz) * tileSize;
            const float tileMaxZ = tileMinZ + tileSize;
            if (tileMaxZ < startZ || tileMinZ > goalZ) continue;
            for (int gx = 0; gx < mapGrid.width; ++gx) {
                if (mapGrid.GetTile(gx, gz) != kTileBuilding) {
                    const float tileMinX = startX + static_cast<float>(gx) * tileSize;
                    const float tileMaxX = tileMinX + tileSize;
                    roadMinX = (std::min)(roadMinX, tileMinX);
                    roadMaxX = (std::max)(roadMaxX, tileMaxX);
                    foundWalkable = true;
                }
            }
        }
    }

    if (!foundWalkable) {
        outMinX = -kMapBoundaryX;
        outMaxX = kMapBoundaryX;
        return;
    }

    // START/GOAL (X=0) および現在エリアの全スポーン円・拘束トラップ円が欠けないよう内包
    roadMinX = (std::min)(roadMinX, kZero);
    roadMaxX = (std::max)(roadMaxX, kZero);

    if (spawnMgr_) {
        for (auto* sp : spawnMgr_->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;
            const float sx = sp->GetOwner()->GetPosition().x;
            const float sr = sp->GetEffectiveRadius();
            roadMinX = (std::min)(roadMinX, sx - sr);
            roadMaxX = (std::max)(roadMaxX, sx + sr);
        }
    }
    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;
        const float tx = trap->GetOwner()->GetPosition().x;
        const float tr = trap->GetTrapRadius();
        roadMinX = (std::min)(roadMinX, tx - tr);
        roadMaxX = (std::max)(roadMaxX, tx + tr);
    }

    const float sidePad = detectedTileSize * kMapFocusSidePaddingTiles;
    float focusMinX = roadMinX - sidePad;
    float focusMaxX = roadMaxX + sidePad;

    // 縦横アスペクト比の過度な横伸びを防ぎつつ道路を約1.6倍へクローズアップ
    float areaLength = goalZ - startZ;
    if (areaLength <= kMinPositive) areaLength = kDefaultAreaLength;
    const float pxPerMeterZ = (innerH > kMinPositive) ? (innerH / areaLength) : kOne;
    const float minAspectSpanX = (pxPerMeterZ > kMinPositive)
        ? (innerW / (pxPerMeterZ * kMaxMapAspectStretchX))
        : kMinMapFocusSpanX;
    const float targetMinSpan = (std::max)(kMinMapFocusSpanX, minAspectSpanX);

    float currentSpan = focusMaxX - focusMinX;
    if (currentSpan < targetMinSpan) {
        const float centerX = (focusMinX + focusMaxX) * kHalf;
        focusMinX = centerX - targetMinSpan * kHalf;
        focusMaxX = centerX + targetMinSpan * kHalf;
    }

    // 全体コース境界 [-kMapBoundaryX, +kMapBoundaryX] 内へ安全クランプ
    if (focusMinX < -kMapBoundaryX) {
        const float shift = -kMapBoundaryX - focusMinX;
        focusMinX = -kMapBoundaryX;
        focusMaxX = (std::min)(kMapBoundaryX, focusMaxX + shift);
    }
    if (focusMaxX > kMapBoundaryX) {
        const float shift = focusMaxX - kMapBoundaryX;
        focusMaxX = kMapBoundaryX;
        focusMinX = (std::max)(-kMapBoundaryX, focusMinX - shift);
    }

    if (focusMaxX - focusMinX <= kMinPositive) {
        outMinX = -kMapBoundaryX;
        outMaxX = kMapBoundaryX;
    } else {
        outMinX = focusMinX;
        outMaxX = focusMaxX;
    }
}

DrawRouteHudScript::GimmickIconKind DrawRouteHudScript::ClassifySpawnIconKind(const EnemySpawnPointScript* sp) {
    if (!sp) return GimmickIconKind::Normal;
    const std::string& pName = sp->GetPrefabName();
    if (sp->IsBoss() || pName.find("Boss") != std::string::npos) {
        return GimmickIconKind::Boss;
    }
    if (pName.find("Heavy") != std::string::npos || pName.find("Tank") != std::string::npos) {
        return GimmickIconKind::Heavy;
    }
    if (pName.find("Bomber") != std::string::npos || pName.find("Bomb") != std::string::npos) {
        return GimmickIconKind::Bomber;
    }
    if (pName.find("Fast") != std::string::npos || pName.find("Rush") != std::string::npos) {
        return GimmickIconKind::Fast;
    }
    if (pName.find("Shoot") != std::string::npos || pName.find("Range") != std::string::npos) {
        return GimmickIconKind::Shooter;
    }
    return GimmickIconKind::Normal;
}

Circle2DObject* DrawRouteHudScript::AcquireIconCircle() {
    while (iconCirclePool_.size() <= iconCircleCursor_) {
        auto obj = std::make_unique<Circle2DObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        iconCirclePool_.push_back(std::move(obj));
    }
    return iconCirclePool_[iconCircleCursor_++].get();
}

Ring2DObject* DrawRouteHudScript::AcquireIconRing() {
    while (iconRingPool_.size() <= iconRingCursor_) {
        auto obj = std::make_unique<Ring2DObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        iconRingPool_.push_back(std::move(obj));
    }
    return iconRingPool_[iconRingCursor_++].get();
}

Line2DObject* DrawRouteHudScript::AcquireIconLine() {
    while (iconLinePool_.size() <= iconLineCursor_) {
        auto obj = std::make_unique<Line2DObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        iconLinePool_.push_back(std::move(obj));
    }
    return iconLinePool_[iconLineCursor_++].get();
}

SpriteObject* DrawRouteHudScript::AcquireOverheadTagBg() {
    while (overheadTagBgPool_.size() <= overheadTagBgCursor_) {
        auto obj = std::make_unique<SpriteObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        overheadTagBgPool_.push_back(std::move(obj));
    }
    return overheadTagBgPool_[overheadTagBgCursor_++].get();
}

TextObject2D* DrawRouteHudScript::AcquireOverheadTagTextObj() {
    while (overheadTagTextObjPool_.size() <= overheadTagTextObjCursor_) {
        auto obj = std::make_unique<TextObject2D>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        overheadTagTextObjPool_.push_back(std::move(obj));
    }
    return overheadTagTextObjPool_[overheadTagTextObjCursor_++].get();
}

void DrawRouteHudScript::DrawPooledLine(const Vector2& a, const Vector2& b, float thickness, const Vector4& color) {
    auto* ln = AcquireIconLine();
    ln->SetPoints(a, b);
    ln->SetThickness(thickness);
    ln->GetMaterialData()->color = color;
    ln->Update();
    ln->Draw("white", true);
}

void DrawRouteHudScript::DrawPooledDot(const Vector2& center, float radius, const Vector4& color) {
    auto* dot = AcquireIconCircle();
    dot->SetRadius(radius);
    dot->GetMaterialData()->color = color;
    dot->SetPosition({ center.x - radius, center.y - radius, kZero });
    dot->Update();
    dot->Draw("white", true);
}

void DrawRouteHudScript::DrawPooledDiamond(const Vector2& center, float halfSize, float thickness, const Vector4& color) {
    const Vector2 pts[kDiamondEdgeCount] = {
        { center.x, center.y - halfSize },
        { center.x + halfSize, center.y },
        { center.x, center.y + halfSize },
        { center.x - halfSize, center.y }
    };
    for (int k = 0; k < kDiamondEdgeCount; ++k) {
        DrawPooledLine(pts[k], pts[(k + 1) % kDiamondEdgeCount], thickness, color);
    }
}

void DrawRouteHudScript::DrawGimmickSymbol(
    GimmickIconKind kind, const Vector2& center, float circleRadius, float markRadius,
    float lineThickness, float dotRadius, bool goalConnected,
    float alphaScale, bool isRouteTriggered, bool isHovered) {
    GimmickIconPalette pal = kPaletteNormal;
    switch (kind) {
    case GimmickIconKind::Normal:  pal = kPaletteNormal;  break;
    case GimmickIconKind::Fast:    pal = kPaletteFast;    break;
    case GimmickIconKind::Shooter: pal = kPaletteShooter; break;
    case GimmickIconKind::Bomber:  pal = kPaletteBomber;  break;
    case GimmickIconKind::Heavy:   pal = kPaletteHeavy;   break;
    case GimmickIconKind::Boss:    pal = kPaletteBoss;    break;
    case GimmickIconKind::Trap:    pal = kPaletteTrap;    break;
    case GimmickIconKind::Start:   pal = { kDxStartColor, kDxStartColor }; break;
    case GimmickIconKind::Goal: {
        const Vector4 gCol = goalConnected ? kDxGoalConnectedColor : kDxGoalColor;
        pal = { gCol, gCol };
        break;
    }
    case GimmickIconKind::Building:
        return;
    }

    const Vector4 markCol = { pal.mark.x, pal.mark.y, pal.mark.z, pal.mark.w * alphaScale };

    // 1. 敵種・トラップ共通の塗りつぶし円＆外周リング＆発動/ホバーハイライト枠
    const bool hasOuterZoneCircle = (kind != GimmickIconKind::Start && kind != GimmickIconKind::Goal);
    if (hasOuterZoneCircle && circleRadius > kZero) {
        const float fillAlpha = (isHovered ? kIconFillAlphaHovered
                                           : (isRouteTriggered ? kIconFillAlphaTriggered : kIconFillAlphaNormal)) * alphaScale;
        const float ringAlpha = (isHovered ? kIconRingAlphaHovered
                                           : (isRouteTriggered ? kIconRingAlphaTriggered : kIconRingAlphaNormal)) * alphaScale;

        auto* fillCircle = AcquireIconCircle();
        fillCircle->SetRadius(circleRadius);
        fillCircle->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, fillAlpha };
        fillCircle->SetPosition({ center.x - circleRadius, center.y - circleRadius, kZero });
        fillCircle->Update();
        fillCircle->Draw("white", true);

        auto* outerRing = AcquireIconRing();
        outerRing->SetRadii(circleRadius, (std::max)(kMinInnerRadius, circleRadius - kMapRingThickness));
        outerRing->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, ringAlpha };
        outerRing->SetPosition({ center.x - circleRadius, center.y - circleRadius, kZero });
        outerRing->Update();
        outerRing->Draw("white", true);

        if (isRouteTriggered || isHovered) {
            const float hlOuterR = circleRadius + (isHovered ? kHoveredRingOffset : kTriggeredRingOffset);
            const float hlThick = isHovered ? kHoveredRingThickness : kTriggeredRingThickness;
            const float hlAlpha = isHovered ? kOne : kTriggeredRingAlpha;
            auto* hlRing = AcquireIconRing();
            hlRing->SetRadii(hlOuterR, (std::max)(kMinInnerRadius, hlOuterR - hlThick));
            hlRing->GetMaterialData()->color = { kSolidWhite.x, kSolidWhite.y, kSolidWhite.z, hlAlpha };
            hlRing->SetPosition({ center.x - hlOuterR, center.y - hlOuterR, kZero });
            hlRing->Update();
            hlRing->Draw("white", true);
        }

        if (isHovered) {
            const float pulseProgress = std::fmod(pulseAnimTimer_ * kGoalPulseSpeed, kOne);
            const float haloR = circleRadius + kHoveredRingOffset + pulseProgress * kHoverHaloSpread;
            const float haloAlpha = (kOne - pulseProgress) * kHoverHaloMaxAlpha;
            auto* haloRing = AcquireIconRing();
            haloRing->SetRadii(haloR, (std::max)(kMinInnerRadius, haloR - kHoverHaloThickness));
            haloRing->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, haloAlpha };
            haloRing->SetPosition({ center.x - haloR, center.y - haloR, kZero });
            haloRing->Update();
            haloRing->Draw("white", true);
        }
    }

    // 2. 種別ごとの固有幾何学シンボル（ミニマップと凡例で完全同一形状・同一ハイライト色）
    switch (kind) {
    case GimmickIconKind::Normal:
        DrawPooledDot(center, dotRadius, markCol);
        break;

    case GimmickIconKind::Fast: {
        const Vector2 top = { center.x, center.y - markRadius * kChevronTopRatio };
        const Vector2 left = { center.x - markRadius * kChevronHalfWidthRatio, center.y + markRadius * kChevronBottomRatio };
        const Vector2 right = { center.x + markRadius * kChevronHalfWidthRatio, center.y + markRadius * kChevronBottomRatio };
        DrawPooledLine(top, left, lineThickness, markCol);
        DrawPooledLine(top, right, lineThickness, markCol);
        break;
    }

    case GimmickIconKind::Shooter:
        DrawPooledLine({ center.x - markRadius, center.y }, { center.x + markRadius, center.y }, lineThickness, markCol);
        DrawPooledLine({ center.x, center.y - markRadius }, { center.x, center.y + markRadius }, lineThickness, markCol);
        break;

    case GimmickIconKind::Bomber: {
        const float diag = markRadius * kDiagMarkRatio;
        DrawPooledLine({ center.x - markRadius, center.y }, { center.x + markRadius, center.y }, lineThickness, markCol);
        DrawPooledLine({ center.x, center.y - markRadius }, { center.x, center.y + markRadius }, lineThickness, markCol);
        DrawPooledLine({ center.x - diag, center.y - diag }, { center.x + diag, center.y + diag }, lineThickness, markCol);
        DrawPooledLine({ center.x - diag, center.y + diag }, { center.x + diag, center.y - diag }, lineThickness, markCol);
        break;
    }

    case GimmickIconKind::Heavy:
        DrawPooledDiamond(center, markRadius, lineThickness, markCol);
        DrawPooledDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;

    case GimmickIconKind::Boss:
        DrawPooledDiamond(center, markRadius, lineThickness, markCol);
        DrawPooledDiamond(center, markRadius * kInnerDiamondRatio, lineThickness, markCol);
        DrawPooledDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;

    case GimmickIconKind::Trap: {
        const float innerR = circleRadius * kMapTrapInnerRingRatio;
        if (innerR > kMinTrapInnerRingDrawRadius) {
            auto* innerRing = AcquireIconRing();
            innerRing->SetRadii(innerR, (std::max)(kMinInnerRadius, innerR - kMapInnerRingThickness));
            innerRing->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, kIconInnerRingAlpha * alphaScale };
            innerRing->SetPosition({ center.x - innerR, center.y - innerR, kZero });
            innerRing->Update();
            innerRing->Draw("white", true);
        }
        const float diag = markRadius * kDiagMarkRatio;
        DrawPooledLine({ center.x - diag, center.y - diag }, { center.x + diag, center.y + diag }, lineThickness, markCol);
        DrawPooledLine({ center.x - diag, center.y + diag }, { center.x + diag, center.y - diag }, lineThickness, markCol);
        break;
    }

    case GimmickIconKind::Start: {
        const Vector2 sTop = { center.x, center.y - markRadius };
        const Vector2 sLeft = { center.x - markRadius * kStartTriHalfWRatio, center.y + markRadius * kStartTriBotRatio };
        const Vector2 sRight = { center.x + markRadius * kStartTriHalfWRatio, center.y + markRadius * kStartTriBotRatio };
        DrawPooledLine(sTop, sRight, lineThickness, markCol);
        DrawPooledLine(sRight, sLeft, lineThickness, markCol);
        DrawPooledLine(sLeft, sTop, lineThickness, markCol);
        DrawPooledDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;
    }

    case GimmickIconKind::Goal:
        DrawPooledDiamond(center, markRadius, lineThickness, markCol);
        DrawPooledDiamond(center, markRadius * kInnerDiamondRatio, lineThickness, markCol);
        DrawPooledDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;

    case GimmickIconKind::Building:
        break;
    }
}

std::vector<int> DrawRouteHudScript::CollectActiveLegendSlots(int currentArea) const {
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
            switch (ClassifySpawnIconKind(sp)) {
            case GimmickIconKind::Boss:    hasBoss = true;    break;
            case GimmickIconKind::Heavy:   hasHeavy = true;   break;
            case GimmickIconKind::Bomber:  hasBomber = true;  break;
            case GimmickIconKind::Fast:    hasFast = true;    break;
            case GimmickIconKind::Shooter: hasShooter = true; break;
            default:                       hasNormal = true;  break;
            }
        }
    }

    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (trap && trap->GetTargetArea() == currentArea) {
            hasTrap = true;
            break;
        }
    }

    std::vector<int> slots;
    slots.reserve(kLegendSlotCount);
    if (hasNormal) slots.push_back(kLegendSlotNormal);
    if (hasFast) slots.push_back(kLegendSlotFast);
    if (hasShooter) slots.push_back(kLegendSlotShooter);
    if (hasBomber) slots.push_back(kLegendSlotBomber);
    if (hasHeavy) slots.push_back(kLegendSlotHeavy);
    if (hasBoss) slots.push_back(kLegendSlotBoss);
    if (hasTrap) slots.push_back(kLegendSlotTrap);
    slots.push_back(kLegendSlotStart);
    slots.push_back(kLegendSlotGoal);
    slots.push_back(kLegendSlotBuilding);
    return slots;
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

void DrawRouteHudScript::CollectProjectedOverheadTags(
    int currentArea, const std::vector<Vector3>& activeRoutePoints,
    bool hasActiveRoute, std::vector<ProjectedOverheadTag>& outTags) const {
    outTags.clear();

    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    const Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    const float hoverBobOffsetY = std::sin(pulseAnimTimer_ * kOverheadHoverBobSpeed) * kOverheadHoverBobAmpY;

    auto tryPushTag = [&](GimmickIconKind kind, const Vector3& worldPos,
                          EnemySpawnPointScript* sp, RestraintTrapScript* trap,
                          bool isTriggered, bool isHovered) {
        const int slot = static_cast<int>(kind);
        if (slot < 0 || slot >= kOverheadTagKindCount) return;

        const bool isPriorityHeight = (kind == GimmickIconKind::Heavy || kind == GimmickIconKind::Boss);
        float tagWorldY = isPriorityHeight ? kOverheadTagPriorityWorldY : kOverheadTagWorldY;
        if (isHovered) {
            tagWorldY += kOverheadTagHoverLiftY + hoverBobOffsetY;
        }

        Vector2 topScreen{};
        float topClipW = kZero;
        if (!ProjectWorldToScreen({ worldPos.x, tagWorldY, worldPos.z }, viewProj, kRenderWidth, kRenderHeight, topScreen, topClipW)) {
            return;
        }
        if (topClipW > kOverheadMaxDistW) {
            return;
        }
        if (topScreen.x < -kOverheadScreenCullMargin || topScreen.x > kRenderWidth + kOverheadScreenCullMargin ||
            topScreen.y < -kOverheadScreenCullMargin || topScreen.y > kRenderHeight + kOverheadScreenCullMargin) {
            return;
        }

        Vector2 groundScreen{};
        float groundClipW = kZero;
        const bool hasValidGround = ProjectWorldToScreen(
            { worldPos.x, kOverheadGroundAnchorY, worldPos.z }, viewProj, kRenderWidth, kRenderHeight, groundScreen, groundClipW);

        const float textW = overheadTagTextWidths_[slot];
        const float textH = overheadTagTextHeights_[slot];
        const float tagW = (std::max)(kMinOverheadTagWidth, kOverheadTagPadX * kTwo + kOverheadTagIconRadius * kTwo + kOverheadTagIconGap + textW);
        const float tagH = (std::max)(kMinOverheadTagHeight, kOverheadTagPadY * kTwo + (std::max)(textH, kOverheadTagIconRadius * kTwo));

        ProjectedOverheadTag tag{};
        tag.kind = kind;
        tag.spawnPoint = sp;
        tag.trap = trap;
        tag.groundScreenPos = groundScreen;
        tag.tagCenter = topScreen;
        tag.tagW = tagW;
        tag.tagH = tagH;
        tag.clipW = topClipW;
        tag.hasValidGroundScreen = hasValidGround;
        tag.isTriggered = isTriggered;
        tag.isHovered = isHovered;
        outTags.push_back(tag);
    };

    if (spawnMgr_) {
        for (auto* sp : spawnMgr_->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;
            const GimmickIconKind kind = ClassifySpawnIconKind(sp);
            const bool isTriggered = hasActiveRoute && DoesRouteTriggerSpawn(sp, activeRoutePoints);
            const bool isHovered = (sp == hoveredSpawnPoint_);
            tryPushTag(kind, sp->GetOwner()->GetPosition(), sp, nullptr, isTriggered, isHovered);
        }
    }

    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;
        const bool isTriggered = hasActiveRoute && DoesRouteTriggerTrap(trap, activeRoutePoints);
        const bool isHovered = (trap == hoveredTrap_);
        tryPushTag(GimmickIconKind::Trap, trap->GetOwner()->GetPosition(), nullptr, trap, isTriggered, isHovered);
    }

    // 奥から手前へソートし、ホバー中タグを必ず最前面（末尾）へ配置
    std::sort(outTags.begin(), outTags.end(), [](const ProjectedOverheadTag& a, const ProjectedOverheadTag& b) {
        if (a.isHovered != b.isHovered) {
            return !a.isHovered && b.isHovered;
        }
        return a.clipW > b.clipW;
    });
}

void DrawRouteHudScript::UpdateHoverTarget(
    int currentArea, const MapPanelLayout& layout,
    float targetMouseX, float targetMouseY, bool isMouseInsideView, bool isOverAnyUI) {
    hoveredSpawnPoint_ = nullptr;
    hoveredTrap_ = nullptr;
    if (!isMouseInsideView || !routeMgr_) {
        return;
    }

    // 1. 2Dミニマップ内ホバー判定（最優先）
    const bool isMouseInsideInnerMap = (targetMouseX >= layout.innerMinX && targetMouseX <= layout.innerMaxX &&
                                        targetMouseY >= layout.innerMinY && targetMouseY <= layout.innerMaxY);
    if (isMouseInsideInnerMap && layout.innerW > kZero && layout.innerH > kZero) {
        const float startZ = routeMgr_->GetCurrentAreaStartZ();
        const float goalZ = routeMgr_->GetCurrentAreaGoalZ();
        float areaLength = goalZ - startZ;
        if (areaLength <= kMinPositive) areaLength = kDefaultAreaLength;

        float focusMinX = -kMapBoundaryX;
        float focusMaxX = kMapBoundaryX;
        ComputeMapFocusBoundsX(currentArea, startZ, goalZ, layout.innerW, layout.innerH, focusMinX, focusMaxX);
        const float focusSpanX = (std::max)(kMinPositive, focusMaxX - focusMinX);
        const float pxPerMeterAvg = (layout.innerW / focusSpanX + layout.innerH / areaLength) * kHalf;

        auto WorldToMap2D = [&](const Vector3& worldPos) -> Vector2 {
            float normX = std::clamp((worldPos.x - focusMinX) / focusSpanX, kZero, kOne);
            float normZ = std::clamp((worldPos.z - startZ) / areaLength, kZero, kOne);
            return Vector2{ layout.innerMinX + normX * layout.innerW, layout.innerMaxY - normZ * layout.innerH };
        };

        float bestDistSq = (std::numeric_limits<float>::max)();
        if (spawnMgr_) {
            for (auto* sp : spawnMgr_->GetCachedSpawnPoints()) {
                if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;
                const Vector2 spMapPos = WorldToMap2D(sp->GetOwner()->GetPosition());
                const float radius2D = (std::max)(kMinMapCircleRadius, sp->GetEffectiveRadius() * pxPerMeterAvg);
                const float hitR = (std::max)(radius2D, kMinHoverHitRadius);
                const float dx = targetMouseX - spMapPos.x;
                const float dy = targetMouseY - spMapPos.y;
                const float distSq = dx * dx + dy * dy;
                if (distSq <= hitR * hitR && distSq < bestDistSq) {
                    bestDistSq = distSq;
                    hoveredSpawnPoint_ = sp;
                    hoveredTrap_ = nullptr;
                }
            }
        }
        for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
            if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;
            const Vector2 trapMapPos = WorldToMap2D(trap->GetOwner()->GetPosition());
            const float radius2D = (std::max)(kMinMapTrapRadius, trap->GetTrapRadius() * pxPerMeterAvg);
            const float hitR = (std::max)(radius2D, kMinHoverHitRadius);
            const float dx = targetMouseX - trapMapPos.x;
            const float dy = targetMouseY - trapMapPos.y;
            const float distSq = dx * dx + dy * dy;
            if (distSq <= hitR * hitR && distSq < bestDistSq) {
                bestDistSq = distSq;
                hoveredSpawnPoint_ = nullptr;
                hoveredTrap_ = trap;
            }
        }
        return;
    }

    // 2. 3Dプレビュー上空のIFFタグへの双方向ホバー判定（他UI上以外で反応）
    if (!isOverAnyUI) {
        const bool hasReachedGoal = routeMgr_->HasReachedGoal();
        const auto& activeRoutePoints = hasReachedGoal ? routeMgr_->GetPathPoints() : routeMgr_->GetRawPoints();
        const bool hasActiveRoute = (activeRoutePoints.size() >= 2);
        std::vector<ProjectedOverheadTag> tags;
        CollectProjectedOverheadTags(currentArea, activeRoutePoints, hasActiveRoute, tags);

        // 手前に描かれるタグから逆順チェックして最前面タグを正確にヒット
        for (auto it = tags.rbegin(); it != tags.rend(); ++it) {
            const float minX = it->tagCenter.x - it->tagW * kHalf;
            const float maxX = minX + it->tagW;
            const float minY = it->tagCenter.y - it->tagH * kHalf;
            const float maxY = minY + it->tagH;
            if (targetMouseX >= minX && targetMouseX <= maxX &&
                targetMouseY >= minY && targetMouseY <= maxY) {
                hoveredSpawnPoint_ = it->spawnPoint;
                hoveredTrap_ = it->trap;
                break;
            }
        }
    }
}

void DrawRouteHudScript::Render3DOverheadTagsDirectX(int currentArea) {
    if (!routeMgr_) return;

    const bool hasReachedGoal = routeMgr_->HasReachedGoal();
    const auto& activeRoutePoints = hasReachedGoal ? routeMgr_->GetPathPoints() : routeMgr_->GetRawPoints();
    const bool hasActiveRoute = (activeRoutePoints.size() >= 2);

    std::vector<ProjectedOverheadTag> tags;
    CollectProjectedOverheadTags(currentArea, activeRoutePoints, hasActiveRoute, tags);
    if (tags.empty()) return;

    const float hoverPulseProgress = std::fmod(pulseAnimTimer_ * kGoalPulseSpeed, kOne);

    for (const auto& tag : tags) {
        const int slot = static_cast<int>(tag.kind);
        if (slot < 0 || slot >= kOverheadTagKindCount) continue;

        GimmickIconPalette pal = kPaletteNormal;
        switch (tag.kind) {
        case GimmickIconKind::Normal:  pal = kPaletteNormal;  break;
        case GimmickIconKind::Fast:    pal = kPaletteFast;    break;
        case GimmickIconKind::Shooter: pal = kPaletteShooter; break;
        case GimmickIconKind::Bomber:  pal = kPaletteBomber;  break;
        case GimmickIconKind::Heavy:   pal = kPaletteHeavy;   break;
        case GimmickIconKind::Boss:    pal = kPaletteBoss;    break;
        case GimmickIconKind::Trap:    pal = kPaletteTrap;    break;
        default: break;
        }

        // 距離フェードおよびルート回避時の控えめ表示（ホバー中は常に最大視認性）
        float distFade = kOne;
        if (tag.clipW > kOverheadFadeStartW) {
            const float t = std::clamp((tag.clipW - kOverheadFadeStartW) / (kOverheadMaxDistW - kOverheadFadeStartW), kZero, kOne);
            distFade = kOne - t * (kOne - kOverheadFarMinAlpha);
        }
        float alphaScale = distFade;
        if (tag.isHovered) {
            alphaScale = kFullAlphaScale;
        } else if (hasActiveRoute && !tag.isTriggered) {
            alphaScale = (std::min)(alphaScale, kAvoidedAlphaScale);
        }

        const float pillX = tag.tagCenter.x - tag.tagW * kHalf;
        const float pillY = tag.tagCenter.y - tag.tagH * kHalf;
        const float pillMaxX = pillX + tag.tagW;
        const float pillMaxY = pillY + tag.tagH;

        // 1. 地面アンカーから上空タグへの垂直ガイドライン＆地面アンカードット
        if (tag.hasValidGroundScreen && tag.groundScreenPos.y > pillMaxY) {
            const Vector4 guideRgb = tag.isHovered ? kSolidWhite : pal.accent;
            const float guideAlpha = tag.isHovered
                ? kOne
                : ((tag.isTriggered ? kOverheadGuideAlphaTriggered : kOverheadGuideAlphaNormal) * alphaScale);
            const float guideThick = tag.isHovered
                ? kOverheadGuideLineThickHovered
                : (tag.isTriggered ? kOverheadGuideLineThickTriggered : kOverheadGuideLineThickNormal);
            DrawPooledLine(tag.groundScreenPos, { tag.tagCenter.x, pillMaxY }, guideThick,
                           { guideRgb.x, guideRgb.y, guideRgb.z, guideAlpha });

            const float dotR = tag.isHovered ? kOverheadGroundDotRadiusHovered : kOverheadGroundDotRadiusNormal;
            DrawPooledDot(tag.groundScreenPos, dotR, { guideRgb.x, guideRgb.y, guideRgb.z, guideAlpha });

            if (tag.isHovered) {
                const float ringR = kOverheadGroundHoverRingBase + hoverPulseProgress * kOverheadGroundHoverRingSpread;
                const float ringAlpha = (kOne - hoverPulseProgress) * kHoverHaloMaxAlpha;
                auto* groundRing = AcquireIconRing();
                groundRing->SetRadii(ringR, (std::max)(kMinInnerRadius, ringR - kOverheadGroundHoverRingThick));
                groundRing->GetMaterialData()->color = { kSolidWhite.x, kSolidWhite.y, kSolidWhite.z, ringAlpha };
                groundRing->SetPosition({ tag.groundScreenPos.x - ringR, tag.groundScreenPos.y - ringR, kZero });
                groundRing->Update();
                groundRing->Draw("white", true);
            }
        }

        // 2. コンパクト IFF タグ背景（高コントラスト濃紺ダークグラス）
        auto* bg = AcquireOverheadTagBg();
        bg->SetPosition({ pillX, pillY, kZero });
        bg->SetSize(tag.tagW, tag.tagH);
        const float bgAlpha = (tag.isHovered ? kOverheadTagHoverBgAlpha : kOverheadTagBgAlpha) * alphaScale;
        bg->GetMaterialData()->color = { kOverheadTagBgRgb.x, kOverheadTagBgRgb.y, kOverheadTagBgRgb.z, bgAlpha };
        bg->Update();
        bg->Draw("white", true);

        // 3. タグ4辺枠線（ホバー中は鮮烈ホワイト、発動予定は上辺を白強調）
        const float borderThick = tag.isHovered ? kOverheadTagBorderThickHovered : kOverheadTagBorderThickNormal;
        const Vector4 baseBorderCol = tag.isHovered
            ? kSolidWhite
            : Vector4{ pal.accent.x, pal.accent.y, pal.accent.z, alphaScale };
        const Vector4 topBorderCol = (tag.isHovered || tag.isTriggered)
            ? Vector4{ kSolidWhite.x, kSolidWhite.y, kSolidWhite.z, alphaScale }
            : baseBorderCol;
        DrawPooledLine({ pillX, pillY }, { pillMaxX, pillY }, borderThick, topBorderCol);
        DrawPooledLine({ pillX, pillMaxY }, { pillMaxX, pillMaxY }, borderThick, baseBorderCol);
        DrawPooledLine({ pillX, pillY }, { pillX, pillMaxY }, borderThick, baseBorderCol);
        DrawPooledLine({ pillMaxX, pillY }, { pillMaxX, pillMaxY }, borderThick, baseBorderCol);

        // 4. タグ内ミニ幾何学シンボル（ミニマップ＆凡例と100%共通）
        const Vector2 iconCenter = { pillX + kOverheadTagPadX + kOverheadTagIconRadius, tag.tagCenter.y };
        DrawGimmickSymbol(tag.kind, iconCenter, kOverheadTagIconRadius, kOverheadTagMarkRadius,
                          kOverheadTagMarkThickness, kOverheadTagDotRadius, false, alphaScale, false, false);

        // 5. 事前生成IFFラベル文字描画
        if (overheadTagTextGens_[slot] && overheadTagTextWidths_[slot] > kZero) {
            auto* textObj = AcquireOverheadTagTextObj();
            const float textX = iconCenter.x + kOverheadTagIconRadius + kOverheadTagIconGap;
            const float textY = tag.tagCenter.y - overheadTagTextHeights_[slot] * kHalf;
            const Vector4 textCol = tag.isHovered
                ? kSolidWhite
                : Vector4{ pal.mark.x, pal.mark.y, pal.mark.z, alphaScale };
            textObj->SetSize(overheadTagTextWidths_[slot], overheadTagTextHeights_[slot]);
            textObj->SetPosition({ textX, textY, kZero });
            textObj->SetColor(textCol);
            textObj->Update();
            textObj->Draw(overheadTagTextGens_[slot]->GetGpuHandle(), true);
        }
    }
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
        hoveredSpawnPoint_ = nullptr;
        hoveredTrap_ = nullptr;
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

    // 2D マップパネル領域（描画側と単一レイアウト関数で完全一致）
    const MapPanelLayout layout = ComputeMapPanelLayout();

    // 凡例パネル＆カメラモード切替ボタン領域（実測テキスト幅に基づく動的サイズと同期）
    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    const int activeArea = phaseCtrl ? phaseCtrl->GetCurrentArea() : 0;
    const std::vector<int> activeSlots = CollectActiveLegendSlots(activeArea);
    cachedRightPanelWidth_ = ComputeRightPanelWidth(activeSlots);
    cachedLegendPanelHeight_ = ComputeLegendPanelHeight(activeSlots.size());

    float legendMinX = kRenderWidth - kLegendMarginRight - cachedRightPanelWidth_;
    float legendMinY = layout.panelMaxY - cachedLegendPanelHeight_;
    float legendMaxX = legendMinX + cachedRightPanelWidth_;
    float legendMaxY = layout.panelMaxY;

    float camToggleMinX = legendMinX;
    float camToggleMinY = legendMinY - kCamToggleBtnGap - kCamToggleBtnHeight;
    float camToggleMaxX = camToggleMinX + cachedRightPanelWidth_;
    float camToggleMaxY = camToggleMinY + kCamToggleBtnHeight;

    const bool isFreeCamActive = (drawRouteCam_ != nullptr && drawRouteCam_->IsFreeRoam());
    const float freeHintH = ComputeFreeCamHintHeight();
    const float freeHintMinX = camToggleMinX;
    const float freeHintMinY = camToggleMinY - kCamToggleBtnGap - freeHintH;
    const float freeHintMaxX = freeHintMinX + cachedRightPanelWidth_;
    const float freeHintMaxY = freeHintMinY + freeHintH;

    // GOサイン＆下部リセットボタン領域（リセットボタンを下部中央1箇所へ集約し重複を解消）
    float goBtnMinX = (kRenderWidth - kGoButtonWidth) * kHalf;
    float goBtnMinY = kRenderHeight - kGoButtonMarginBottom - kGoButtonHeight;
    float goBtnMaxX = goBtnMinX + kGoButtonWidth;
    float goBtnMaxY = goBtnMinY + kGoButtonHeight;

    const bool hasAnyRoute = (routeMgr_->HasReachedGoal() || routeMgr_->GetRawPoints().size() >= 2);
    float resetBtnMinX = (kRenderWidth - kResetButtonWidth) * kHalf;
    float resetBtnMinY = routeMgr_->HasReachedGoal()
        ? (goBtnMinY - kResetButtonHeight - kResetBtnSpacing)
        : (kRenderHeight - kGoButtonMarginBottom - kResetButtonHeight);
    float resetBtnMaxX = resetBtnMinX + kResetButtonWidth;
    float resetBtnMaxY = resetBtnMinY + kResetButtonHeight;

    bool isMouseOver2DMapPanel = (targetMouseX >= layout.panelMinX && targetMouseX <= layout.panelMaxX &&
                                  targetMouseY >= layout.panelMinY && targetMouseY <= layout.panelMaxY);
    bool isMouseOver2DMap = (targetMouseX >= layout.innerMinX && targetMouseX <= layout.innerMaxX &&
                             targetMouseY >= layout.innerMinY && targetMouseY <= layout.innerMaxY);
    bool isMouseOverLegend = (targetMouseX >= legendMinX && targetMouseX <= legendMaxX &&
                              targetMouseY >= legendMinY && targetMouseY <= legendMaxY);
    bool isMouseOverCamToggleBtn = (targetMouseX >= camToggleMinX && targetMouseX <= camToggleMaxX &&
                                    targetMouseY >= camToggleMinY && targetMouseY <= camToggleMaxY);
    bool isMouseOverFreeCamHint = (isFreeCamActive &&
                                   targetMouseX >= freeHintMinX && targetMouseX <= freeHintMaxX &&
                                   targetMouseY >= freeHintMinY && targetMouseY <= freeHintMaxY);
    bool isMouseOverGoBtn = (routeMgr_->HasReachedGoal() &&
                             targetMouseX >= goBtnMinX && targetMouseX <= goBtnMaxX &&
                             targetMouseY >= goBtnMinY && targetMouseY <= goBtnMaxY);
    bool isMouseOverResetBtn = (hasAnyRoute &&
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

    // 3Dマップカメラの更新（カメラ行列確定後に2Dミニマップ＆3D上空IFFタグの双方向ホバー判定を実施）
    bool isOverAnyUI = (isMouseOver2DMapPanel || isMouseOverLegend || isMouseOverCamToggleBtn ||
                        isMouseOverFreeCamHint || isMouseOverGoBtn || isMouseOverResetBtn);
    if (drawRouteCam_) {
        drawRouteCam_->UpdateCamera(true, !isOverAnyUI);
    }
    UpdateHoverTarget(activeArea, layout, targetMouseX, targetMouseY, true, isOverAnyUI);

    // 常時リセット機能（Rキー、マップ上右クリック、下部RESET ROUTEボタン）
    if (input->Trigger(DIK_R) || (isRightTrigger && isMouseOver2DMapPanel) ||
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

    // ルート手書きは2Dマップ内側領域のみ受け付ける（道路自動フォーカスX範囲と100%逆変換一致）
    if (isMouseOver2DMap && layout.innerW > kZero && layout.innerH > kZero) {
        const float startZ = routeMgr_->GetCurrentAreaStartZ();
        const float goalZ = routeMgr_->GetCurrentAreaGoalZ();
        float focusMinX = -kMapBoundaryX;
        float focusMaxX = kMapBoundaryX;
        ComputeMapFocusBoundsX(activeArea, startZ, goalZ, layout.innerW, layout.innerH, focusMinX, focusMaxX);

        const float normX = std::clamp((targetMouseX - layout.innerMinX) / layout.innerW, kZero, kOne);
        const float normZ = std::clamp((layout.innerMaxY - targetMouseY) / layout.innerH, kZero, kOne);

        const float worldX = focusMinX + normX * (focusMaxX - focusMinX);
        const float worldZ = startZ + normZ * (goalZ - startZ);

        Vector3 worldPos = { worldX, kZero, worldZ };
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

    // 共通アイコン＆3D上空IFFタグ描画プールのカーソルを毎フレーム先頭へ戻す
    pulseAnimTimer_ += kGoalPulseStep;
    if (pulseAnimTimer_ > kPulseWrapLimit) {
        pulseAnimTimer_ = std::fmod(pulseAnimTimer_, kPulseWrapLimit);
    }
    iconCircleCursor_ = 0;
    iconRingCursor_ = 0;
    iconLineCursor_ = 0;
    overheadTagBgCursor_ = 0;
    overheadTagTextObjCursor_ = 0;

    // 3D上空コンパクトIFFタグを2D HUDより奥に描画（ミニマップや凡例を絶対に覆わない階層順）
    Render3DOverheadTagsDirectX(phaseCtrl->GetCurrentArea());
    Render2DMapDirectX(phaseCtrl->GetCurrentArea(), phaseCtrl->GetMaxAreas());
    RenderGuidanceDirectX();
    if (routeMgr_ && (routeMgr_->HasReachedGoal() || routeMgr_->GetRawPoints().size() >= 2)) {
        RenderGoSignDirectX(routeMgr_->HasReachedGoal());
    }
}

void DrawRouteHudScript::Render2DMapDirectX(int currentArea, int maxAreas) {
    if (!routeMgr_) return;

    Vector2 viewSize = GameViewWindow::GetGameViewSize();
    Vector2 mousePos = GameViewWindow::GetMousePosition();
    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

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

    // パネル領域の計算（UpdateInput と単一関数で完全一致）
    const MapPanelLayout layout = ComputeMapPanelLayout();
    const bool hasReachedGoal = routeMgr_->HasReachedGoal();

    // 1. パネル背景描画
    mapBgSprite_->SetPosition({ layout.panelMinX, layout.panelMinY, kZero });
    mapBgSprite_->SetSize(kMapPanelWidth, kMapPanelHeight);
    mapBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    mapBgSprite_->Update();
    mapBgSprite_->Draw("white", true);

    // 2. 内側マップ領域描画
    mapInnerSprite_->SetPosition({ layout.innerMinX, layout.innerMinY, kZero });
    mapInnerSprite_->SetSize(layout.innerW, layout.innerH);
    mapInnerSprite_->GetMaterialData()->color = kDxPanelInnerBgColor;
    mapInnerSprite_->Update();
    mapInnerSprite_->Draw("white", true);

    // 3. 外枠4辺描画
    Vector4 borderColor = hasReachedGoal ? kDxPanelConnectedBorderColor : kDxPanelBorderColor;
    float borderThickness = hasReachedGoal ? kMapBorderThickConnected : kMapBorderThickNormal;
    mapBorders_[0]->SetPoints({ layout.panelMinX, layout.panelMinY }, { layout.panelMaxX, layout.panelMinY });
    mapBorders_[1]->SetPoints({ layout.panelMinX, layout.panelMaxY }, { layout.panelMaxX, layout.panelMaxY });
    mapBorders_[2]->SetPoints({ layout.panelMinX, layout.panelMinY }, { layout.panelMinX, layout.panelMaxY });
    mapBorders_[3]->SetPoints({ layout.panelMaxX, layout.panelMinY }, { layout.panelMaxX, layout.panelMaxY });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        mapBorders_[i]->SetThickness(borderThickness);
        mapBorders_[i]->GetMaterialData()->color = borderColor;
        mapBorders_[i]->Update();
        mapBorders_[i]->Draw("white", true);
    }

    // 4. 内枠4辺描画
    mapInnerBorders_[0]->SetPoints({ layout.innerMinX, layout.innerMinY }, { layout.innerMaxX, layout.innerMinY });
    mapInnerBorders_[1]->SetPoints({ layout.innerMinX, layout.innerMaxY }, { layout.innerMaxX, layout.innerMaxY });
    mapInnerBorders_[2]->SetPoints({ layout.innerMinX, layout.innerMinY }, { layout.innerMinX, layout.innerMaxY });
    mapInnerBorders_[3]->SetPoints({ layout.innerMaxX, layout.innerMinY }, { layout.innerMaxX, layout.innerMaxY });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        mapInnerBorders_[i]->Update();
        mapInnerBorders_[i]->Draw("white", true);
    }

    // 5. 道路自動フォーカスX範囲＆座標変換ラムダ
    const float startZ = routeMgr_->GetCurrentAreaStartZ();
    const float goalZ = routeMgr_->GetCurrentAreaGoalZ();
    float areaLength = goalZ - startZ;
    if (areaLength <= kMinPositive) areaLength = kDefaultAreaLength;

    float focusMinX = -kMapBoundaryX;
    float focusMaxX = kMapBoundaryX;
    ComputeMapFocusBoundsX(currentArea, startZ, goalZ, layout.innerW, layout.innerH, focusMinX, focusMaxX);
    const float focusSpanX = (std::max)(kMinPositive, focusMaxX - focusMinX);
    const float pxPerMeterX = layout.innerW / focusSpanX;
    const float pxPerMeterZ = layout.innerH / areaLength;
    const float pxPerMeterAvg = (pxPerMeterX + pxPerMeterZ) * kHalf;

    auto WorldToMap2D = [&](const Vector3& worldPos) -> Vector2 {
        float normX = (worldPos.x - focusMinX) / focusSpanX;
        float normZ = (worldPos.z - startZ) / areaLength;
        normX = std::clamp(normX, kZero, kOne);
        normZ = std::clamp(normZ, kZero, kOne);
        return Vector2{
            layout.innerMinX + normX * layout.innerW,
            layout.innerMaxY - normZ * layout.innerH
        };
    };

    // 6. グリッド線描画 (横3本、中央縦線=ワールドX0)
    constexpr float kGridRatiosH[kHorizontalGridCount] = { 0.25f, 0.5f, 0.75f };
    for (int i = 0; i < kHorizontalGridCount && i < static_cast<int>(gridLines_.size()); ++i) {
        float gy = layout.innerMinY + layout.innerH * kGridRatiosH[i];
        gridLines_[i]->SetPoints({ layout.innerMinX, gy }, { layout.innerMaxX, gy });
        gridLines_[i]->Update();
        gridLines_[i]->Draw("white", true);
    }
    if (static_cast<int>(gridLines_.size()) >= kGridLineCount) {
        float gx = WorldToMap2D({ kZero, kZero, startZ }).x;
        gridLines_[kHorizontalGridCount]->SetPoints({ gx, layout.innerMinY }, { gx, layout.innerMaxY });
        gridLines_[kHorizontalGridCount]->Update();
        gridLines_[kHorizontalGridCount]->Draw("white", true);
    }

    // 7. ヘッダータイトル描画（文字列変化時のみテクスチャ再生成）
    char titleBuf[kTitleBufferSize];
    snprintf(titleBuf, sizeof(titleBuf), "AREA %d/%d - TACTICAL MAP", currentArea + 1, maxAreas);
    if (lastMapTitleText_ != titleBuf) {
        lastMapTitleText_ = titleBuf;
        if (mapTitleTextGen_->Generate(lastMapTitleText_, "Yu Gothic UI", kMapTitleFontSize, kFontWeightMedium, true, false, false)) {
            mapTitleTextObj_->SetSize(static_cast<float>(mapTitleTextGen_->GetWidth()), static_cast<float>(mapTitleTextGen_->GetHeight()));
        }
    }
    mapTitleTextObj_->SetPosition({ layout.panelMinX + kMapInnerPadding, layout.panelMinY + kMapTitleTopPad, kZero });
    mapTitleTextObj_->SetColor(kDxTextColor);
    mapTitleTextObj_->Update();
    mapTitleTextObj_->Draw(mapTitleTextGen_->GetGpuHandle(), true);

    // 8. ミニマップ上の市街地建物ブロック描画（道路フォーカス範囲へクリップ＆水平ランレングス結合）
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
                    if (bldgMaxX <= focusMinX || bldgMinX >= focusMaxX) {
                        continue;
                    }

                    float normMinX = std::clamp((bldgMinX - focusMinX) / focusSpanX, kZero, kOne);
                    float normMaxX = std::clamp((bldgMaxX - focusMinX) / focusSpanX, kZero, kOne);
                    float normMinZ = std::clamp((bldgMinZ - startZ) / areaLength, kZero, kOne);
                    float normMaxZ = std::clamp((bldgMaxZ - startZ) / areaLength, kZero, kOne);

                    float rectMinX = layout.innerMinX + normMinX * layout.innerW;
                    float rectMaxX = layout.innerMinX + normMaxX * layout.innerW;
                    float rectMinY = layout.innerMaxY - normMaxZ * layout.innerH;
                    float rectMaxY = layout.innerMaxY - normMinZ * layout.innerH;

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

    // 9. ホバー状態の生存検証＆ホバー詳細カード接続アンカー算出（2Dミニマップ／3D上空タグ双方向同期）
    const auto& activeRoutePoints = hasReachedGoal ? routeMgr_->GetPathPoints() : routeMgr_->GetRawPoints();
    const bool hasActiveRoute = (activeRoutePoints.size() >= 2);

    Vector2 hoveredAnchorPos = { layout.innerMaxX, (layout.innerMinY + layout.innerMaxY) * kHalf };
    bool isHoveredTargetTriggered = false;

    if (hoveredSpawnPoint_) {
        bool validSpawn = false;
        if (spawnMgr_) {
            for (auto* sp : spawnMgr_->GetCachedSpawnPoints()) {
                if (sp == hoveredSpawnPoint_ && sp->GetTargetArea() == currentArea && sp->GetOwner()) {
                    validSpawn = true;
                    hoveredAnchorPos = WorldToMap2D(sp->GetOwner()->GetPosition());
                    break;
                }
            }
        }
        if (!validSpawn) {
            hoveredSpawnPoint_ = nullptr;
        }
    }
    if (hoveredTrap_) {
        bool validTrap = false;
        for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
            if (trap == hoveredTrap_ && trap->GetTargetArea() == currentArea && trap->GetOwner()) {
                validTrap = true;
                hoveredAnchorPos = WorldToMap2D(trap->GetOwner()->GetPosition());
                break;
            }
        }
        if (!validTrap) {
            hoveredTrap_ = nullptr;
        }
    }

    // 10. ミニマップ上の敵スポーン警戒ゾーン描画（凡例と完全共通の DrawGimmickSymbol を使用）
    int triggeredEnemyTotal = 0;
    int triggeredHeavyCount = 0;
    int triggeredBomberCount = 0;
    int triggeredBossCount = 0;
    int triggeredTrapCount = 0;

    if (spawnMgr_) {
        for (auto* sp : spawnMgr_->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;

            const Vector2 spMapPos = WorldToMap2D(sp->GetOwner()->GetPosition());
            const float radius2D = (std::max)(kMinMapCircleRadius, sp->GetEffectiveRadius() * pxPerMeterAvg);
            const float markR = std::clamp(radius2D * kMapMarkRadiusRatio, kMinMapMarkRadius, kMaxMapMarkRadius);
            const GimmickIconKind kind = ClassifySpawnIconKind(sp);

            const bool isTriggered = hasActiveRoute && DoesRouteTriggerSpawn(sp, activeRoutePoints);
            const bool isHovered = (sp == hoveredSpawnPoint_);
            if (isHovered) {
                isHoveredTargetTriggered = isTriggered;
            }
            if (isTriggered) {
                triggeredEnemyTotal += sp->GetCount();
                if (kind == GimmickIconKind::Heavy) triggeredHeavyCount += sp->GetCount();
                if (kind == GimmickIconKind::Bomber) triggeredBomberCount += sp->GetCount();
                if (kind == GimmickIconKind::Boss) triggeredBossCount += sp->GetCount();
            }

            const float alphaScale = (!hasActiveRoute || isTriggered || isHovered) ? kFullAlphaScale : kAvoidedAlphaScale;
            DrawGimmickSymbol(kind, spMapPos, radius2D, markR, kMapMarkLineThickness, kMapCoreDotRadius,
                              false, alphaScale, isTriggered, isHovered);
        }
    }

    // 10-b. ミニマップ上の拘束停止円トラップ描画（共通 DrawGimmickSymbol を使用）
    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;

        const Vector2 trapMapPos = WorldToMap2D(trap->GetOwner()->GetPosition());
        const float radius2D = (std::max)(kMinMapTrapRadius, trap->GetTrapRadius() * pxPerMeterAvg);
        const float markR = std::clamp(radius2D * kMapMarkRadiusRatio, kMinMapMarkRadius, kMaxMapMarkRadius);

        const bool isTriggered = hasActiveRoute && DoesRouteTriggerTrap(trap, activeRoutePoints);
        const bool isHovered = (trap == hoveredTrap_);
        if (isHovered) {
            isHoveredTargetTriggered = isTriggered;
        }
        if (isTriggered) {
            triggeredTrapCount++;
        }

        const float alphaScale = (!hasActiveRoute || isTriggered || isHovered) ? kFullAlphaScale : kAvoidedAlphaScale;
        DrawGimmickSymbol(GimmickIconKind::Trap, trapMapPos, radius2D, markR, kMapMarkLineThickness, kMapCoreDotRadius,
                          false, alphaScale, isTriggered, isHovered);
    }

    // 11. START(白シアン矢印▲)・GOAL(白金二重ゲート◈)・到達パルスリング描画（共通シンボル）
    const Vector2 start2D = WorldToMap2D({ kZero, kZero, startZ });
    const Vector2 goal2D = WorldToMap2D({ kZero, kZero, goalZ });

    DrawGimmickSymbol(GimmickIconKind::Start, start2D, kZero, kMapStartGoalMarkRadius,
                      kMapStartGoalLineThickness, kMapCoreDotRadius, false, kFullAlphaScale, false, false);
    DrawGimmickSymbol(GimmickIconKind::Goal, goal2D, kZero, kMapStartGoalMarkRadius,
                      kMapStartGoalLineThickness, kMapCoreDotRadius, hasReachedGoal, kFullAlphaScale, false, false);

    if (hasReachedGoal) {
        float pulseProgress = std::fmod(pulseAnimTimer_ * kGoalPulseSpeed, kOne);
        float pulseRadius = kMapStartGoalMarkRadius + pulseProgress * kGoalPulseSpread;
        float pulseAlpha = (kOne - pulseProgress) * (kGoalPulseMaxAlpha / kColorByteMax);

        goalPulseRing_->SetRadii(pulseRadius, (std::max)(kMinInnerRadius, pulseRadius - kGoalPulseRingThickness));
        goalPulseRing_->GetMaterialData()->color = { kDxGoalConnectedColor.x, kDxGoalConnectedColor.y, kDxGoalConnectedColor.z, pulseAlpha };
        goalPulseRing_->SetPosition({ goal2D.x - pulseRadius, goal2D.y - pulseRadius, kZero });
        goalPulseRing_->Update();
        goalPulseRing_->Draw("white", true);
    }

    // 12. 手書きルート線の描画＆建物接触チェック
    bool hasBuildingCollision = false;
    float lineThickness = hasReachedGoal ? kCompletedLineThickness : kRouteLineThickness;
    const Vector4& safeColor = hasReachedGoal ? kDxCompletedRouteColor : kDxDrawingRouteColor;
    if (hasActiveRoute) {
        size_t segCount = activeRoutePoints.size() - 1;
        while (routeLinePool_.size() < segCount) {
            auto line = std::make_unique<Line2DObject>();
            line->Initialize();
            SceneHierarchy::GetInstance()->Unregister(line.get());
            routeLinePool_.push_back(std::move(line));
        }
        for (size_t i = 0; i < segCount; ++i) {
            Vector2 p1 = WorldToMap2D(activeRoutePoints[i]);
            Vector2 p2 = WorldToMap2D(activeRoutePoints[i + 1]);
            auto& line = routeLinePool_[i];
            line->SetPoints(p1, p2);
            line->SetThickness(lineThickness);

            Vector3 midPoint = {
                (activeRoutePoints[i].x + activeRoutePoints[i + 1].x) * kHalf,
                (activeRoutePoints[i].y + activeRoutePoints[i + 1].y) * kHalf,
                (activeRoutePoints[i].z + activeRoutePoints[i + 1].z) * kHalf
            };
            bool isMidInBuilding = MapRendererScript::IsInsideBuilding(midPoint);
            if (isMidInBuilding) {
                hasBuildingCollision = true;
            }
            line->GetMaterialData()->color = isMidInBuilding ? kDxDangerRouteColor : safeColor;

            line->Update();
            line->Draw("white", true);
        }
    }

    // 13. マップ下部 脅威サマリーバー描画（変化時のみテキスト再生成）
    {
        std::string summaryStr;
        Vector4 summaryTextCol = kDxSubTextColor;
        Vector4 summaryBorderCol = kDxPanelInnerBorderColor;

        if (!hasActiveRoute) {
            summaryStr = "ドラッグで線を描画 → 発動予定を表示";
        } else if (hasBuildingCollision) {
            summaryStr = "⚠ 建物接触あり！ 迂回ルート推奨";
            summaryTextCol = kDxWarningTextColor;
            summaryBorderCol = kDxDangerRouteColor;
        } else if (triggeredEnemyTotal == 0 && triggeredTrapCount == 0) {
            summaryStr = "発動予定: 敵×0 / 拘束×0 (戦闘回避)";
            summaryTextCol = kDxStartTextColor;
            summaryBorderCol = kDxPanelConnectedBorderColor;
        } else {
            char buf[kSummaryBufferSize];
            std::string detail;
            if (triggeredBossCount > 0) {
                detail += "★BOSS ";
            }
            if (triggeredHeavyCount > 0) {
                char hBuf[kTitleBufferSize];
                snprintf(hBuf, sizeof(hBuf), "重%d ", triggeredHeavyCount);
                detail += hBuf;
            }
            if (triggeredBomberCount > 0) {
                char bBuf[kTitleBufferSize];
                snprintf(bBuf, sizeof(bBuf), "爆%d ", triggeredBomberCount);
                detail += bBuf;
            }
            if (!detail.empty() && detail.back() == ' ') {
                detail.pop_back();
            }
            if (!detail.empty()) {
                snprintf(buf, sizeof(buf), "発動: 敵×%d (%s) / 拘束×%d",
                         triggeredEnemyTotal, detail.c_str(), triggeredTrapCount);
            } else {
                snprintf(buf, sizeof(buf), "発動予定: 敵×%d / 拘束×%d",
                         triggeredEnemyTotal, triggeredTrapCount);
            }
            summaryStr = buf;
            summaryTextCol = (triggeredTrapCount > 0 || triggeredHeavyCount > 0 || triggeredBossCount > 0)
                ? kDxDrawingRouteColor : kDxTextColor;
            summaryBorderCol = kDxPanelBorderColor;
        }

        if (lastThreatSummaryText_ != summaryStr) {
            lastThreatSummaryText_ = summaryStr;
            if (threatSummaryTextGen_->Generate(lastThreatSummaryText_, "Yu Gothic UI", kSummaryFontSize, kFontWeightMedium, true, false, false)) {
                threatSummaryTextW_ = static_cast<float>(threatSummaryTextGen_->GetWidth());
                threatSummaryTextH_ = static_cast<float>(threatSummaryTextGen_->GetHeight());
                const float maxDrawW = (std::max)(kOne, layout.innerW - kSummaryHorizontalPad);
                const float drawW = (std::min)(threatSummaryTextW_, maxDrawW);
                threatSummaryTextObj_->SetSize(drawW, threatSummaryTextH_);
            }
        }

        threatSummaryBgSprite_->SetPosition({ layout.innerMinX, layout.summaryMinY, kZero });
        threatSummaryBgSprite_->SetSize(layout.innerW, kThreatSummaryHeight);
        threatSummaryBgSprite_->GetMaterialData()->color = kDxSummaryBgColor;
        threatSummaryBgSprite_->Update();
        threatSummaryBgSprite_->Draw("white", true);

        threatSummaryBorders_[0]->SetPoints({ layout.innerMinX, layout.summaryMinY }, { layout.innerMaxX, layout.summaryMinY });
        threatSummaryBorders_[1]->SetPoints({ layout.innerMinX, layout.summaryMaxY }, { layout.innerMaxX, layout.summaryMaxY });
        threatSummaryBorders_[2]->SetPoints({ layout.innerMinX, layout.summaryMinY }, { layout.innerMinX, layout.summaryMaxY });
        threatSummaryBorders_[3]->SetPoints({ layout.innerMaxX, layout.summaryMinY }, { layout.innerMaxX, layout.summaryMaxY });
        for (int i = 0; i < kBoxBorderCount; ++i) {
            threatSummaryBorders_[i]->GetMaterialData()->color = summaryBorderCol;
            threatSummaryBorders_[i]->Update();
            threatSummaryBorders_[i]->Draw("white", true);
        }

        if (threatSummaryTextObj_ && threatSummaryTextGen_ && threatSummaryTextW_ > kZero) {
            const float drawW = (std::min)(threatSummaryTextW_, (std::max)(kOne, layout.innerW - kSummaryHorizontalPad));
            const float textX = layout.innerMinX + (layout.innerW - drawW) * kHalf;
            const float textY = layout.summaryMinY + (kThreatSummaryHeight - threatSummaryTextH_) * kHalf;
            threatSummaryTextObj_->SetPosition({ textX, textY, kZero });
            threatSummaryTextObj_->SetColor(summaryTextCol);
            threatSummaryTextObj_->Update();
            threatSummaryTextObj_->Draw(threatSummaryTextGen_->GetGpuHandle(), true);
        }
    }

    // 14. ホバー詳細情報カード（マップ右側へ展開）
    if (hoveredSpawnPoint_ || hoveredTrap_) {
        RenderHoverDetailCardDirectX(layout, hoveredAnchorPos, hasActiveRoute, isHoveredTargetTriggered);
    }

    // 15. 画面右下の現在エリア準拠ダイナミック凡例パネルおよびカメラ切替ボタンを描画
    RenderMapLegendDirectX(currentArea, layout.panelMaxY, targetMouseX, targetMouseY);
}

void DrawRouteHudScript::RenderHoverDetailCardDirectX(
    const MapPanelLayout& layout, const Vector2& anchorMapPos,
    bool hasActiveRoute, bool isTargetTriggered) {
    if (!hoverCardBgSprite_ || (!hoveredSpawnPoint_ && !hoveredTrap_)) return;

    const char* statusText = !hasActiveRoute ? "未描画" : (isTargetTriggered ? "発動予定" : "回避中");
    std::string titleStr;
    std::string statStr;
    std::string tipStr;
    Vector4 accentCol = kDxPanelBorderColor;
    char keyBuf[kCardBufferSize];
    char lineBuf[kCardBufferSize];

    if (hoveredSpawnPoint_) {
        const GimmickIconKind kind = ClassifySpawnIconKind(hoveredSpawnPoint_);
        const int count = hoveredSpawnPoint_->GetCount();
        const float radiusM = hoveredSpawnPoint_->GetEffectiveRadius();

        const char* roleName = "通常敵";
        int unitHp = EnemyHealthScript::kDefaultNormalHp;
        const char* tacticTip = "並走しながら射撃。確実な先制撃破を推奨";
        switch (kind) {
        case GimmickIconKind::Fast:
            roleName = "俊足敵";
            unitHp = EnemyHealthScript::kDefaultFastHp;
            accentCol = kPaletteFast.accent;
            tacticTip = "低HP・高速蛇行。接近される前に素早く迎撃";
            break;
        case GimmickIconKind::Shooter:
            roleName = "狙撃敵";
            unitHp = EnemyHealthScript::kDefaultShooterHp;
            accentCol = kPaletteShooter.accent;
            tacticTip = "遠距離から狙撃。壁裏でも迂回して射線を確保";
            break;
        case GimmickIconKind::Bomber:
            roleName = "爆弾敵";
            unitHp = EnemyHealthScript::kDefaultBomberHp;
            accentCol = kPaletteBomber.accent;
            tacticTip = "放物線爆弾を投擲。空中撃墜で周囲を巻き込み";
            break;
        case GimmickIconKind::Heavy:
            roleName = "重装敵";
            unitHp = EnemyHealthScript::kDefaultHeavyHp;
            accentCol = kPaletteHeavy.accent;
            tacticTip = "高HP・高火力。チャージ中の頭狙いでダウン奪取";
            break;
        case GimmickIconKind::Boss:
            roleName = "★BOSS";
            unitHp = EnemyHealthScript::kDefaultBossHp;
            accentCol = kPaletteBoss.accent;
            tacticTip = "エリア最奥のボス。弱点集中攻撃で連続阻止";
            break;
        default:
            accentCol = kPaletteNormal.accent;
            break;
        }

        snprintf(lineBuf, sizeof(lineBuf), "【%s】 %s  ×%d体",
                 roleName, hoveredSpawnPoint_->GetPrefabName().c_str(), count);
        titleStr = lineBuf;

        snprintf(lineBuf, sizeof(lineBuf), "HP: %d  /  出現半径: %.1fm  /  状態: %s",
                 unitHp, radiusM, statusText);
        statStr = lineBuf;
        tipStr = tacticTip;

        snprintf(keyBuf, sizeof(keyBuf), "SP_%d_%s_%d_%.1f_%d_%d",
                 static_cast<int>(kind), hoveredSpawnPoint_->GetPrefabName().c_str(),
                 count, radiusM, hasActiveRoute ? 1 : 0, isTargetTriggered ? 1 : 0);
    } else if (hoveredTrap_) {
        accentCol = kPaletteTrap.accent;
        const bool isRush = hoveredTrap_->IsTriggerRushOnActivate();
        const float durationSec = hoveredTrap_->GetEffectiveRestraintDurationSec();
        const int rushCount = hoveredTrap_->GetRushEnemyCount();
        const float radiusM = hoveredTrap_->GetTrapRadius();

        titleStr = isRush ? "【拘束ラッシュトラップ】" : "【拘束トラップ】";
        if (isRush) {
            snprintf(lineBuf, sizeof(lineBuf), "拘束: %.1f秒  /  ラッシュ: 敵×%d体  /  状態: %s",
                     durationSec, rushCount, statusText);
            tipStr = "侵入すると一時停止し周囲360度から敵が連続出現";
        } else {
            snprintf(lineBuf, sizeof(lineBuf), "拘束: %.1f秒  /  半径: %.1fm  /  状態: %s",
                     durationSec, radiusM, statusText);
            tipStr = "侵入すると一定時間その場へ強制停止させられる";
        }
        statStr = lineBuf;

        snprintf(keyBuf, sizeof(keyBuf), "TR_%d_%.1f_%d_%.1f_%d_%d",
                 isRush ? 1 : 0, durationSec, rushCount, radiusM,
                 hasActiveRoute ? 1 : 0, isTargetTriggered ? 1 : 0);
    }

    if (lastHoverCardKey_ != keyBuf) {
        lastHoverCardKey_ = keyBuf;
        if (hoverCardTitleGen_->Generate(titleStr, "Yu Gothic UI", kHoverCardTitleFontSize, kFontWeightMedium, true, false, false)) {
            hoverCardTitleW_ = static_cast<float>(hoverCardTitleGen_->GetWidth());
            hoverCardTitleH_ = static_cast<float>(hoverCardTitleGen_->GetHeight());
            hoverCardTitleObj_->SetSize(hoverCardTitleW_, hoverCardTitleH_);
        }
        if (hoverCardStatGen_->Generate(statStr, "Yu Gothic UI", kHoverCardStatFontSize, kFontWeightRegular, true, false, false)) {
            hoverCardStatW_ = static_cast<float>(hoverCardStatGen_->GetWidth());
            hoverCardStatH_ = static_cast<float>(hoverCardStatGen_->GetHeight());
            hoverCardStatObj_->SetSize(hoverCardStatW_, hoverCardStatH_);
        }
        if (hoverCardTipGen_->Generate(tipStr, "Yu Gothic UI", kHoverCardTipFontSize, kFontWeightRegular, true, false, false)) {
            hoverCardTipW_ = static_cast<float>(hoverCardTipGen_->GetWidth());
            hoverCardTipH_ = static_cast<float>(hoverCardTipGen_->GetHeight());
            hoverCardTipObj_->SetSize(hoverCardTipW_, hoverCardTipH_);
        }
    }

    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    const float contentMaxW = (std::max)(hoverCardTitleW_, (std::max)(hoverCardStatW_, hoverCardTipW_));
    const float cardW = (std::max)(kMinHoverCardWidth, kHoverCardAccentBarW + kHoverCardPadX * kTwo + contentMaxW);
    const float cardH = kHoverCardPadY * kTwo + hoverCardTitleH_ + hoverCardStatH_ + hoverCardTipH_ + kHoverCardLineGap * kTwo;

    // 下部中央の GO / RESET ボタン領域と絶対に重ならない安全Y範囲へクランプ
    const float bottomSafeLimitY = kRenderHeight - kGoButtonMarginBottom - kGoButtonHeight - kResetButtonHeight - kResetBtnSpacing - kHoverCardOffsetX;
    const float maxCardY = (std::max)(layout.panelMinY, (std::min)(layout.panelMaxY, bottomSafeLimitY) - cardH);
    const float cardX = layout.panelMaxX + kHoverCardOffsetX;
    const float cardY = std::clamp(anchorMapPos.y - cardH * kHalf, layout.panelMinY, maxCardY);

    // 接続コネクターライン（マップ右辺 → カード左辺）
    const float srcConnectY = std::clamp(anchorMapPos.y, layout.innerMinY, layout.innerMaxY);
    const float dstConnectY = std::clamp(anchorMapPos.y, cardY + kHoverCardConnectorPadY, cardY + cardH - kHoverCardConnectorPadY);
    hoverCardConnectorLine_->SetPoints({ layout.panelMaxX, srcConnectY }, { cardX, dstConnectY });
    hoverCardConnectorLine_->GetMaterialData()->color = accentCol;
    hoverCardConnectorLine_->Update();
    hoverCardConnectorLine_->Draw("white", true);

    // カード背景＆左アクセントバー＆外枠
    hoverCardBgSprite_->SetPosition({ cardX, cardY, kZero });
    hoverCardBgSprite_->SetSize(cardW, cardH);
    hoverCardBgSprite_->GetMaterialData()->color = kDxHoverCardBgColor;
    hoverCardBgSprite_->Update();
    hoverCardBgSprite_->Draw("white", true);

    hoverCardAccentSprite_->SetPosition({ cardX, cardY, kZero });
    hoverCardAccentSprite_->SetSize(kHoverCardAccentBarW, cardH);
    hoverCardAccentSprite_->GetMaterialData()->color = accentCol;
    hoverCardAccentSprite_->Update();
    hoverCardAccentSprite_->Draw("white", true);

    hoverCardBorders_[0]->SetPoints({ cardX, cardY }, { cardX + cardW, cardY });
    hoverCardBorders_[1]->SetPoints({ cardX, cardY + cardH }, { cardX + cardW, cardY + cardH });
    hoverCardBorders_[2]->SetPoints({ cardX, cardY }, { cardX, cardY + cardH });
    hoverCardBorders_[3]->SetPoints({ cardX + cardW, cardY }, { cardX + cardW, cardY + cardH });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        hoverCardBorders_[i]->GetMaterialData()->color = accentCol;
        hoverCardBorders_[i]->Update();
        hoverCardBorders_[i]->Draw("white", true);
    }

    // 3行テキスト描画
    const float textX = cardX + kHoverCardAccentBarW + kHoverCardPadX;
    const float line1Y = cardY + kHoverCardPadY;
    const float line2Y = line1Y + hoverCardTitleH_ + kHoverCardLineGap;
    const float line3Y = line2Y + hoverCardStatH_ + kHoverCardLineGap;

    if (hoverCardTitleObj_ && hoverCardTitleGen_ && hoverCardTitleW_ > kZero) {
        hoverCardTitleObj_->SetPosition({ textX, line1Y, kZero });
        hoverCardTitleObj_->SetColor(accentCol);
        hoverCardTitleObj_->Update();
        hoverCardTitleObj_->Draw(hoverCardTitleGen_->GetGpuHandle(), true);
    }
    if (hoverCardStatObj_ && hoverCardStatGen_ && hoverCardStatW_ > kZero) {
        hoverCardStatObj_->SetPosition({ textX, line2Y, kZero });
        hoverCardStatObj_->SetColor(isTargetTriggered ? kDxDrawingRouteColor : kDxTextColor);
        hoverCardStatObj_->Update();
        hoverCardStatObj_->Draw(hoverCardStatGen_->GetGpuHandle(), true);
    }
    if (hoverCardTipObj_ && hoverCardTipGen_ && hoverCardTipW_ > kZero) {
        hoverCardTipObj_->SetPosition({ textX, line3Y, kZero });
        hoverCardTipObj_->SetColor(kDxSubTextColor);
        hoverCardTipObj_->Update();
        hoverCardTipObj_->Draw(hoverCardTipGen_->GetGpuHandle(), true);
    }
}

void DrawRouteHudScript::RenderMapLegendDirectX(int currentArea, float mapPanelMaxY, float targetMouseX, float targetMouseY) {
    if (!legendBgSprite_) return;

    const std::vector<int> activeSlots = CollectActiveLegendSlots(currentArea);
    cachedRightPanelWidth_ = ComputeRightPanelWidth(activeSlots);
    cachedLegendPanelHeight_ = ComputeLegendPanelHeight(activeSlots.size());

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    const float panelW = cachedRightPanelWidth_;
    const float panelH = cachedLegendPanelHeight_;
    const float panelX = kRenderWidth - kLegendMarginRight - panelW;
    const float panelY = mapPanelMaxY - panelH;

    // 1. 凡例パネル背景＆枠線（高不透明度ダークグラス）
    legendBgSprite_->SetPosition({ panelX, panelY, kZero });
    legendBgSprite_->SetSize(panelW, panelH);
    legendBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
    legendBgSprite_->Update();
    legendBgSprite_->Draw("white", true);

    legendBorders_[0]->SetPoints({ panelX, panelY }, { panelX + panelW, panelY });
    legendBorders_[1]->SetPoints({ panelX, panelY + panelH }, { panelX + panelW, panelY + panelH });
    legendBorders_[2]->SetPoints({ panelX, panelY }, { panelX, panelY + panelH });
    legendBorders_[3]->SetPoints({ panelX + panelW, panelY }, { panelX + panelW, panelY + panelH });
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

    // 3. 現在エリアに登場する全敵種別＆ギミックの動的凡例行を描画（ミニマップと完全同一の DrawGimmickSymbol を共有）
    const float iconCenterX = panelX + kLegendPadding + kLegendIconRadius;
    const float textX = iconCenterX + kLegendIconRadius + kTextOffsetFromIcon;
    const bool hasReachedGoal = (routeMgr_ != nullptr && routeMgr_->HasReachedGoal());

    for (size_t row = 0; row < activeSlots.size(); ++row) {
        const int slot = activeSlots[row];
        const float rowCenterY = panelY + kLegendHeaderHeight + (static_cast<float>(row) + kHalf) * kLegendRowHeight;
        const Vector2 iconCenter = { iconCenterX, rowCenterY };

        if (slot == kLegendSlotBuilding && legendBuildingIconSprite_) {
            float boxSize = kLegendIconRadius * kTwo;
            legendBuildingIconSprite_->SetSize(boxSize, boxSize);
            legendBuildingIconSprite_->GetMaterialData()->color = kDxMapBuildingFillColor;
            legendBuildingIconSprite_->SetPosition({ iconCenterX - kLegendIconRadius, rowCenterY - kLegendIconRadius, kZero });
            legendBuildingIconSprite_->Update();
            legendBuildingIconSprite_->Draw("white", true);
        } else {
            const GimmickIconKind kind = static_cast<GimmickIconKind>(slot);
            const bool isUnboundMark = (kind == GimmickIconKind::Start || kind == GimmickIconKind::Goal);
            const float circleR = isUnboundMark ? kZero : kLegendIconRadius;
            const float markR = isUnboundMark ? kLegendMarkRadiusUnbound : kLegendMarkRadiusCircled;
            DrawGimmickSymbol(kind, iconCenter, circleR, markR, kLegendMarkLineThickness, kLegendCoreDotRadius,
                              hasReachedGoal, kFullAlphaScale, false, false);
        }

        if (legendItemTextObjs_[slot] && legendItemTextGens_[slot]) {
            float textY = rowCenterY - legendItemTextHeights_[slot] * kHalf;
            legendItemTextObjs_[slot]->SetPosition({ textX, textY, kZero });
            legendItemTextObjs_[slot]->SetColor(kDxTextColor);
            legendItemTextObjs_[slot]->Update();
            legendItemTextObjs_[slot]->Draw(legendItemTextGens_[slot]->GetGpuHandle(), true);
        }
    }

    // 4. カメラモード切替トグルボタン（パネル幅と厳密一致）
    if (camToggleBtnSprite_) {
        float btnX = panelX;
        float btnY = panelY - kCamToggleBtnGap - kCamToggleBtnHeight;
        bool isHoverBtn = (targetMouseX >= btnX && targetMouseX <= btnX + panelW &&
                           targetMouseY >= btnY && targetMouseY <= btnY + kCamToggleBtnHeight);
        bool isFree = (drawRouteCam_ != nullptr && drawRouteCam_->IsFreeRoam());

        Vector4 btnBg = isFree ? (isHoverBtn ? kCamFreeHoverBg : kCamFreeBg)
                               : (isHoverBtn ? kCamAutoHoverBg : kCamAutoBg);
        Vector4 btnBorder = isFree ? kCamFreeBorderColor : kDxPanelBorderColor;

        camToggleBtnSprite_->SetPosition({ btnX, btnY, kZero });
        camToggleBtnSprite_->SetSize(panelW, kCamToggleBtnHeight);
        camToggleBtnSprite_->GetMaterialData()->color = btnBg;
        camToggleBtnSprite_->Update();
        camToggleBtnSprite_->Draw("white", true);

        camToggleBtnBorders_[0]->SetPoints({ btnX, btnY }, { btnX + panelW, btnY });
        camToggleBtnBorders_[1]->SetPoints({ btnX, btnY + kCamToggleBtnHeight }, { btnX + panelW, btnY + kCamToggleBtnHeight });
        camToggleBtnBorders_[2]->SetPoints({ btnX, btnY }, { btnX, btnY + kCamToggleBtnHeight });
        camToggleBtnBorders_[3]->SetPoints({ btnX + panelW, btnY }, { btnX + panelW, btnY + kCamToggleBtnHeight });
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
            camToggleTextObj_->SetPosition({ btnX + (panelW - textW) * kHalf, btnY + (kCamToggleBtnHeight - textH) * kHalf, kZero });
            camToggleTextObj_->SetColor(kDxTextColor);
            camToggleTextObj_->Update();
            camToggleTextObj_->Draw(btnGen->GetGpuHandle(), true);
        }

        // 5. 自由カメラモード中のみ操作ガイドパネルを表示（実測行高さ・文字幅ではみ出しゼロ）
        if (isFree && freeCamHintBgSprite_) {
            const float hintH = ComputeFreeCamHintHeight();
            const float hintX = btnX;
            const float hintY = btnY - kCamToggleBtnGap - hintH;

            freeCamHintBgSprite_->SetPosition({ hintX, hintY, kZero });
            freeCamHintBgSprite_->SetSize(panelW, hintH);
            freeCamHintBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
            freeCamHintBgSprite_->Update();
            freeCamHintBgSprite_->Draw("white", true);

            freeCamHintBorders_[0]->SetPoints({ hintX, hintY }, { hintX + panelW, hintY });
            freeCamHintBorders_[1]->SetPoints({ hintX, hintY + hintH }, { hintX + panelW, hintY + hintH });
            freeCamHintBorders_[2]->SetPoints({ hintX, hintY }, { hintX, hintY + hintH });
            freeCamHintBorders_[3]->SetPoints({ hintX + panelW, hintY }, { hintX + panelW, hintY + hintH });
            for (int i = 0; i < kBoxBorderCount; ++i) {
                freeCamHintBorders_[i]->GetMaterialData()->color = kCamFreeBorderColor;
                freeCamHintBorders_[i]->Update();
                freeCamHintBorders_[i]->Draw("white", true);
            }

            const float line1Y = hintY + kFreeCamHintPadY;
            const float line2Y = line1Y + freeCamHintLine1H_ + kFreeCamHintLineGap;
            if (freeCamHintLine1Obj_ && freeCamHintLine1Gen_) {
                freeCamHintLine1Obj_->SetPosition({ hintX + kHintPadX, line1Y, kZero });
                freeCamHintLine1Obj_->SetColor(kDxTextColor);
                freeCamHintLine1Obj_->Update();
                freeCamHintLine1Obj_->Draw(freeCamHintLine1Gen_->GetGpuHandle(), true);
            }
            if (freeCamHintLine2Obj_ && freeCamHintLine2Gen_) {
                freeCamHintLine2Obj_->SetPosition({ hintX + kHintPadX, line2Y, kZero });
                freeCamHintLine2Obj_->SetColor(kDxSubTextColor);
                freeCamHintLine2Obj_->Update();
                freeCamHintLine2Obj_->Draw(freeCamHintLine2Gen_->GetGpuHandle(), true);
            }
        }
    }
}

void DrawRouteHudScript::RenderGoSignDirectX(bool hasReachedGoal) {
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
    float resetBtnMinY = hasReachedGoal
        ? (goBtnMinY - kResetButtonHeight - kResetBtnSpacing)
        : (kRenderHeight - kGoButtonMarginBottom - kResetButtonHeight);
    float resetBtnMaxX = resetBtnMinX + kResetButtonWidth;
    float resetBtnMaxY = resetBtnMinY + kResetButtonHeight;

    bool isHoverReset = (targetMouseX >= resetBtnMinX && targetMouseX <= resetBtnMaxX &&
                         targetMouseY >= resetBtnMinY && targetMouseY <= resetBtnMaxY);
    bool isHoverGo = (hasReachedGoal &&
                      targetMouseX >= goBtnMinX && targetMouseX <= goBtnMaxX &&
                      targetMouseY >= goBtnMinY && targetMouseY <= goBtnMaxY);

    // 1. リセットボタン描画（下部中央1箇所へ一本化）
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

    // 2. メイン GO ボタン描画（ゴール到達時のみ表示）
    if (hasReachedGoal) {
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
}

void DrawRouteHudScript::RenderGuidanceDirectX() {
    if (!guidanceBgSprite_ || !guidanceTextObj_ || !guidanceTextGen_) return;

    bool isGoal = (routeMgr_ && routeMgr_->HasReachedGoal());
    const std::string& currentPrompt = isGoal ? kGuidanceGoalPrompt : kGuidanceDrawPrompt;
    if (lastGuidanceText_ != currentPrompt) {
        lastGuidanceText_ = currentPrompt;
        guidanceTextGen_->Generate(currentPrompt, "Yu Gothic UI", kGuidanceFontSize, kFontWeightMedium, true, false, false);
        guidanceTextObj_->SetSize(static_cast<float>(guidanceTextGen_->GetWidth()), static_cast<float>(guidanceTextGen_->GetHeight()));
    }

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    const float panelW = (std::max)(kGuidancePanelWidth, static_cast<float>(guidanceTextGen_->GetWidth()) + kGuidanceHorizontalPad);
    float panelX = (kRenderWidth - panelW) * kHalf;
    float panelY = kGuidancePanelMarginTop;

    Vector4 borderColor = isGoal ? kDxPanelConnectedBorderColor : kDxGuidanceBorderColor;
    Vector4 textColor = isGoal ? kDxStartTextColor : kDxTextColor;

    guidanceBgSprite_->SetPosition({ panelX, panelY, kZero });
    guidanceBgSprite_->SetSize(panelW, kGuidancePanelHeight);
    guidanceBgSprite_->GetMaterialData()->color = kDxGuidanceBgColor;
    guidanceBgSprite_->Update();
    guidanceBgSprite_->Draw("white", true);

    guidanceBorders_[0]->SetPoints({ panelX, panelY }, { panelX + panelW, panelY });
    guidanceBorders_[1]->SetPoints({ panelX, panelY + kGuidancePanelHeight }, { panelX + panelW, panelY + kGuidancePanelHeight });
    guidanceBorders_[2]->SetPoints({ panelX, panelY }, { panelX, panelY + kGuidancePanelHeight });
    guidanceBorders_[3]->SetPoints({ panelX + panelW, panelY }, { panelX + panelW, panelY + kGuidancePanelHeight });
    for (int i = 0; i < kBoxBorderCount; ++i) {
        guidanceBorders_[i]->GetMaterialData()->color = borderColor;
        guidanceBorders_[i]->Update();
        guidanceBorders_[i]->Draw("white", true);
    }

    float textX = panelX + (panelW - guidanceTextGen_->GetWidth()) * kHalf;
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
