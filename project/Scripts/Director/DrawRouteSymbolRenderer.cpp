#include "Scripts/Director/DrawRouteSymbolRenderer.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Graphics/Objects/2d/Circle/Circle2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Component/GameObject.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr float kMinPositive = 0.001f;
    constexpr float kMinInnerRadius = 1.0f;
    constexpr int kDiamondEdgeCount = 4;

    // 共通アイコン描画＆ハイライト定数
    constexpr float kIconFillAlphaNormal = 0.22f;
    constexpr float kIconFillAlphaTriggered = 0.30f;
    constexpr float kIconFillAlphaHovered = 0.38f;
    constexpr float kIconRingAlphaNormal = 0.86f;
    constexpr float kIconRingAlphaTriggered = 0.96f;
    constexpr float kIconRingAlphaHovered = 1.00f;
    constexpr float kIconInnerRingAlpha = 0.84f;
    constexpr float kMapRingThickness = 1.7f;
    constexpr float kMapInnerRingThickness = 1.3f;
    constexpr float kMapTrapInnerRingRatio = 0.66f;
    constexpr float kMinTrapInnerRingDrawRadius = 2.2f;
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
    constexpr float kGoalPulseSpeed = 2.5f;
    constexpr float kHoverHaloSpread = 7.0f;
    constexpr float kHoverHaloThickness = 1.5f;
    constexpr float kHoverHaloMaxAlpha = 0.85f;

    // 全種統一カラー＆中心マークハイライト色
    constexpr Vector4 kSolidWhite = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kStartColor = { 210.0f / 255.0f, 248.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kGoalColor = { 255.0f / 255.0f, 245.0f / 255.0f, 195.0f / 255.0f, 1.0f };
    constexpr Vector4 kGoalConnectedColor = { 100.0f / 255.0f, 255.0f / 255.0f, 225.0f / 255.0f, 1.0f };

    constexpr DrawRouteIconPalette kPaletteNormal  = { { 1.00f, 0.45f, 0.10f, 1.00f }, { 1.00f, 0.90f, 0.48f, 1.00f } };
    constexpr DrawRouteIconPalette kPaletteFast    = { { 0.15f, 0.78f, 1.00f, 1.00f }, { 0.74f, 0.96f, 1.00f, 1.00f } };
    constexpr DrawRouteIconPalette kPaletteShooter = { { 0.15f, 0.95f, 0.45f, 1.00f }, { 0.72f, 1.00f, 0.84f, 1.00f } };
    constexpr DrawRouteIconPalette kPaletteBomber  = { { 1.00f, 0.94f, 0.10f, 1.00f }, { 1.00f, 0.99f, 0.62f, 1.00f } };
    constexpr DrawRouteIconPalette kPaletteHeavy   = { { 0.95f, 0.18f, 0.22f, 1.00f }, { 1.00f, 0.68f, 0.68f, 1.00f } };
    constexpr DrawRouteIconPalette kPaletteBoss    = { { 0.90f, 0.15f, 0.96f, 1.00f }, { 1.00f, 0.72f, 1.00f, 1.00f } };
    constexpr DrawRouteIconPalette kPaletteTrap    = { { 0.88f, 0.24f, 1.00f, 1.00f }, { 0.98f, 0.76f, 1.00f, 1.00f } };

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
}

DrawRouteSymbolRenderer::DrawRouteSymbolRenderer() = default;

DrawRouteSymbolRenderer::~DrawRouteSymbolRenderer() {
    ReleaseResources();
}

void DrawRouteSymbolRenderer::ReleaseResources() {
    linePool_.clear();
    ringPool_.clear();
    circlePool_.clear();
    circleCursor_ = 0;
    ringCursor_ = 0;
    lineCursor_ = 0;
}

void DrawRouteSymbolRenderer::BeginFrame() {
    circleCursor_ = 0;
    ringCursor_ = 0;
    lineCursor_ = 0;
}

Circle2DObject* DrawRouteSymbolRenderer::AcquireCircle() {
    while (circlePool_.size() <= circleCursor_) {
        auto obj = std::make_unique<Circle2DObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        circlePool_.push_back(std::move(obj));
    }
    return circlePool_[circleCursor_++].get();
}

Ring2DObject* DrawRouteSymbolRenderer::AcquireRing() {
    while (ringPool_.size() <= ringCursor_) {
        auto obj = std::make_unique<Ring2DObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        ringPool_.push_back(std::move(obj));
    }
    return ringPool_[ringCursor_++].get();
}

Line2DObject* DrawRouteSymbolRenderer::AcquireLine() {
    while (linePool_.size() <= lineCursor_) {
        auto obj = std::make_unique<Line2DObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        linePool_.push_back(std::move(obj));
    }
    return linePool_[lineCursor_++].get();
}

void DrawRouteSymbolRenderer::DrawLine(const Vector2& a, const Vector2& b, float thickness, const Vector4& color) {
    auto* ln = AcquireLine();
    ln->SetPoints(a, b);
    ln->SetThickness(thickness);
    ln->GetMaterialData()->color = color;
    ln->Update();
    ln->Draw("white", true);
}

void DrawRouteSymbolRenderer::DrawDot(const Vector2& center, float radius, const Vector4& color) {
    auto* dot = AcquireCircle();
    dot->SetRadius(radius);
    dot->GetMaterialData()->color = color;
    dot->SetPosition({ center.x - radius, center.y - radius, kZero });
    dot->Update();
    dot->Draw("white", true);
}

void DrawRouteSymbolRenderer::DrawDiamond(const Vector2& center, float halfSize, float thickness, const Vector4& color) {
    const Vector2 pts[kDiamondEdgeCount] = {
        { center.x, center.y - halfSize },
        { center.x + halfSize, center.y },
        { center.x, center.y + halfSize },
        { center.x - halfSize, center.y }
    };
    for (int k = 0; k < kDiamondEdgeCount; ++k) {
        DrawLine(pts[k], pts[(k + 1) % kDiamondEdgeCount], thickness, color);
    }
}

void DrawRouteSymbolRenderer::DrawRectBorder(
    float minX, float minY, float maxX, float maxY,
    float thickness, const Vector4& baseColor, const Vector4& topColor) {
    DrawLine({ minX, minY }, { maxX, minY }, thickness, topColor);
    DrawLine({ minX, maxY }, { maxX, maxY }, thickness, baseColor);
    DrawLine({ minX, minY }, { minX, maxY }, thickness, baseColor);
    DrawLine({ maxX, minY }, { maxX, maxY }, thickness, baseColor);
}

DrawRouteGimmickKind DrawRouteSymbolRenderer::ClassifySpawnIconKind(const EnemySpawnPointScript* sp) {
    if (!sp) return DrawRouteGimmickKind::Normal;
    const std::string& pName = sp->GetPrefabName();
    if (sp->IsBoss() || pName.find("Boss") != std::string::npos) {
        return DrawRouteGimmickKind::Boss;
    }
    if (pName.find("Heavy") != std::string::npos || pName.find("Tank") != std::string::npos) {
        return DrawRouteGimmickKind::Heavy;
    }
    if (pName.find("Bomber") != std::string::npos || pName.find("Bomb") != std::string::npos) {
        return DrawRouteGimmickKind::Bomber;
    }
    if (pName.find("Fast") != std::string::npos || pName.find("Rush") != std::string::npos) {
        return DrawRouteGimmickKind::Fast;
    }
    if (pName.find("Shoot") != std::string::npos || pName.find("Range") != std::string::npos) {
        return DrawRouteGimmickKind::Shooter;
    }
    return DrawRouteGimmickKind::Normal;
}

DrawRouteIconPalette DrawRouteSymbolRenderer::GetPalette(DrawRouteGimmickKind kind, bool goalConnected) {
    switch (kind) {
    case DrawRouteGimmickKind::Normal:  return kPaletteNormal;
    case DrawRouteGimmickKind::Fast:    return kPaletteFast;
    case DrawRouteGimmickKind::Shooter: return kPaletteShooter;
    case DrawRouteGimmickKind::Bomber:  return kPaletteBomber;
    case DrawRouteGimmickKind::Heavy:   return kPaletteHeavy;
    case DrawRouteGimmickKind::Boss:    return kPaletteBoss;
    case DrawRouteGimmickKind::Trap:    return kPaletteTrap;
    case DrawRouteGimmickKind::Start:   return { kStartColor, kStartColor };
    case DrawRouteGimmickKind::Goal: {
        const Vector4 gCol = goalConnected ? kGoalConnectedColor : kGoalColor;
        return { gCol, gCol };
    }
    case DrawRouteGimmickKind::Building:
    default:
        return kPaletteNormal;
    }
}

bool DrawRouteSymbolRenderer::DoesRouteTriggerSpawn(const EnemySpawnPointScript* sp, const std::vector<Vector3>& routePts) {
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

bool DrawRouteSymbolRenderer::DoesRouteTriggerTrap(const RestraintTrapScript* trap, const std::vector<Vector3>& routePts) {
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

void DrawRouteSymbolRenderer::DrawGimmickSymbol(
    DrawRouteGimmickKind kind, const Vector2& center, float circleRadius, float markRadius,
    float lineThickness, float dotRadius, bool goalConnected,
    float alphaScale, bool isRouteTriggered, bool isHovered, float pulseAnimTimer) {
    if (kind == DrawRouteGimmickKind::Building) return;

    const DrawRouteIconPalette pal = GetPalette(kind, goalConnected);
    const Vector4 markCol = { pal.mark.x, pal.mark.y, pal.mark.z, pal.mark.w * alphaScale };

    // 1. 敵種・トラップ共通の塗りつぶし円＆外周リング＆発動/ホバーハイライト枠
    const bool hasOuterZoneCircle = (kind != DrawRouteGimmickKind::Start && kind != DrawRouteGimmickKind::Goal);
    if (hasOuterZoneCircle && circleRadius > kZero) {
        const float fillAlpha = (isHovered ? kIconFillAlphaHovered
                                           : (isRouteTriggered ? kIconFillAlphaTriggered : kIconFillAlphaNormal)) * alphaScale;
        const float ringAlpha = (isHovered ? kIconRingAlphaHovered
                                           : (isRouteTriggered ? kIconRingAlphaTriggered : kIconRingAlphaNormal)) * alphaScale;

        auto* fillCircle = AcquireCircle();
        fillCircle->SetRadius(circleRadius);
        fillCircle->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, fillAlpha };
        fillCircle->SetPosition({ center.x - circleRadius, center.y - circleRadius, kZero });
        fillCircle->Update();
        fillCircle->Draw("white", true);

        auto* outerRing = AcquireRing();
        outerRing->SetRadii(circleRadius, (std::max)(kMinInnerRadius, circleRadius - kMapRingThickness));
        outerRing->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, ringAlpha };
        outerRing->SetPosition({ center.x - circleRadius, center.y - circleRadius, kZero });
        outerRing->Update();
        outerRing->Draw("white", true);

        if (isRouteTriggered || isHovered) {
            const float hlOuterR = circleRadius + (isHovered ? kHoveredRingOffset : kTriggeredRingOffset);
            const float hlThick = isHovered ? kHoveredRingThickness : kTriggeredRingThickness;
            const float hlAlpha = isHovered ? kOne : kTriggeredRingAlpha;
            auto* hlRing = AcquireRing();
            hlRing->SetRadii(hlOuterR, (std::max)(kMinInnerRadius, hlOuterR - hlThick));
            hlRing->GetMaterialData()->color = { kSolidWhite.x, kSolidWhite.y, kSolidWhite.z, hlAlpha };
            hlRing->SetPosition({ center.x - hlOuterR, center.y - hlOuterR, kZero });
            hlRing->Update();
            hlRing->Draw("white", true);
        }

        if (isHovered) {
            const float pulseProgress = std::fmod(pulseAnimTimer * kGoalPulseSpeed, kOne);
            const float haloR = circleRadius + kHoveredRingOffset + pulseProgress * kHoverHaloSpread;
            const float haloAlpha = (kOne - pulseProgress) * kHoverHaloMaxAlpha;
            auto* haloRing = AcquireRing();
            haloRing->SetRadii(haloR, (std::max)(kMinInnerRadius, haloR - kHoverHaloThickness));
            haloRing->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, haloAlpha };
            haloRing->SetPosition({ center.x - haloR, center.y - haloR, kZero });
            haloRing->Update();
            haloRing->Draw("white", true);
        }
    }

    // 2. 種別ごとの固有幾何学シンボル（ミニマップ・凡例・3D上空タグで完全同一形状）
    switch (kind) {
    case DrawRouteGimmickKind::Normal:
        DrawDot(center, dotRadius, markCol);
        break;

    case DrawRouteGimmickKind::Fast: {
        const Vector2 top = { center.x, center.y - markRadius * kChevronTopRatio };
        const Vector2 left = { center.x - markRadius * kChevronHalfWidthRatio, center.y + markRadius * kChevronBottomRatio };
        const Vector2 right = { center.x + markRadius * kChevronHalfWidthRatio, center.y + markRadius * kChevronBottomRatio };
        DrawLine(top, left, lineThickness, markCol);
        DrawLine(top, right, lineThickness, markCol);
        break;
    }

    case DrawRouteGimmickKind::Shooter:
        DrawLine({ center.x - markRadius, center.y }, { center.x + markRadius, center.y }, lineThickness, markCol);
        DrawLine({ center.x, center.y - markRadius }, { center.x, center.y + markRadius }, lineThickness, markCol);
        break;

    case DrawRouteGimmickKind::Bomber: {
        const float diag = markRadius * kDiagMarkRatio;
        DrawLine({ center.x - markRadius, center.y }, { center.x + markRadius, center.y }, lineThickness, markCol);
        DrawLine({ center.x, center.y - markRadius }, { center.x, center.y + markRadius }, lineThickness, markCol);
        DrawLine({ center.x - diag, center.y - diag }, { center.x + diag, center.y + diag }, lineThickness, markCol);
        DrawLine({ center.x - diag, center.y + diag }, { center.x + diag, center.y - diag }, lineThickness, markCol);
        break;
    }

    case DrawRouteGimmickKind::Heavy:
        DrawDiamond(center, markRadius, lineThickness, markCol);
        DrawDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;

    case DrawRouteGimmickKind::Boss:
        DrawDiamond(center, markRadius, lineThickness, markCol);
        DrawDiamond(center, markRadius * kInnerDiamondRatio, lineThickness, markCol);
        DrawDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;

    case DrawRouteGimmickKind::Trap: {
        const float innerR = circleRadius * kMapTrapInnerRingRatio;
        if (innerR > kMinTrapInnerRingDrawRadius) {
            auto* innerRing = AcquireRing();
            innerRing->SetRadii(innerR, (std::max)(kMinInnerRadius, innerR - kMapInnerRingThickness));
            innerRing->GetMaterialData()->color = { pal.accent.x, pal.accent.y, pal.accent.z, kIconInnerRingAlpha * alphaScale };
            innerRing->SetPosition({ center.x - innerR, center.y - innerR, kZero });
            innerRing->Update();
            innerRing->Draw("white", true);
        }
        const float diag = markRadius * kDiagMarkRatio;
        DrawLine({ center.x - diag, center.y - diag }, { center.x + diag, center.y + diag }, lineThickness, markCol);
        DrawLine({ center.x - diag, center.y + diag }, { center.x + diag, center.y - diag }, lineThickness, markCol);
        break;
    }

    case DrawRouteGimmickKind::Start: {
        const Vector2 sTop = { center.x, center.y - markRadius };
        const Vector2 sLeft = { center.x - markRadius * kStartTriHalfWRatio, center.y + markRadius * kStartTriBotRatio };
        const Vector2 sRight = { center.x + markRadius * kStartTriHalfWRatio, center.y + markRadius * kStartTriBotRatio };
        DrawLine(sTop, sRight, lineThickness, markCol);
        DrawLine(sRight, sLeft, lineThickness, markCol);
        DrawLine(sLeft, sTop, lineThickness, markCol);
        DrawDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;
    }

    case DrawRouteGimmickKind::Goal:
        DrawDiamond(center, markRadius, lineThickness, markCol);
        DrawDiamond(center, markRadius * kInnerDiamondRatio, lineThickness, markCol);
        DrawDot(center, dotRadius * kCoreDotSmallRatio, markCol);
        break;

    case DrawRouteGimmickKind::Building:
        break;
    }
}
