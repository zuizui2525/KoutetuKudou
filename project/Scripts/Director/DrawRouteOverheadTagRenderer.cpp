#include "Scripts/Director/DrawRouteOverheadTagRenderer.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kTwo = 2.0f;
    constexpr float kMinInnerRadius = 1.0f;
    constexpr int kTextAlignCenter = 1;

    // 3D 上空コンパクト IFF 識別タグレイアウト・投影定数
    constexpr float kTagWorldY = 14.5f;
    constexpr float kTagPriorityWorldY = 17.0f;
    constexpr float kTagFontSize = 11.5f;
    constexpr float kTagIconRadius = 6.2f;
    constexpr float kTagPadX = 7.0f;
    constexpr float kTagPadY = 4.0f;
    constexpr float kTagIconGap = 5.0f;
    constexpr float kMinTagWidth = 50.0f;
    constexpr float kMinTagHeight = 20.0f;
    constexpr float kHoverHysteresisPadPx = 6.0f;
    constexpr float kGroundHoverHysteresisMeters = 0.6f;
    constexpr float kRayEpsilon = 0.0001f;
    constexpr float kGroundPlaneY = 0.0f;
    constexpr float kNdcNearZ = 0.0f;
    constexpr float kNdcFarZ = 1.0f;

    constexpr float kNearClipW = 0.25f;
    constexpr float kMaxDistW = 195.0f;
    constexpr float kFadeStartW = 65.0f;
    constexpr float kFarMinAlpha = 0.68f;
    constexpr float kScreenCullMargin = 90.0f;
    constexpr float kGroundAnchorY = 0.25f;
    constexpr float kTagBgAlpha = 236.0f / 255.0f;
    constexpr float kTagHoverBgAlpha = 248.0f / 255.0f;
    constexpr float kTagBorderThickNormal = 1.4f;
    constexpr float kTagBorderThickHovered = 2.2f;
    constexpr float kTagMarkRadius = 3.6f;
    constexpr float kTagMarkThickness = 1.4f;
    constexpr float kTagDotRadius = 2.1f;
    constexpr float kGuideLineThickNormal = 1.2f;
    constexpr float kGuideLineThickTriggered = 1.6f;
    constexpr float kGuideLineThickHovered = 2.4f;
    constexpr float kGuideAlphaNormal = 0.56f;
    constexpr float kGuideAlphaTriggered = 0.86f;
    constexpr float kGroundDotRadiusNormal = 2.6f;
    constexpr float kGroundDotRadiusHovered = 4.0f;
    constexpr float kGroundHoverRingBase = 6.0f;
    constexpr float kGroundHoverRingSpread = 9.0f;
    constexpr float kGroundHoverRingThick = 1.7f;
    constexpr float kGoalPulseSpeed = 2.5f;
    constexpr float kHoverHaloMaxAlpha = 0.85f;
    constexpr float kAvoidedAlphaScale = 0.44f;
    constexpr float kFullAlphaScale = 1.00f;
    constexpr Vector4 kTagBgRgb = { 8.0f / 255.0f, 13.0f / 255.0f, 24.0f / 255.0f, 1.0f };
    constexpr Vector4 kSolidWhite = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 3D ワールド座標を 2D クライアントスクリーン座標へ投影（カメラ背面時は false）
    bool ProjectWorldToScreen(
        const Vector3& worldPos, const Matrix4x4& viewProj,
        float renderWidth, float renderHeight,
        Vector2& outScreen, float& outClipW) {
        const float w = worldPos.x * viewProj.m[0][3] + worldPos.y * viewProj.m[1][3] +
                        worldPos.z * viewProj.m[2][3] + viewProj.m[3][3];
        outClipW = w;
        if (w <= kNearClipW) {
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

    // 2D クライアントスクリーン座標から 3D 地面平面（Y = 0）上のワールド座標へ逆投影
    bool UnprojectScreenToGround(
        float screenX, float screenY, float renderWidth, float renderHeight,
        const Matrix4x4& viewProj, Vector3& outGroundPos) {
        if (renderWidth <= kRayEpsilon || renderHeight <= kRayEpsilon) {
            return false;
        }
        const Matrix4x4 invViewProj = Math::Inverse(viewProj);
        const float ndcX = (screenX / renderWidth) * kTwo - kOne;
        const float ndcY = kOne - (screenY / renderHeight) * kTwo;

        auto unprojectPoint = [&](float ndcZ, Vector3& outWorld) -> bool {
            const float w = ndcX * invViewProj.m[0][3] + ndcY * invViewProj.m[1][3] +
                            ndcZ * invViewProj.m[2][3] + invViewProj.m[3][3];
            if (std::abs(w) <= kRayEpsilon) {
                return false;
            }
            const float invW = kOne / w;
            outWorld.x = (ndcX * invViewProj.m[0][0] + ndcY * invViewProj.m[1][0] +
                          ndcZ * invViewProj.m[2][0] + invViewProj.m[3][0]) * invW;
            outWorld.y = (ndcX * invViewProj.m[0][1] + ndcY * invViewProj.m[1][1] +
                          ndcZ * invViewProj.m[2][1] + invViewProj.m[3][1]) * invW;
            outWorld.z = (ndcX * invViewProj.m[0][2] + ndcY * invViewProj.m[1][2] +
                          ndcZ * invViewProj.m[2][2] + invViewProj.m[3][2]) * invW;
            return true;
        };

        Vector3 nearWorld{};
        Vector3 farWorld{};
        if (!unprojectPoint(kNdcNearZ, nearWorld) || !unprojectPoint(kNdcFarZ, farWorld)) {
            return false;
        }

        const float rayDirY = farWorld.y - nearWorld.y;
        if (std::abs(rayDirY) <= kRayEpsilon) {
            return false;
        }
        const float t = (kGroundPlaneY - nearWorld.y) / rayDirY;
        if (t <= kZero) {
            return false;
        }
        outGroundPos = {
            nearWorld.x + (farWorld.x - nearWorld.x) * t,
            kGroundPlaneY,
            nearWorld.z + (farWorld.z - nearWorld.z) * t
        };
        return true;
    }

    bool IsPointInsideTag(const DrawRouteProjectedOverheadTag& tag, float mouseX, float mouseY, float padPx) {
        const float minX = tag.tagCenter.x - tag.tagW * kHalf - padPx;
        const float maxX = tag.tagCenter.x + tag.tagW * kHalf + padPx;
        const float minY = tag.tagCenter.y - tag.tagH * kHalf - padPx;
        const float maxY = tag.tagCenter.y + tag.tagH * kHalf + padPx;
        return (mouseX >= minX && mouseX <= maxX && mouseY >= minY && mouseY <= maxY);
    }
}

DrawRouteOverheadTagRenderer::DrawRouteOverheadTagRenderer() = default;

DrawRouteOverheadTagRenderer::~DrawRouteOverheadTagRenderer() {
    ReleaseResources();
}

void DrawRouteOverheadTagRenderer::Initialize() {
    if (isInitialized_) return;

    const char* kTagLabels[kKindCount] = {
        "通常",
        "俊足",
        "狙撃",
        "爆弾",
        "重装",
        "★BOSS",
        "拘束"
    };
    for (int i = 0; i < kKindCount; ++i) {
        textGens_[i] = std::make_unique<TextTextureGenerator>();
        if (textGens_[i]->Generate(kTagLabels[i], "Yu Gothic UI", kTagFontSize, kTextAlignCenter, true, false, false)) {
            textWidths_[i] = static_cast<float>(textGens_[i]->GetWidth());
            textHeights_[i] = static_cast<float>(textGens_[i]->GetHeight());
        }
    }
    isInitialized_ = true;
}

void DrawRouteOverheadTagRenderer::ReleaseResources() {
    textObjPool_.clear();
    bgPool_.clear();
    for (int i = 0; i < kKindCount; ++i) {
        textGens_[i].reset();
        textWidths_[i] = kZero;
        textHeights_[i] = kZero;
    }
    bgCursor_ = 0;
    textObjCursor_ = 0;
    isInitialized_ = false;
    InvalidateFrameCache();
}

void DrawRouteOverheadTagRenderer::BeginFrame() {
    bgCursor_ = 0;
    textObjCursor_ = 0;
}

void DrawRouteOverheadTagRenderer::InvalidateFrameCache() {
    hasCachedTags_ = false;
    cachedArea_ = -1;
    cachedHasActiveRoute_ = false;
    cachedHoveredSpawn_ = nullptr;
    cachedHoveredTrap_ = nullptr;
    cachedTags_.clear();
}

SpriteObject* DrawRouteOverheadTagRenderer::AcquireTagBg() {
    while (bgPool_.size() <= bgCursor_) {
        auto obj = std::make_unique<SpriteObject>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        bgPool_.push_back(std::move(obj));
    }
    return bgPool_[bgCursor_++].get();
}

TextObject2D* DrawRouteOverheadTagRenderer::AcquireTagTextObj() {
    while (textObjPool_.size() <= textObjCursor_) {
        auto obj = std::make_unique<TextObject2D>();
        obj->Initialize();
        SceneHierarchy::GetInstance()->Unregister(obj.get());
        textObjPool_.push_back(std::move(obj));
    }
    return textObjPool_[textObjCursor_++].get();
}

void DrawRouteOverheadTagRenderer::CollectProjectedTags(
    int currentArea,
    EnemySpawnManagerScript* spawnMgr,
    const std::vector<Vector3>& activeRoutePoints,
    bool hasActiveRoute,
    EnemySpawnPointScript* hoveredSpawn,
    RestraintTrapScript* hoveredTrap,
    float pulseAnimTimer,
    std::vector<DrawRouteProjectedOverheadTag>& outTags) const {
    outTags.clear();

    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    const Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    (void)pulseAnimTimer;

    auto tryPushTag = [&](DrawRouteGimmickKind kind, const Vector3& worldPos,
                          EnemySpawnPointScript* sp, RestraintTrapScript* trap,
                          bool isTriggered, bool isHovered) {
        const int slot = static_cast<int>(kind);
        if (slot < 0 || slot >= kKindCount) return;

        // ホバー中にタグ座標を上下へ動かすとカーソルから逃げて別タグと交互ちらつきするため固定高度に保つ
        const bool isPriorityHeight = (kind == DrawRouteGimmickKind::Heavy || kind == DrawRouteGimmickKind::Boss);
        const float tagWorldY = isPriorityHeight ? kTagPriorityWorldY : kTagWorldY;

        Vector2 topScreen{};
        float topClipW = kZero;
        if (!ProjectWorldToScreen({ worldPos.x, tagWorldY, worldPos.z }, viewProj, kRenderWidth, kRenderHeight, topScreen, topClipW)) {
            return;
        }
        if (topClipW > kMaxDistW) {
            return;
        }
        if (topScreen.x < -kScreenCullMargin || topScreen.x > kRenderWidth + kScreenCullMargin ||
            topScreen.y < -kScreenCullMargin || topScreen.y > kRenderHeight + kScreenCullMargin) {
            return;
        }

        Vector2 groundScreen{};
        float groundClipW = kZero;
        const bool hasValidGround = ProjectWorldToScreen(
            { worldPos.x, kGroundAnchorY, worldPos.z }, viewProj, kRenderWidth, kRenderHeight, groundScreen, groundClipW);

        const float textW = textWidths_[slot];
        const float textH = textHeights_[slot];
        const float tagW = (std::max)(kMinTagWidth, kTagPadX * kTwo + kTagIconRadius * kTwo + kTagIconGap + textW);
        const float tagH = (std::max)(kMinTagHeight, kTagPadY * kTwo + (std::max)(textH, kTagIconRadius * kTwo));

        DrawRouteProjectedOverheadTag tag{};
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

    if (spawnMgr) {
        for (auto* sp : spawnMgr->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;
            const DrawRouteGimmickKind kind = DrawRouteSymbolRenderer::ClassifySpawnIconKind(sp);
            const bool isTriggered = hasActiveRoute && DrawRouteSymbolRenderer::DoesRouteTriggerSpawn(sp, activeRoutePoints);
            const bool isHovered = (sp == hoveredSpawn);
            tryPushTag(kind, sp->GetOwner()->GetPosition(), sp, nullptr, isTriggered, isHovered);
        }
    }

    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;
        const bool isTriggered = hasActiveRoute && DrawRouteSymbolRenderer::DoesRouteTriggerTrap(trap, activeRoutePoints);
        const bool isHovered = (trap == hoveredTrap);
        tryPushTag(DrawRouteGimmickKind::Trap, trap->GetOwner()->GetPosition(), nullptr, trap, isTriggered, isHovered);
    }

    // 奥から手前へソートし、ホバー中タグを必ず最前面（末尾）へ配置
    std::sort(outTags.begin(), outTags.end(), [](const DrawRouteProjectedOverheadTag& a, const DrawRouteProjectedOverheadTag& b) {
        if (a.isHovered != b.isHovered) {
            return !a.isHovered && b.isHovered;
        }
        return a.clipW > b.clipW;
    });
}

bool DrawRouteOverheadTagRenderer::HitTest(
    int currentArea,
    EnemySpawnManagerScript* spawnMgr,
    const RouteManagerScript* routeMgr,
    EnemySpawnPointScript* currentHoveredSpawn,
    RestraintTrapScript* currentHoveredTrap,
    float pulseAnimTimer,
    float targetMouseX,
    float targetMouseY,
    EnemySpawnPointScript*& outSpawn,
    RestraintTrapScript*& outTrap) {
    outSpawn = nullptr;
    outTrap = nullptr;
    if (!routeMgr) return false;

    const bool hasReachedGoal = routeMgr->HasReachedGoal();
    const auto& activeRoutePoints = hasReachedGoal ? routeMgr->GetPathPoints() : routeMgr->GetRawPoints();
    const bool hasActiveRoute = (activeRoutePoints.size() >= 2);

    CollectProjectedTags(
        currentArea, spawnMgr, activeRoutePoints, hasActiveRoute,
        currentHoveredSpawn, currentHoveredTrap, pulseAnimTimer, cachedTags_);
    hasCachedTags_ = true;
    cachedArea_ = currentArea;
    cachedHasActiveRoute_ = hasActiveRoute;
    cachedHoveredSpawn_ = currentHoveredSpawn;
    cachedHoveredTrap_ = currentHoveredTrap;

    // 1. まず手前に描かれるタグから逆順で通常矩形ヒット判定を行う（常に最前面のタグを正確に拾う）
    for (auto it = cachedTags_.rbegin(); it != cachedTags_.rend(); ++it) {
        if (IsPointInsideTag(*it, targetMouseX, targetMouseY, kZero)) {
            outSpawn = it->spawnPoint;
            outTrap = it->trap;
            return true;
        }
    }

    // 2. 通常矩形から僅かに外れた直後の境界ちらつきを抑えるため、直前ホバー中タグのみヒステリシス判定
    if (currentHoveredSpawn || currentHoveredTrap) {
        for (const auto& tag : cachedTags_) {
            const bool isSameTarget =
                (currentHoveredSpawn && tag.spawnPoint == currentHoveredSpawn) ||
                (currentHoveredTrap && tag.trap == currentHoveredTrap);
            if (isSameTarget && IsPointInsideTag(tag, targetMouseX, targetMouseY, kHoverHysteresisPadPx)) {
                outSpawn = tag.spawnPoint;
                outTrap = tag.trap;
                return true;
            }
        }
    }

    // 3. 上空タグ未ヒット時のフォールバック：3D 地面の敵スポーン円／足止めトラップ円へのレイキャスト判定
    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) {
        return false;
    }

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    const Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    Vector3 groundHit{};
    if (!UnprojectScreenToGround(targetMouseX, targetMouseY, kRenderWidth, kRenderHeight, viewProj, groundHit)) {
        return false;
    }

    float bestDistSq = (std::numeric_limits<float>::max)();
    if (spawnMgr) {
        for (auto* sp : spawnMgr->GetCachedSpawnPoints()) {
            if (!sp || sp->GetTargetArea() != currentArea || !sp->GetOwner()) continue;
            const Vector3 pos = sp->GetOwner()->GetPosition();
            const float extraPad = (sp == currentHoveredSpawn) ? kGroundHoverHysteresisMeters : kZero;
            const float hitRadius = sp->GetEffectiveRadius() + extraPad;
            const float dx = groundHit.x - pos.x;
            const float dz = groundHit.z - pos.z;
            const float distSq = dx * dx + dz * dz;
            if (distSq <= hitRadius * hitRadius && distSq < bestDistSq) {
                bestDistSq = distSq;
                outSpawn = sp;
                outTrap = nullptr;
            }
        }
    }

    for (auto* trap : RestraintTrapScript::GetActiveTraps()) {
        if (!trap || trap->GetTargetArea() != currentArea || !trap->GetOwner()) continue;
        const Vector3 pos = trap->GetOwner()->GetPosition();
        const float extraPad = (trap == currentHoveredTrap) ? kGroundHoverHysteresisMeters : kZero;
        const float hitRadius = trap->GetTrapRadius() + extraPad;
        const float dx = groundHit.x - pos.x;
        const float dz = groundHit.z - pos.z;
        const float distSq = dx * dx + dz * dz;
        if (distSq <= hitRadius * hitRadius && distSq < bestDistSq) {
            bestDistSq = distSq;
            outSpawn = nullptr;
            outTrap = trap;
        }
    }

    return (outSpawn != nullptr || outTrap != nullptr);
}

void DrawRouteOverheadTagRenderer::Render(
    DrawRouteSymbolRenderer& symbolRenderer,
    int currentArea,
    EnemySpawnManagerScript* spawnMgr,
    const RouteManagerScript* routeMgr,
    EnemySpawnPointScript* hoveredSpawn,
    RestraintTrapScript* hoveredTrap,
    float pulseAnimTimer) {
    if (!routeMgr) return;

    const bool hasReachedGoal = routeMgr->HasReachedGoal();
    const auto& activeRoutePoints = hasReachedGoal ? routeMgr->GetPathPoints() : routeMgr->GetRawPoints();
    const bool hasActiveRoute = (activeRoutePoints.size() >= 2);

    // 描画時点の確定カメラ行列で常に最新投影し、3D 空間と 2D タグの位置ズレをゼロにする
    CollectProjectedTags(
        currentArea, spawnMgr, activeRoutePoints, hasActiveRoute,
        hoveredSpawn, hoveredTrap, pulseAnimTimer, cachedTags_);
    hasCachedTags_ = true;
    cachedArea_ = currentArea;
    cachedHasActiveRoute_ = hasActiveRoute;
    cachedHoveredSpawn_ = hoveredSpawn;
    cachedHoveredTrap_ = hoveredTrap;

    if (cachedTags_.empty()) return;

    const float hoverPulseProgress = std::fmod(pulseAnimTimer * kGoalPulseSpeed, kOne);

    for (const auto& tag : cachedTags_) {
        const int slot = static_cast<int>(tag.kind);
        if (slot < 0 || slot >= kKindCount) continue;

        const DrawRouteIconPalette pal = DrawRouteSymbolRenderer::GetPalette(tag.kind);

        // 距離フェードおよびルート回避時の控えめ表示（ホバー中は常に最大視認性）
        float distFade = kOne;
        if (tag.clipW > kFadeStartW) {
            const float t = std::clamp((tag.clipW - kFadeStartW) / (kMaxDistW - kFadeStartW), kZero, kOne);
            distFade = kOne - t * (kOne - kFarMinAlpha);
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
                : ((tag.isTriggered ? kGuideAlphaTriggered : kGuideAlphaNormal) * alphaScale);
            const float guideThick = tag.isHovered
                ? kGuideLineThickHovered
                : (tag.isTriggered ? kGuideLineThickTriggered : kGuideLineThickNormal);
            symbolRenderer.DrawLine(
                tag.groundScreenPos, { tag.tagCenter.x, pillMaxY }, guideThick,
                { guideRgb.x, guideRgb.y, guideRgb.z, guideAlpha });

            const float dotR = tag.isHovered ? kGroundDotRadiusHovered : kGroundDotRadiusNormal;
            symbolRenderer.DrawDot(tag.groundScreenPos, dotR, { guideRgb.x, guideRgb.y, guideRgb.z, guideAlpha });

            if (tag.isHovered) {
                const float ringR = kGroundHoverRingBase + hoverPulseProgress * kGroundHoverRingSpread;
                const float ringAlpha = (kOne - hoverPulseProgress) * kHoverHaloMaxAlpha;
                auto* groundRing = symbolRenderer.AcquireRing();
                groundRing->SetRadii(ringR, (std::max)(kMinInnerRadius, ringR - kGroundHoverRingThick));
                groundRing->GetMaterialData()->color = { kSolidWhite.x, kSolidWhite.y, kSolidWhite.z, ringAlpha };
                groundRing->SetPosition({ tag.groundScreenPos.x - ringR, tag.groundScreenPos.y - ringR, kZero });
                groundRing->Update();
                groundRing->Draw("white", true);
            }
        }

        // 2. コンパクト IFF タグ背景（高コントラスト濃紺ダークグラス）
        auto* bg = AcquireTagBg();
        bg->SetPosition({ pillX, pillY, kZero });
        bg->SetSize(tag.tagW, tag.tagH);
        const float bgAlpha = (tag.isHovered ? kTagHoverBgAlpha : kTagBgAlpha) * alphaScale;
        bg->GetMaterialData()->color = { kTagBgRgb.x, kTagBgRgb.y, kTagBgRgb.z, bgAlpha };
        bg->Update();
        bg->Draw("white", true);

        // 3. タグ 4 辺枠線（ホバー中は鮮烈ホワイト、発動予定は上辺を白強調）
        const float borderThick = tag.isHovered ? kTagBorderThickHovered : kTagBorderThickNormal;
        const Vector4 baseBorderCol = tag.isHovered
            ? kSolidWhite
            : Vector4{ pal.accent.x, pal.accent.y, pal.accent.z, alphaScale };
        const Vector4 topBorderCol = (tag.isHovered || tag.isTriggered)
            ? Vector4{ kSolidWhite.x, kSolidWhite.y, kSolidWhite.z, alphaScale }
            : baseBorderCol;
        symbolRenderer.DrawRectBorder(pillX, pillY, pillMaxX, pillMaxY, borderThick, baseBorderCol, topBorderCol);

        // 4. タグ内ミニ幾何学シンボル（ミニマップ＆凡例と 100% 共通）
        const Vector2 iconCenter = { pillX + kTagPadX + kTagIconRadius, tag.tagCenter.y };
        symbolRenderer.DrawGimmickSymbol(
            tag.kind, iconCenter, kTagIconRadius, kTagMarkRadius,
            kTagMarkThickness, kTagDotRadius, false, alphaScale, false, false, pulseAnimTimer);

        // 5. 事前生成 IFF ラベル文字描画
        if (textGens_[slot] && textWidths_[slot] > kZero) {
            auto* textObj = AcquireTagTextObj();
            const float textX = iconCenter.x + kTagIconRadius + kTagIconGap;
            const float textY = tag.tagCenter.y - textHeights_[slot] * kHalf;
            const Vector4 textCol = tag.isHovered
                ? kSolidWhite
                : Vector4{ pal.mark.x, pal.mark.y, pal.mark.z, alphaScale };
            textObj->SetSize(textWidths_[slot], textHeights_[slot]);
            textObj->SetPosition({ textX, textY, kZero });
            textObj->SetColor(textCol);
            textObj->Update();
            textObj->Draw(textGens_[slot]->GetGpuHandle(), true);
        }
    }
}
