#include "Scripts/Director/DrawRouteMinimapView.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Component/GameObject.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kTwo = 2.0f;
    constexpr float kMinPositive = 0.001f;
    constexpr float kMinInnerRadius = 1.0f;
    constexpr float kColorByteMax = 255.0f;
    constexpr int kGridLineCount = 4;
    constexpr int kHorizontalGridCount = 3;
    constexpr int kTextAlignLeft = 0;
    constexpr int kTextAlignCenter = 1;
    constexpr size_t kTitleBufferSize = 64;
    constexpr size_t kSummaryBufferSize = 128;
    constexpr size_t kCardBufferSize = 160;

    // 2D マップパネルレイアウト定数
    constexpr float kMapPanelWidth = 324.0f;
    constexpr float kMapPanelHeight = 560.0f;
    constexpr float kMapPanelMarginLeft = 28.0f;
    constexpr float kMapPanelMarginBottom = 28.0f;
    constexpr float kMapInnerPadding = 14.0f;
    constexpr float kHeaderHeight = 34.0f;
    constexpr float kThreatSummaryHeight = 28.0f;
    constexpr float kThreatSummaryGap = 8.0f;
    constexpr float kMapBoundaryX = 50.0f;
    constexpr float kDefaultAreaLength = 120.0f;
    constexpr float kDefaultTileSizeFallback = 4.0f;
    constexpr float kMapFocusSidePaddingTiles = 1.5f;
    constexpr float kMinMapFocusSpanX = 40.0f;
    constexpr float kMaxMapAspectStretchX = 1.25f;
    constexpr float kRouteLineThickness = 2.5f;
    constexpr float kCompletedLineThickness = 3.0f;

    // 枠線・フォント・アイコン定数
    constexpr float kMapBorderThickNormal = 1.5f;
    constexpr float kMapBorderThickConnected = 2.0f;
    constexpr float kMapInnerBorderThickness = 1.0f;
    constexpr float kSummaryBorderThickness = 1.2f;
    constexpr float kHoverCardBorderThickness = 1.6f;
    constexpr float kHoverConnectorThickness = 1.6f;
    constexpr float kGridLineThickness = 1.0f;
    constexpr float kMapTitleTopPad = 9.0f;
    constexpr float kMapTitleFontSize = 12.0f;
    constexpr float kSummaryFontSize = 11.5f;
    constexpr float kSummaryHorizontalPad = 10.0f;
    constexpr float kAvoidedAlphaScale = 0.44f;
    constexpr float kFullAlphaScale = 1.00f;
    constexpr float kMinMapCircleRadius = 8.0f;
    constexpr float kMinMapTrapRadius = 8.5f;
    constexpr float kMapMarkRadiusRatio = 0.36f;
    constexpr float kMinMapMarkRadius = 4.8f;
    constexpr float kMaxMapMarkRadius = 8.5f;
    constexpr float kMapMarkLineThickness = 1.8f;
    constexpr float kMapCoreDotRadius = 3.0f;
    constexpr float kMapStartGoalMarkRadius = 9.5f;
    constexpr float kMapStartGoalLineThickness = 2.1f;
    constexpr float kGoalPulseSpeed = 2.5f;
    constexpr float kGoalPulseSpread = 10.0f;
    constexpr float kGoalPulseMaxAlpha = 220.0f;
    constexpr float kGoalPulseRingThickness = 1.5f;

    // ホバー詳細情報カード定数
    constexpr float kMinHoverHitRadius = 11.0f;
    constexpr float kHoverCardOffsetX = 14.0f;
    constexpr float kMinHoverCardWidth = 250.0f;
    constexpr float kHoverCardPadX = 14.0f;
    constexpr float kHoverCardPadY = 10.0f;
    constexpr float kHoverCardLineGap = 5.0f;
    constexpr float kHoverCardAccentBarW = 4.0f;
    constexpr float kHoverCardTitleFontSize = 13.5f;
    constexpr float kHoverCardStatFontSize = 12.0f;
    constexpr float kHoverCardTipFontSize = 11.5f;
    constexpr float kHoverCardConnectorPadY = 12.0f;
    constexpr float kGoButtonHeight = 54.0f;
    constexpr float kGoButtonMarginBottom = 30.0f;
    constexpr float kResetButtonHeight = 32.0f;
    constexpr float kResetBtnSpacing = 8.0f;

    // 配色定数
    constexpr Vector4 kPanelBgColor = { 10.0f / 255.0f, 15.0f / 255.0f, 28.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kPanelBorderColor = { 55.0f / 255.0f, 200.0f / 255.0f, 255.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kPanelConnectedBorderColor = { 65.0f / 255.0f, 245.0f / 255.0f, 175.0f / 255.0f, 255.0f / 255.0f };
    constexpr Vector4 kPanelInnerBgColor = { 6.0f / 255.0f, 10.0f / 255.0f, 19.0f / 255.0f, 245.0f / 255.0f };
    constexpr Vector4 kPanelInnerBorderColor = { 35.0f / 255.0f, 115.0f / 255.0f, 170.0f / 255.0f, 190.0f / 255.0f };
    constexpr Vector4 kSummaryBgColor = { 8.0f / 255.0f, 14.0f / 255.0f, 26.0f / 255.0f, 246.0f / 255.0f };
    constexpr Vector4 kHoverCardBgColor = { 8.0f / 255.0f, 13.0f / 255.0f, 24.0f / 255.0f, 246.0f / 255.0f };
    constexpr Vector4 kBuildingFillColor = { 58.0f / 255.0f, 76.0f / 255.0f, 106.0f / 255.0f, 240.0f / 255.0f };
    constexpr Vector4 kGridLineColor = { 45.0f / 255.0f, 82.0f / 255.0f, 115.0f / 255.0f, 130.0f / 255.0f };
    constexpr Vector4 kGoalConnectedColor = { 100.0f / 255.0f, 255.0f / 255.0f, 225.0f / 255.0f, 1.0f };
    constexpr Vector4 kDrawingRouteColor = { 255.0f / 255.0f, 195.0f / 255.0f, 50.0f / 255.0f, 1.0f };
    constexpr Vector4 kCompletedRouteColor = { 55.0f / 255.0f, 232.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDangerRouteColor = { 255.0f / 255.0f, 65.0f / 255.0f, 40.0f / 255.0f, 1.0f };
    constexpr Vector4 kWarningTextColor = { 255.0f / 255.0f, 110.0f / 255.0f, 85.0f / 255.0f, 1.0f };
    constexpr Vector4 kTextColor = { 240.0f / 255.0f, 248.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kSubTextColor = { 175.0f / 255.0f, 205.0f / 255.0f, 230.0f / 255.0f, 1.0f };
    constexpr Vector4 kStartTextColor = { 95.0f / 255.0f, 250.0f / 255.0f, 190.0f / 255.0f, 1.0f };

    // 固定4辺枠線ライン配列の共通描画ヘルパー
    void DrawBoxBorders(
        std::unique_ptr<Line2DObject> borders[DrawRouteMinimapView::kBoxBorderCount],
        float minX, float minY, float maxX, float maxY,
        const Vector4& color, float thickness = -1.0f) {
        borders[0]->SetPoints({ minX, minY }, { maxX, minY });
        borders[1]->SetPoints({ minX, maxY }, { maxX, maxY });
        borders[2]->SetPoints({ minX, minY }, { minX, maxY });
        borders[3]->SetPoints({ maxX, minY }, { maxX, maxY });
        for (int i = 0; i < DrawRouteMinimapView::kBoxBorderCount; ++i) {
            if (thickness > kZero) {
                borders[i]->SetThickness(thickness);
            }
            borders[i]->GetMaterialData()->color = color;
            borders[i]->Update();
            borders[i]->Draw("white", true);
        }
    }

    // ワールド座標 (X, Z) をミニマップ内 2D 座標へ変換
    Vector2 ProjectWorldToMap2D(
        const Vector3& worldPos, const DrawRouteMapPanelLayout& layout,
        float focusMinX, float focusSpanX, float startZ, float areaLength) {
        const float normX = std::clamp((worldPos.x - focusMinX) / focusSpanX, kZero, kOne);
        const float normZ = std::clamp((worldPos.z - startZ) / areaLength, kZero, kOne);
        return Vector2{
            layout.innerMinX + normX * layout.innerW,
            layout.innerMaxY - normZ * layout.innerH
        };
    }
}

DrawRouteMinimapView::DrawRouteMinimapView() = default;

DrawRouteMinimapView::~DrawRouteMinimapView() {
    ReleaseResources();
}

void DrawRouteMinimapView::Initialize() {
    if (isInitialized_) return;

    mapBgSprite_ = std::make_unique<SpriteObject>();
    mapBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapBgSprite_.get());
    mapBgSprite_->SetSize(kMapPanelWidth, kMapPanelHeight);
    mapBgSprite_->GetMaterialData()->color = kPanelBgColor;

    mapInnerSprite_ = std::make_unique<SpriteObject>();
    mapInnerSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapInnerSprite_.get());
    mapInnerSprite_->GetMaterialData()->color = kPanelInnerBgColor;

    for (int i = 0; i < kBoxBorderCount; ++i) {
        mapBorders_[i] = std::make_unique<Line2DObject>();
        mapBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(mapBorders_[i].get());
        mapBorders_[i]->SetThickness(kMapBorderThickConnected);
        mapBorders_[i]->GetMaterialData()->color = kPanelBorderColor;

        mapInnerBorders_[i] = std::make_unique<Line2DObject>();
        mapInnerBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(mapInnerBorders_[i].get());
        mapInnerBorders_[i]->SetThickness(kMapInnerBorderThickness);
        mapInnerBorders_[i]->GetMaterialData()->color = kPanelInnerBorderColor;

        threatSummaryBorders_[i] = std::make_unique<Line2DObject>();
        threatSummaryBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(threatSummaryBorders_[i].get());
        threatSummaryBorders_[i]->SetThickness(kSummaryBorderThickness);
        threatSummaryBorders_[i]->GetMaterialData()->color = kPanelInnerBorderColor;

        hoverCardBorders_[i] = std::make_unique<Line2DObject>();
        hoverCardBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(hoverCardBorders_[i].get());
        hoverCardBorders_[i]->SetThickness(kHoverCardBorderThickness);
        hoverCardBorders_[i]->GetMaterialData()->color = kPanelBorderColor;
    }

    gridLines_.reserve(kGridLineCount);
    for (int i = 0; i < kGridLineCount; ++i) {
        auto line = std::make_unique<Line2DObject>();
        line->Initialize();
        SceneHierarchy::GetInstance()->Unregister(line.get());
        line->SetThickness(kGridLineThickness);
        line->GetMaterialData()->color = kGridLineColor;
        gridLines_.push_back(std::move(line));
    }

    goalPulseRing_ = std::make_unique<Ring2DObject>();
    goalPulseRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(goalPulseRing_.get());
    goalPulseRing_->GetMaterialData()->color = kGoalConnectedColor;

    mapTitleTextObj_ = std::make_unique<TextObject2D>();
    mapTitleTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mapTitleTextObj_.get());
    mapTitleTextGen_ = std::make_unique<TextTextureGenerator>();

    threatSummaryBgSprite_ = std::make_unique<SpriteObject>();
    threatSummaryBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(threatSummaryBgSprite_.get());
    threatSummaryBgSprite_->GetMaterialData()->color = kSummaryBgColor;

    threatSummaryTextObj_ = std::make_unique<TextObject2D>();
    threatSummaryTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(threatSummaryTextObj_.get());
    threatSummaryTextGen_ = std::make_unique<TextTextureGenerator>();

    hoverCardBgSprite_ = std::make_unique<SpriteObject>();
    hoverCardBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(hoverCardBgSprite_.get());
    hoverCardBgSprite_->GetMaterialData()->color = kHoverCardBgColor;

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

    ResetState();
    isInitialized_ = true;
}

void DrawRouteMinimapView::ReleaseResources() {
    for (int i = 0; i < kBoxBorderCount; ++i) {
        hoverCardBorders_[i].reset();
        threatSummaryBorders_[i].reset();
        mapInnerBorders_[i].reset();
        mapBorders_[i].reset();
    }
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
    mapTitleTextGen_.reset();
    mapTitleTextObj_.reset();
    mapBuildingSprites_.clear();
    routeLinePool_.clear();
    goalPulseRing_.reset();
    gridLines_.clear();
    mapInnerSprite_.reset();
    mapBgSprite_.reset();
    isInitialized_ = false;
    ResetState();
}

void DrawRouteMinimapView::ResetState() {
    lastMapTitleText_.clear();
    lastThreatSummaryText_.clear();
    lastHoverCardKey_.clear();
    InvalidateFrameCache();
}

void DrawRouteMinimapView::InvalidateFrameCache() {
    hasFocusCache_ = false;
    cachedFocusArea_ = -1;
}

DrawRouteMapPanelLayout DrawRouteMinimapView::ComputeLayout() const {
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    DrawRouteMapPanelLayout layout{};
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

void DrawRouteMinimapView::GetFocusBoundsX(
    int currentArea, float startZ, float goalZ, const DrawRouteMapPanelLayout& layout,
    EnemySpawnManagerScript* spawnMgr, float& outMinX, float& outMaxX) {
    if (hasFocusCache_ &&
        cachedFocusArea_ == currentArea &&
        std::abs(cachedFocusStartZ_ - startZ) <= kMinPositive &&
        std::abs(cachedFocusGoalZ_ - goalZ) <= kMinPositive) {
        outMinX = cachedFocusMinX_;
        outMaxX = cachedFocusMaxX_;
        return;
    }

    ComputeFocusBoundsXInternal(currentArea, startZ, goalZ, layout.innerW, layout.innerH, spawnMgr, cachedFocusMinX_, cachedFocusMaxX_);
    hasFocusCache_ = true;
    cachedFocusArea_ = currentArea;
    cachedFocusStartZ_ = startZ;
    cachedFocusGoalZ_ = goalZ;
    outMinX = cachedFocusMinX_;
    outMaxX = cachedFocusMaxX_;
}

void DrawRouteMinimapView::ComputeFocusBoundsXInternal(
    int currentArea, float startZ, float goalZ, float innerW, float innerH,
    EnemySpawnManagerScript* spawnMgr, float& outMinX, float& outMaxX) const {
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

    if (spawnMgr) {
        for (auto* sp : spawnMgr->GetCachedSpawnPoints()) {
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

    float areaLength = goalZ - startZ;
    if (areaLength <= kMinPositive) {
        areaLength = kDefaultAreaLength;
    }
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

Vector3 DrawRouteMinimapView::ScreenToWorld(
    const DrawRouteMapPanelLayout& layout, float screenX, float screenY,
    int currentArea, float startZ, float goalZ, EnemySpawnManagerScript* spawnMgr) {
    float focusMinX = -kMapBoundaryX;
    float focusMaxX = kMapBoundaryX;
    GetFocusBoundsX(currentArea, startZ, goalZ, layout, spawnMgr, focusMinX, focusMaxX);

    const float normX = std::clamp((screenX - layout.innerMinX) / layout.innerW, kZero, kOne);
    const float normZ = std::clamp((layout.innerMaxY - screenY) / layout.innerH, kZero, kOne);
    return Vector3{
        focusMinX + normX * (focusMaxX - focusMinX),
        kZero,
        startZ + normZ * (goalZ - startZ)
    };
}

void DrawRouteMinimapView::HitTestMap(
    int currentArea, const DrawRouteMapPanelLayout& layout,
    float targetMouseX, float targetMouseY,
    const RouteManagerScript* routeMgr, EnemySpawnManagerScript* spawnMgr,
    EnemySpawnPointScript*& outSpawn, RestraintTrapScript*& outTrap) {
    outSpawn = nullptr;
    outTrap = nullptr;
    if (!routeMgr || layout.innerW <= kZero || layout.innerH <= kZero) return;

    const float startZ = routeMgr->GetCurrentAreaStartZ();
    const float goalZ = routeMgr->GetCurrentAreaGoalZ();
    float areaLength = goalZ - startZ;
    if (areaLength <= kMinPositive) {
        areaLength = kDefaultAreaLength;
    }

    float focusMinX = -kMapBoundaryX;
    float focusMaxX = kMapBoundaryX;
    GetFocusBoundsX(currentArea, startZ, goalZ, layout, spawnMgr, focusMinX, focusMaxX);
    const float focusSpanX = (std::max)(kMinPositive, focusMaxX - focusMinX);
    const float pxPerMeterAvg = (layout.innerW / focusSpanX + layout.innerH / areaLength) * kHalf;

    float bestDistSq = (std::numeric_limits<float>::max)();
    if (spawnMgr) {
        for (auto* sp : spawnMgr->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;
            const Vector2 spMapPos = ProjectWorldToMap2D(sp->GetOwner()->GetPosition(), layout, focusMinX, focusSpanX, startZ, areaLength);
            const float radius2D = (std::max)(kMinMapCircleRadius, sp->GetEffectiveRadius() * pxPerMeterAvg);
            const float hitR = (std::max)(radius2D, kMinHoverHitRadius);
            const float dx = targetMouseX - spMapPos.x;
            const float dy = targetMouseY - spMapPos.y;
            const float distSq = dx * dx + dy * dy;
            if (distSq <= hitR * hitR && distSq < bestDistSq) {
                bestDistSq = distSq;
                outSpawn = sp;
                outTrap = nullptr;
            }
        }
    }

    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;
        const Vector2 trapMapPos = ProjectWorldToMap2D(trap->GetOwner()->GetPosition(), layout, focusMinX, focusSpanX, startZ, areaLength);
        const float radius2D = (std::max)(kMinMapTrapRadius, trap->GetTrapRadius() * pxPerMeterAvg);
        const float hitR = (std::max)(radius2D, kMinHoverHitRadius);
        const float dx = targetMouseX - trapMapPos.x;
        const float dy = targetMouseY - trapMapPos.y;
        const float distSq = dx * dx + dy * dy;
        if (distSq <= hitR * hitR && distSq < bestDistSq) {
            bestDistSq = distSq;
            outSpawn = nullptr;
            outTrap = trap;
        }
    }
}

void DrawRouteMinimapView::RenderPanelAndGrid(
    const DrawRouteMapPanelLayout& layout, int currentArea, int maxAreas,
    bool hasReachedGoal, float centerGridX) {
    // 1. パネル背景＆内側マップ背景
    mapBgSprite_->SetPosition({ layout.panelMinX, layout.panelMinY, kZero });
    mapBgSprite_->SetSize(kMapPanelWidth, kMapPanelHeight);
    mapBgSprite_->GetMaterialData()->color = kPanelBgColor;
    mapBgSprite_->Update();
    mapBgSprite_->Draw("white", true);

    mapInnerSprite_->SetPosition({ layout.innerMinX, layout.innerMinY, kZero });
    mapInnerSprite_->SetSize(layout.innerW, layout.innerH);
    mapInnerSprite_->GetMaterialData()->color = kPanelInnerBgColor;
    mapInnerSprite_->Update();
    mapInnerSprite_->Draw("white", true);

    // 2. 外枠・内枠 4 辺
    const Vector4 borderColor = hasReachedGoal ? kPanelConnectedBorderColor : kPanelBorderColor;
    const float borderThickness = hasReachedGoal ? kMapBorderThickConnected : kMapBorderThickNormal;
    DrawBoxBorders(mapBorders_, layout.panelMinX, layout.panelMinY, layout.panelMaxX, layout.panelMaxY, borderColor, borderThickness);
    DrawBoxBorders(mapInnerBorders_, layout.innerMinX, layout.innerMinY, layout.innerMaxX, layout.innerMaxY, kPanelInnerBorderColor);

    // 3. グリッド線（横3本＋中央縦線）
    constexpr float kGridRatiosH[kHorizontalGridCount] = { 0.25f, 0.5f, 0.75f };
    for (int i = 0; i < kHorizontalGridCount && i < static_cast<int>(gridLines_.size()); ++i) {
        const float gy = layout.innerMinY + layout.innerH * kGridRatiosH[i];
        gridLines_[i]->SetPoints({ layout.innerMinX, gy }, { layout.innerMaxX, gy });
        gridLines_[i]->Update();
        gridLines_[i]->Draw("white", true);
    }
    if (static_cast<int>(gridLines_.size()) >= kGridLineCount) {
        gridLines_[kHorizontalGridCount]->SetPoints({ centerGridX, layout.innerMinY }, { centerGridX, layout.innerMaxY });
        gridLines_[kHorizontalGridCount]->Update();
        gridLines_[kHorizontalGridCount]->Draw("white", true);
    }

    // 4. ヘッダータイトル（変化時のみ再生成）
    char titleBuf[kTitleBufferSize];
    snprintf(titleBuf, sizeof(titleBuf), "AREA %d/%d - TACTICAL MAP", currentArea + 1, maxAreas);
    if (lastMapTitleText_ != titleBuf) {
        lastMapTitleText_ = titleBuf;
        if (mapTitleTextGen_->Generate(lastMapTitleText_, "Yu Gothic UI", kMapTitleFontSize, kTextAlignCenter, true, false, false)) {
            mapTitleTextObj_->SetSize(static_cast<float>(mapTitleTextGen_->GetWidth()), static_cast<float>(mapTitleTextGen_->GetHeight()));
        }
    }
    mapTitleTextObj_->SetPosition({ layout.panelMinX + kMapInnerPadding, layout.panelMinY + kMapTitleTopPad, kZero });
    mapTitleTextObj_->SetColor(kTextColor);
    mapTitleTextObj_->Update();
    mapTitleTextObj_->Draw(mapTitleTextGen_->GetGpuHandle(), true);
}

void DrawRouteMinimapView::RenderBuildings(
    const DrawRouteMapPanelLayout& layout, float startZ, float goalZ,
    float areaLength, float focusMinX, float focusMaxX, float focusSpanX) {
    size_t bldgSpriteIdx = 0;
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

        for (int gz = 0; gz < mapGrid.height; ++gz) {
            const float bldgMinZ = mapBaseZ + static_cast<float>(gz) * tileSize;
            const float bldgMaxZ = bldgMinZ + tileSize;
            if (bldgMaxZ < startZ || bldgMinZ > goalZ) continue;

            int gx = 0;
            while (gx < mapGrid.width) {
                if (mapGrid.GetTile(gx, gz) != kTileBuilding) {
                    ++gx;
                    continue;
                }
                const int startGx = gx;
                while (gx < mapGrid.width && mapGrid.GetTile(gx, gz) == kTileBuilding) {
                    ++gx;
                }
                const float bldgMinX = startX + static_cast<float>(startGx) * tileSize;
                const float bldgMaxX = startX + static_cast<float>(gx) * tileSize;
                if (bldgMaxX <= focusMinX || bldgMinX >= focusMaxX) continue;

                const float normMinX = std::clamp((bldgMinX - focusMinX) / focusSpanX, kZero, kOne);
                const float normMaxX = std::clamp((bldgMaxX - focusMinX) / focusSpanX, kZero, kOne);
                const float normMinZ = std::clamp((bldgMinZ - startZ) / areaLength, kZero, kOne);
                const float normMaxZ = std::clamp((bldgMaxZ - startZ) / areaLength, kZero, kOne);

                const float rectMinX = layout.innerMinX + normMinX * layout.innerW;
                const float rectMaxX = layout.innerMinX + normMaxX * layout.innerW;
                const float rectMinY = layout.innerMaxY - normMaxZ * layout.innerH;
                const float rectMaxY = layout.innerMaxY - normMinZ * layout.innerH;
                const float rectW = rectMaxX - rectMinX;
                const float rectH = rectMaxY - rectMinY;

                if (rectW > kZero && rectH > kZero) {
                    while (mapBuildingSprites_.size() <= bldgSpriteIdx) {
                        auto sp = std::make_unique<SpriteObject>();
                        sp->Initialize();
                        SceneHierarchy::GetInstance()->Unregister(sp.get());
                        mapBuildingSprites_.push_back(std::move(sp));
                    }
                    auto& bldgSprite = mapBuildingSprites_[bldgSpriteIdx++];
                    bldgSprite->SetPosition({ rectMinX, rectMinY, kZero });
                    bldgSprite->SetSize(rectW, rectH);
                    bldgSprite->GetMaterialData()->color = kBuildingFillColor;
                    bldgSprite->Update();
                    bldgSprite->Draw("white", true);
                }
            }
        }
    }
}

void DrawRouteMinimapView::RenderRouteLines(
    const DrawRouteMapPanelLayout& layout, const std::vector<Vector3>& activeRoutePoints,
    bool hasReachedGoal, float startZ, float areaLength, float focusMinX, float focusSpanX,
    bool& outHasBuildingCollision) {
    outHasBuildingCollision = false;
    if (activeRoutePoints.size() < 2) return;

    const float lineThickness = hasReachedGoal ? kCompletedLineThickness : kRouteLineThickness;
    const Vector4& safeColor = hasReachedGoal ? kCompletedRouteColor : kDrawingRouteColor;
    const size_t segCount = activeRoutePoints.size() - 1;
    while (routeLinePool_.size() < segCount) {
        auto line = std::make_unique<Line2DObject>();
        line->Initialize();
        SceneHierarchy::GetInstance()->Unregister(line.get());
        routeLinePool_.push_back(std::move(line));
    }

    for (size_t i = 0; i < segCount; ++i) {
        const Vector2 p1 = ProjectWorldToMap2D(activeRoutePoints[i], layout, focusMinX, focusSpanX, startZ, areaLength);
        const Vector2 p2 = ProjectWorldToMap2D(activeRoutePoints[i + 1], layout, focusMinX, focusSpanX, startZ, areaLength);
        auto& line = routeLinePool_[i];
        line->SetPoints(p1, p2);
        line->SetThickness(lineThickness);

        const Vector3 midPoint = {
            (activeRoutePoints[i].x + activeRoutePoints[i + 1].x) * kHalf,
            (activeRoutePoints[i].y + activeRoutePoints[i + 1].y) * kHalf,
            (activeRoutePoints[i].z + activeRoutePoints[i + 1].z) * kHalf
        };
        const bool isMidInBuilding = MapRendererScript::IsInsideBuilding(midPoint);
        if (isMidInBuilding) {
            outHasBuildingCollision = true;
        }
        line->GetMaterialData()->color = isMidInBuilding ? kDangerRouteColor : safeColor;
        line->Update();
        line->Draw("white", true);
    }
}

void DrawRouteMinimapView::RenderThreatSummary(
    const DrawRouteMapPanelLayout& layout, bool hasActiveRoute,
    bool hasBuildingCollision, const ThreatCounts& counts) {
    std::string summaryStr;
    Vector4 summaryTextCol = kSubTextColor;
    Vector4 summaryBorderCol = kPanelInnerBorderColor;

    if (!hasActiveRoute) {
        summaryStr = "ドラッグで線を描画 → 発動予定を表示";
    } else if (hasBuildingCollision) {
        summaryStr = "⚠ 建物接触あり！ 迂回ルート推奨";
        summaryTextCol = kWarningTextColor;
        summaryBorderCol = kDangerRouteColor;
    } else if (counts.enemyTotal == 0 && counts.trapCount == 0) {
        summaryStr = "発動予定: 敵×0 / 拘束×0 (戦闘回避)";
        summaryTextCol = kStartTextColor;
        summaryBorderCol = kPanelConnectedBorderColor;
    } else {
        char buf[kSummaryBufferSize];
        std::string detail;
        if (counts.bossCount > 0) {
            detail += "★BOSS ";
        }
        if (counts.heavyCount > 0) {
            char hBuf[kTitleBufferSize];
            snprintf(hBuf, sizeof(hBuf), "重%d ", counts.heavyCount);
            detail += hBuf;
        }
        if (counts.bomberCount > 0) {
            char bBuf[kTitleBufferSize];
            snprintf(bBuf, sizeof(bBuf), "爆%d ", counts.bomberCount);
            detail += bBuf;
        }
        if (!detail.empty() && detail.back() == ' ') {
            detail.pop_back();
        }
        if (!detail.empty()) {
            snprintf(buf, sizeof(buf), "発動: 敵×%d (%s) / 拘束×%d",
                     counts.enemyTotal, detail.c_str(), counts.trapCount);
        } else {
            snprintf(buf, sizeof(buf), "発動予定: 敵×%d / 拘束×%d",
                     counts.enemyTotal, counts.trapCount);
        }
        summaryStr = buf;
        summaryTextCol = (counts.trapCount > 0 || counts.heavyCount > 0 || counts.bossCount > 0)
            ? kDrawingRouteColor : kTextColor;
        summaryBorderCol = kPanelBorderColor;
    }

    if (lastThreatSummaryText_ != summaryStr) {
        lastThreatSummaryText_ = summaryStr;
        if (threatSummaryTextGen_->Generate(
                lastThreatSummaryText_, "Yu Gothic UI", kSummaryFontSize, kTextAlignCenter, true, false, false)) {
            threatSummaryTextW_ = static_cast<float>(threatSummaryTextGen_->GetWidth());
            threatSummaryTextH_ = static_cast<float>(threatSummaryTextGen_->GetHeight());
            const float maxDrawW = (std::max)(kOne, layout.innerW - kSummaryHorizontalPad);
            threatSummaryTextObj_->SetSize((std::min)(threatSummaryTextW_, maxDrawW), threatSummaryTextH_);
        }
    }

    threatSummaryBgSprite_->SetPosition({ layout.innerMinX, layout.summaryMinY, kZero });
    threatSummaryBgSprite_->SetSize(layout.innerW, kThreatSummaryHeight);
    threatSummaryBgSprite_->GetMaterialData()->color = kSummaryBgColor;
    threatSummaryBgSprite_->Update();
    threatSummaryBgSprite_->Draw("white", true);

    DrawBoxBorders(threatSummaryBorders_, layout.innerMinX, layout.summaryMinY, layout.innerMaxX, layout.summaryMaxY, summaryBorderCol);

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

void DrawRouteMinimapView::RenderHoverDetailCard(
    const DrawRouteMapPanelLayout& layout, const Vector2& anchorMapPos,
    const EnemySpawnPointScript* hoveredSpawn, const RestraintTrapScript* hoveredTrap,
    bool hasActiveRoute, bool isTargetTriggered) {
    if (!hoverCardBgSprite_ || (!hoveredSpawn && !hoveredTrap)) return;

    const char* statusText = !hasActiveRoute ? "未描画" : (isTargetTriggered ? "発動予定" : "回避中");
    std::string titleStr;
    std::string statStr;
    std::string tipStr;
    Vector4 accentCol = kPanelBorderColor;
    char keyBuf[kCardBufferSize];
    char lineBuf[kCardBufferSize];

    if (hoveredSpawn) {
        const DrawRouteGimmickKind kind = DrawRouteSymbolRenderer::ClassifySpawnIconKind(hoveredSpawn);
        const int count = hoveredSpawn->GetCount();
        const float radiusM = hoveredSpawn->GetEffectiveRadius();

        const char* roleName = "通常敵";
        int unitHp = EnemyHealthScript::kDefaultNormalHp;
        const char* tacticTip = "並走しながら射撃。確実な先制撃破を推奨";
        switch (kind) {
        case DrawRouteGimmickKind::Fast:
            roleName = "俊足敵";
            unitHp = EnemyHealthScript::kDefaultFastHp;
            tacticTip = "低HP・高速蛇行。接近される前に素早く迎撃";
            break;
        case DrawRouteGimmickKind::Shooter:
            roleName = "狙撃敵";
            unitHp = EnemyHealthScript::kDefaultShooterHp;
            tacticTip = "遠距離から狙撃。壁裏でも迂回して射線を確保";
            break;
        case DrawRouteGimmickKind::Bomber:
            roleName = "爆弾敵";
            unitHp = EnemyHealthScript::kDefaultBomberHp;
            tacticTip = "放物線爆弾を投擲。空中撃墜で周囲を巻き込み";
            break;
        case DrawRouteGimmickKind::Heavy:
            roleName = "重装敵";
            unitHp = EnemyHealthScript::kDefaultHeavyHp;
            tacticTip = "高HP・高火力。チャージ中の頭狙いでダウン奪取";
            break;
        case DrawRouteGimmickKind::Boss:
            roleName = "★BOSS";
            unitHp = EnemyHealthScript::kDefaultBossHp;
            tacticTip = "エリア最奥のボス。弱点集中攻撃で連続阻止";
            break;
        default:
            break;
        }
        accentCol = DrawRouteSymbolRenderer::GetPalette(kind).accent;

        snprintf(lineBuf, sizeof(lineBuf), "【%s】 %s  ×%d体",
                 roleName, hoveredSpawn->GetPrefabName().c_str(), count);
        titleStr = lineBuf;
        snprintf(lineBuf, sizeof(lineBuf), "HP: %d  /  出現半径: %.1fm  /  状態: %s",
                 unitHp, radiusM, statusText);
        statStr = lineBuf;
        tipStr = tacticTip;

        snprintf(keyBuf, sizeof(keyBuf), "SP_%d_%s_%d_%.1f_%d_%d",
                 static_cast<int>(kind), hoveredSpawn->GetPrefabName().c_str(),
                 count, radiusM, hasActiveRoute ? 1 : 0, isTargetTriggered ? 1 : 0);
    } else if (hoveredTrap) {
        accentCol = DrawRouteSymbolRenderer::GetPalette(DrawRouteGimmickKind::Trap).accent;
        const bool isRush = hoveredTrap->IsTriggerRushOnActivate();
        const float durationSec = hoveredTrap->GetEffectiveRestraintDurationSec();
        const int rushCount = hoveredTrap->GetRushEnemyCount();
        const float radiusM = hoveredTrap->GetTrapRadius();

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
        if (hoverCardTitleGen_->Generate(titleStr, "Yu Gothic UI", kHoverCardTitleFontSize, kTextAlignCenter, true, false, false)) {
            hoverCardTitleW_ = static_cast<float>(hoverCardTitleGen_->GetWidth());
            hoverCardTitleH_ = static_cast<float>(hoverCardTitleGen_->GetHeight());
            hoverCardTitleObj_->SetSize(hoverCardTitleW_, hoverCardTitleH_);
        }
        if (hoverCardStatGen_->Generate(statStr, "Yu Gothic UI", kHoverCardStatFontSize, kTextAlignLeft, true, false, false)) {
            hoverCardStatW_ = static_cast<float>(hoverCardStatGen_->GetWidth());
            hoverCardStatH_ = static_cast<float>(hoverCardStatGen_->GetHeight());
            hoverCardStatObj_->SetSize(hoverCardStatW_, hoverCardStatH_);
        }
        if (hoverCardTipGen_->Generate(tipStr, "Yu Gothic UI", kHoverCardTipFontSize, kTextAlignLeft, true, false, false)) {
            hoverCardTipW_ = static_cast<float>(hoverCardTipGen_->GetWidth());
            hoverCardTipH_ = static_cast<float>(hoverCardTipGen_->GetHeight());
            hoverCardTipObj_->SetSize(hoverCardTipW_, hoverCardTipH_);
        }
    }

    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    const float contentMaxW = (std::max)(hoverCardTitleW_, (std::max)(hoverCardStatW_, hoverCardTipW_));
    const float cardW = (std::max)(kMinHoverCardWidth, kHoverCardAccentBarW + kHoverCardPadX * kTwo + contentMaxW);
    const float cardH = kHoverCardPadY * kTwo + hoverCardTitleH_ + hoverCardStatH_ + hoverCardTipH_ + kHoverCardLineGap * kTwo;

    // 下部中央の GO / RESET ボタン領域と重ならない安全 Y 範囲へクランプ
    const float bottomSafeLimitY = kRenderHeight - kGoButtonMarginBottom - kGoButtonHeight -
                                   kResetButtonHeight - kResetBtnSpacing - kHoverCardOffsetX;
    const float maxCardY = (std::max)(layout.panelMinY, (std::min)(layout.panelMaxY, bottomSafeLimitY) - cardH);
    const float cardX = layout.panelMaxX + kHoverCardOffsetX;
    const float cardY = std::clamp(anchorMapPos.y - cardH * kHalf, layout.panelMinY, maxCardY);

    const float srcConnectY = std::clamp(anchorMapPos.y, layout.innerMinY, layout.innerMaxY);
    const float dstConnectY = std::clamp(anchorMapPos.y, cardY + kHoverCardConnectorPadY, cardY + cardH - kHoverCardConnectorPadY);
    hoverCardConnectorLine_->SetPoints({ layout.panelMaxX, srcConnectY }, { cardX, dstConnectY });
    hoverCardConnectorLine_->GetMaterialData()->color = accentCol;
    hoverCardConnectorLine_->Update();
    hoverCardConnectorLine_->Draw("white", true);

    hoverCardBgSprite_->SetPosition({ cardX, cardY, kZero });
    hoverCardBgSprite_->SetSize(cardW, cardH);
    hoverCardBgSprite_->GetMaterialData()->color = kHoverCardBgColor;
    hoverCardBgSprite_->Update();
    hoverCardBgSprite_->Draw("white", true);

    hoverCardAccentSprite_->SetPosition({ cardX, cardY, kZero });
    hoverCardAccentSprite_->SetSize(kHoverCardAccentBarW, cardH);
    hoverCardAccentSprite_->GetMaterialData()->color = accentCol;
    hoverCardAccentSprite_->Update();
    hoverCardAccentSprite_->Draw("white", true);

    DrawBoxBorders(hoverCardBorders_, cardX, cardY, cardX + cardW, cardY + cardH, accentCol);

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
        hoverCardStatObj_->SetColor(isTargetTriggered ? kDrawingRouteColor : kTextColor);
        hoverCardStatObj_->Update();
        hoverCardStatObj_->Draw(hoverCardStatGen_->GetGpuHandle(), true);
    }
    if (hoverCardTipObj_ && hoverCardTipGen_ && hoverCardTipW_ > kZero) {
        hoverCardTipObj_->SetPosition({ textX, line3Y, kZero });
        hoverCardTipObj_->SetColor(kSubTextColor);
        hoverCardTipObj_->Update();
        hoverCardTipObj_->Draw(hoverCardTipGen_->GetGpuHandle(), true);
    }
}

void DrawRouteMinimapView::Render(
    DrawRouteSymbolRenderer& symbolRenderer,
    int currentArea, int maxAreas,
    const RouteManagerScript* routeMgr,
    EnemySpawnManagerScript* spawnMgr,
    EnemySpawnPointScript*& hoveredSpawnPoint,
    RestraintTrapScript*& hoveredTrap,
    float pulseAnimTimer) {
    if (!routeMgr || !isInitialized_) return;

    const DrawRouteMapPanelLayout layout = ComputeLayout();
    const bool hasReachedGoal = routeMgr->HasReachedGoal();
    const float startZ = routeMgr->GetCurrentAreaStartZ();
    const float goalZ = routeMgr->GetCurrentAreaGoalZ();
    float areaLength = goalZ - startZ;
    if (areaLength <= kMinPositive) {
        areaLength = kDefaultAreaLength;
    }

    float focusMinX = -kMapBoundaryX;
    float focusMaxX = kMapBoundaryX;
    GetFocusBoundsX(currentArea, startZ, goalZ, layout, spawnMgr, focusMinX, focusMaxX);
    const float focusSpanX = (std::max)(kMinPositive, focusMaxX - focusMinX);
    const float pxPerMeterAvg = (layout.innerW / focusSpanX + layout.innerH / areaLength) * kHalf;

    // 1. パネル背景・枠線・グリッド線・エリアヘッダー
    const float centerGridX = ProjectWorldToMap2D({ kZero, kZero, startZ }, layout, focusMinX, focusSpanX, startZ, areaLength).x;
    RenderPanelAndGrid(layout, currentArea, maxAreas, hasReachedGoal, centerGridX);

    // 2. 市街地建物ブロック描画
    RenderBuildings(layout, startZ, goalZ, areaLength, focusMinX, focusMaxX, focusSpanX);

    // 3. ホバー対象の生存検証＆カード接続アンカー算出
    const auto& activeRoutePoints = hasReachedGoal ? routeMgr->GetPathPoints() : routeMgr->GetRawPoints();
    const bool hasActiveRoute = (activeRoutePoints.size() >= 2);
    Vector2 hoveredAnchorPos = { layout.innerMaxX, (layout.innerMinY + layout.innerMaxY) * kHalf };
    bool isHoveredTargetTriggered = false;

    if (hoveredSpawnPoint) {
        bool validSpawn = false;
        if (spawnMgr) {
            for (auto* sp : spawnMgr->GetCachedSpawnPoints()) {
                if (sp == hoveredSpawnPoint && sp->GetTargetArea() == currentArea && sp->GetOwner()) {
                    validSpawn = true;
                    hoveredAnchorPos = ProjectWorldToMap2D(
                        sp->GetOwner()->GetPosition(), layout, focusMinX, focusSpanX, startZ, areaLength);
                    break;
                }
            }
        }
        if (!validSpawn) {
            hoveredSpawnPoint = nullptr;
        }
    }
    if (hoveredTrap) {
        bool validTrap = false;
        for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
            if (trap == hoveredTrap && trap->GetTargetArea() == currentArea && trap->GetOwner()) {
                validTrap = true;
                hoveredAnchorPos = ProjectWorldToMap2D(trap->GetOwner()->GetPosition(), layout, focusMinX, focusSpanX, startZ, areaLength);
                break;
            }
        }
        if (!validTrap) {
            hoveredTrap = nullptr;
        }
    }

    // 4. 敵スポーン警戒ゾーン＆拘束トラップ描画＋発動予定数集計
    ThreatCounts counts{};
    if (spawnMgr) {
        for (auto* sp : spawnMgr->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;

            const Vector2 spMapPos = ProjectWorldToMap2D(sp->GetOwner()->GetPosition(), layout, focusMinX, focusSpanX, startZ, areaLength);
            const float radius2D = (std::max)(kMinMapCircleRadius, sp->GetEffectiveRadius() * pxPerMeterAvg);
            const float markR = std::clamp(radius2D * kMapMarkRadiusRatio, kMinMapMarkRadius, kMaxMapMarkRadius);
            const DrawRouteGimmickKind kind = DrawRouteSymbolRenderer::ClassifySpawnIconKind(sp);
            const bool isTriggered = hasActiveRoute && DrawRouteSymbolRenderer::DoesRouteTriggerSpawn(sp, activeRoutePoints);
            const bool isHovered = (sp == hoveredSpawnPoint);

            if (isHovered) {
                isHoveredTargetTriggered = isTriggered;
            }
            if (isTriggered) {
                counts.enemyTotal += sp->GetCount();
                if (kind == DrawRouteGimmickKind::Heavy) {
                    counts.heavyCount += sp->GetCount();
                }
                if (kind == DrawRouteGimmickKind::Bomber) {
                    counts.bomberCount += sp->GetCount();
                }
                if (kind == DrawRouteGimmickKind::Boss) {
                    counts.bossCount += sp->GetCount();
                }
            }

            const float alphaScale = (!hasActiveRoute || isTriggered || isHovered) ? kFullAlphaScale : kAvoidedAlphaScale;
            symbolRenderer.DrawGimmickSymbol(
                kind, spMapPos, radius2D, markR, kMapMarkLineThickness, kMapCoreDotRadius,
                false, alphaScale, isTriggered, isHovered, pulseAnimTimer);
        }
    }

    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;

        const Vector2 trapMapPos = ProjectWorldToMap2D(trap->GetOwner()->GetPosition(), layout, focusMinX, focusSpanX, startZ, areaLength);
        const float radius2D = (std::max)(kMinMapTrapRadius, trap->GetTrapRadius() * pxPerMeterAvg);
        const float markR = std::clamp(radius2D * kMapMarkRadiusRatio, kMinMapMarkRadius, kMaxMapMarkRadius);
        const bool isTriggered = hasActiveRoute && DrawRouteSymbolRenderer::DoesRouteTriggerTrap(trap, activeRoutePoints);
        const bool isHovered = (trap == hoveredTrap);

        if (isHovered) {
            isHoveredTargetTriggered = isTriggered;
        }
        if (isTriggered) {
            counts.trapCount++;
        }

        const float alphaScale = (!hasActiveRoute || isTriggered || isHovered) ? kFullAlphaScale : kAvoidedAlphaScale;
        symbolRenderer.DrawGimmickSymbol(
            DrawRouteGimmickKind::Trap, trapMapPos, radius2D, markR, kMapMarkLineThickness, kMapCoreDotRadius,
            false, alphaScale, isTriggered, isHovered, pulseAnimTimer);
    }

    // 5. START / GOAL シンボル＆到達パルスリング描画
    const Vector2 start2D = ProjectWorldToMap2D({ kZero, kZero, startZ }, layout, focusMinX, focusSpanX, startZ, areaLength);
    const Vector2 goal2D = ProjectWorldToMap2D({ kZero, kZero, goalZ }, layout, focusMinX, focusSpanX, startZ, areaLength);

    symbolRenderer.DrawGimmickSymbol(
        DrawRouteGimmickKind::Start, start2D, kZero, kMapStartGoalMarkRadius,
        kMapStartGoalLineThickness, kMapCoreDotRadius, false, kFullAlphaScale, false, false, pulseAnimTimer);
    symbolRenderer.DrawGimmickSymbol(
        DrawRouteGimmickKind::Goal, goal2D, kZero, kMapStartGoalMarkRadius,
        kMapStartGoalLineThickness, kMapCoreDotRadius, hasReachedGoal, kFullAlphaScale, false, false, pulseAnimTimer);

    if (hasReachedGoal) {
        const float pulseProgress = std::fmod(pulseAnimTimer * kGoalPulseSpeed, kOne);
        const float pulseRadius = kMapStartGoalMarkRadius + pulseProgress * kGoalPulseSpread;
        const float pulseAlpha = (kOne - pulseProgress) * (kGoalPulseMaxAlpha / kColorByteMax);

        goalPulseRing_->SetRadii(pulseRadius, (std::max)(kMinInnerRadius, pulseRadius - kGoalPulseRingThickness));
        goalPulseRing_->GetMaterialData()->color = { kGoalConnectedColor.x, kGoalConnectedColor.y, kGoalConnectedColor.z, pulseAlpha };
        goalPulseRing_->SetPosition({ goal2D.x - pulseRadius, goal2D.y - pulseRadius, kZero });
        goalPulseRing_->Update();
        goalPulseRing_->Draw("white", true);
    }

    // 6. 手書きルート線＆建物接触チェック
    bool hasBuildingCollision = false;
    RenderRouteLines(layout, activeRoutePoints, hasReachedGoal, startZ, areaLength, focusMinX, focusSpanX, hasBuildingCollision);

    // 7. マップ下部 脅威サマリーバー
    RenderThreatSummary(layout, hasActiveRoute, hasBuildingCollision, counts);

    // 8. マップ右側 ホバー詳細情報カード
    if (hoveredSpawnPoint || hoveredTrap) {
        RenderHoverDetailCard(layout, hoveredAnchorPos, hoveredSpawnPoint, hoveredTrap, hasActiveRoute, isHoveredTargetTriggered);
    }
}
