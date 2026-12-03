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
#include <algorithm>
#include <cmath>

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
    constexpr float kTagHoverLiftY = 1.6f;
    constexpr float kTagFontSize = 11.5f;
    constexpr float kTagIconRadius = 6.2f;
    constexpr float kTagPadX = 7.0f;
    constexpr float kTagPadY = 4.0f;
    constexpr float kTagIconGap = 5.0f;
    constexpr float kMinTagWidth = 50.0f;
    constexpr float kMinTagHeight = 20.0f;

    constexpr float kNearClipW = 0.25f;
    constexpr float kMaxDistW = 195.0f;
    constexpr float kFadeStartW = 65.0f;
    constexpr float kFarMinAlpha = 0.68f;
    constexpr float kScreenCullMargin = 90.0f;
    constexpr float kGroundAnchorY = 0.25f;
    constexpr float kHoverBobAmpY = 0.45f;
    constexpr float kHoverBobSpeed = 3.2f;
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
    const float hoverBobOffsetY = std::sin(pulseAnimTimer * kHoverBobSpeed) * kHoverBobAmpY;

    auto tryPushTag = [&](DrawRouteGimmickKind kind, const Vector3& worldPos,
                          EnemySpawnPointScript* sp, RestraintTrapScript* trap,
                          bool isTriggered, bool isHovered) {
        const int slot = static_cast<int>(kind);
        if (slot < 0 || slot >= kKindCount) return;

        const bool isPriorityHeight = (kind == DrawRouteGimmickKind::Heavy || kind == DrawRouteGimmickKind::Boss);
        float tagWorldY = isPriorityHeight ? kTagPriorityWorldY : kTagWorldY;
        if (isHovered) {
            tagWorldY += kTagHoverLiftY + hoverBobOffsetY;
        }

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

    // 手前に描かれるタグから逆順チェックして最前面タグを正確にヒット
    for (auto it = cachedTags_.rbegin(); it != cachedTags_.rend(); ++it) {
        const float minX = it->tagCenter.x - it->tagW * kHalf;
        const float maxX = minX + it->tagW;
        const float minY = it->tagCenter.y - it->tagH * kHalf;
        const float maxY = minY + it->tagH;
        if (targetMouseX >= minX && targetMouseX <= maxX &&
            targetMouseY >= minY && targetMouseY <= maxY) {
            outSpawn = it->spawnPoint;
            outTrap = it->trap;
            return true;
        }
    }
    return false;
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

    // 同一フレームの HitTest 結果と条件一致していれば再投影をスキップしてキャッシュを再利用
    const bool canReuseCache = (hasCachedTags_ &&
                                cachedArea_ == currentArea &&
                                cachedHasActiveRoute_ == hasActiveRoute &&
                                cachedHoveredSpawn_ == hoveredSpawn &&
                                cachedHoveredTrap_ == hoveredTrap);
    if (!canReuseCache) {
        CollectProjectedTags(
            currentArea, spawnMgr, activeRoutePoints, hasActiveRoute,
            hoveredSpawn, hoveredTrap, pulseAnimTimer, cachedTags_);
        hasCachedTags_ = true;
        cachedArea_ = currentArea;
        cachedHasActiveRoute_ = hasActiveRoute;
        cachedHoveredSpawn_ = hoveredSpawn;
        cachedHoveredTrap_ = hoveredTrap;
    }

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
