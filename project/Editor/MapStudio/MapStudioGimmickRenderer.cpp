#ifdef _USEIMGUI
#include "Editor/MapStudio/MapStudioGimmickRenderer.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Zuizui.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/3d/Cylinder/CylinderObject.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <string>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDouble = 2.0f;
    constexpr float kHalfPi = std::numbers::pi_v<float> * kHalf;
    constexpr float kTwoPi = std::numbers::pi_v<float> * kDouble;
    constexpr float kColorByteScale = 255.0f;
    constexpr size_t kDisplayIndexOffset = 1;

    const std::string kWhiteTexKey = "white";
    const std::string kAlphaPsoKey = "Object3D_Alpha";

    // アニメーション定数
    constexpr float kAnimRotationStepRad = 0.012f;
    constexpr float kAnimBobPhaseStep = 0.040f;

    // 敵スポーン 3D 表現定数
    constexpr float kEnemyCylinderBaseHeight = 1.8f;
    constexpr float kEnemyCylinderHeightPerCount = 0.30f;
    constexpr float kBomberCylinderHeight = 2.6f;
    constexpr float kHeavyCylinderHeight = 3.0f;
    constexpr float kBossCylinderHeight = 4.2f;
    constexpr float kEnemyLabelBaseY = 2.6f;
    constexpr float kHeavyLabelY = 3.4f;
    constexpr float kBossLabelY = 4.6f;

    // 拘束トラップ 3D 表現定数
    constexpr float kTrapCageHeight = 1.9f;
    constexpr float kTrapFloatingRingBaseY = 1.85f;
    constexpr float kTrapFloatingRingBobAmpY = 0.22f;
    constexpr float kTrapRushInnerRadiusRatio = 0.68f;
    constexpr float kTrapLabelY = 2.6f;

    // 選択ハイライト＆ホバーゴースト定数
    constexpr float kSelectionOuterScale = 1.12f;
    constexpr float kSelectionInnerScale = 1.04f;
    constexpr float kSelectionInnerRingYOffset = 0.01f;
    constexpr float kSelectionPulseAmp = 0.03f;
    constexpr float kSelectionPulseFreq = 2.0f;
    constexpr float kHoverCenterDotRadius = 0.45f;
    constexpr float kHoverDotYOffset = 0.005f;
    constexpr float kHoverRushInnerRingYOffset = 0.008f;
    constexpr float kHoverGhostHeight = 1.4f;
    constexpr float kHoverGhostCylinderAlphaMul = 0.18f;

    // 2D ラベルバッジ描画定数
    constexpr float kLabelPadX = 6.0f;
    constexpr float kLabelPadY = 3.0f;
    constexpr float kLabelCornerRounding = 4.0f;
    constexpr float kLabelBorderThickness = 1.4f;
    constexpr float kLabelSelectedBorderThickness = 2.2f;
    constexpr float kLabelClipMargin = 60.0f;
    constexpr size_t kLabelBufSize = 64;
    constexpr int kMinRushDurationEnemyCount = 1;

    // 敵種別カラー（ゲーム本編 EnemySpawnPointScript と統一）
    constexpr Vector4 kNormalDiscColor   = { 1.00f, 0.45f, 0.10f, 0.28f };
    constexpr Vector4 kNormalRingColor   = { 1.00f, 0.50f, 0.12f, 0.88f };
    constexpr Vector4 kNormalCylColor    = { 1.00f, 0.45f, 0.10f, 0.16f };
    constexpr Vector4 kNormalBadgeColor  = { 1.00f, 0.62f, 0.22f, 1.00f };

    constexpr Vector4 kFastDiscColor     = { 0.15f, 0.75f, 1.00f, 0.28f };
    constexpr Vector4 kFastRingColor     = { 0.18f, 0.82f, 1.00f, 0.88f };
    constexpr Vector4 kFastCylColor      = { 0.15f, 0.75f, 1.00f, 0.16f };
    constexpr Vector4 kFastBadgeColor    = { 0.35f, 0.88f, 1.00f, 1.00f };

    constexpr Vector4 kShooterDiscColor  = { 0.15f, 0.95f, 0.45f, 0.28f };
    constexpr Vector4 kShooterRingColor  = { 0.18f, 0.96f, 0.50f, 0.88f };
    constexpr Vector4 kShooterCylColor   = { 0.15f, 0.95f, 0.45f, 0.16f };
    constexpr Vector4 kShooterBadgeColor = { 0.38f, 1.00f, 0.65f, 1.00f };

    constexpr Vector4 kHeavyDiscColor    = { 0.95f, 0.18f, 0.22f, 0.28f };
    constexpr Vector4 kHeavyRingColor    = { 1.00f, 0.22f, 0.26f, 0.88f };
    constexpr Vector4 kHeavyCylColor     = { 0.95f, 0.18f, 0.22f, 0.16f };
    constexpr Vector4 kHeavyBadgeColor   = { 1.00f, 0.42f, 0.44f, 1.00f };

    constexpr Vector4 kBomberDiscColor   = { 1.00f, 0.92f, 0.12f, 0.30f };
    constexpr Vector4 kBomberRingColor   = { 1.00f, 0.94f, 0.10f, 0.92f };
    constexpr Vector4 kBomberCylColor    = { 1.00f, 0.90f, 0.10f, 0.18f };
    constexpr Vector4 kBomberBadgeColor  = { 1.00f, 0.96f, 0.32f, 1.00f };

    constexpr Vector4 kBossDiscColor     = { 0.88f, 0.12f, 0.95f, 0.34f };
    constexpr Vector4 kBossRingColor     = { 0.94f, 0.18f, 1.00f, 0.94f };
    constexpr Vector4 kBossCylColor      = { 0.84f, 0.10f, 0.92f, 0.22f };
    constexpr Vector4 kBossBadgeColor    = { 1.00f, 0.40f, 1.00f, 1.00f };

    // 拘束トラップカラー（ゲーム本編 RestraintTrapScript と統一）
    constexpr Vector4 kTrapDiscColor          = { 0.72f, 0.12f, 0.95f, 0.26f };
    constexpr Vector4 kTrapOuterRingColor     = { 0.88f, 0.24f, 1.00f, 0.88f };
    constexpr Vector4 kTrapCageColor          = { 0.78f, 0.18f, 1.00f, 0.17f };
    constexpr Vector4 kTrapLockRingColor      = { 0.95f, 0.40f, 1.00f, 0.86f };
    constexpr Vector4 kTrapRushInnerRingColor = { 1.00f, 0.18f, 0.45f, 0.92f };
    constexpr Vector4 kTrapBadgeColor         = { 0.84f, 0.48f, 1.00f, 1.00f };
    constexpr Vector4 kTrapRushBadgeColor     = { 1.00f, 0.32f, 0.56f, 1.00f };

    // 選択ハイライト＆ホバーゴーストカラー
    constexpr Vector4 kSelectionOuterColor = { 1.00f, 0.96f, 0.35f, 0.96f };
    constexpr Vector4 kSelectionInnerColor = { 1.00f, 1.00f, 1.00f, 0.85f };
    constexpr Vector4 kHoverBlockedDisc    = { 1.00f, 0.16f, 0.16f, 0.32f };
    constexpr Vector4 kHoverBlockedRing    = { 1.00f, 0.22f, 0.22f, 0.95f };
    constexpr Vector4 kHoverEnemyDisc      = { 1.00f, 0.58f, 0.16f, 0.24f };
    constexpr Vector4 kHoverEnemyRing      = { 1.00f, 0.72f, 0.28f, 0.90f };
    constexpr Vector4 kHoverBossDisc       = { 0.92f, 0.20f, 1.00f, 0.26f };
    constexpr Vector4 kHoverBossRing       = { 1.00f, 0.42f, 1.00f, 0.92f };
    constexpr Vector4 kHoverTrapDisc       = { 0.76f, 0.22f, 1.00f, 0.24f };
    constexpr Vector4 kHoverTrapRing       = { 0.95f, 0.42f, 1.00f, 0.90f };
    constexpr Vector4 kHoverRushRing       = { 1.00f, 0.24f, 0.50f, 0.92f };
    constexpr Vector4 kHoverDotColor       = { 1.00f, 1.00f, 1.00f, 0.92f };

    // 2D ラベル背景色
    constexpr ImU32 kBadgeBgNormal   = IM_COL32(16, 18, 26, 215);
    constexpr ImU32 kBadgeBgSelected = IM_COL32(36, 32, 18, 240);
    constexpr ImU32 kBadgeSelectedBorder = IM_COL32(255, 242, 95, 255);
    constexpr ImU32 kBadgeTextColor  = IM_COL32(245, 248, 255, 255);

    ImU32 ToImU32(const Vector4& col) {
        const int r = static_cast<int>(std::clamp(col.x, kZero, kOne) * kColorByteScale);
        const int g = static_cast<int>(std::clamp(col.y, kZero, kOne) * kColorByteScale);
        const int b = static_cast<int>(std::clamp(col.z, kZero, kOne) * kColorByteScale);
        const int a = static_cast<int>(std::clamp(col.w, kZero, kOne) * kColorByteScale);
        return IM_COL32(r, g, b, a);
    }

    const char* ResolveShortEnemyPrefix(const EnemySpawnGimmickData& data) {
        if (data.isBoss || data.prefabName == kBossSpawnPrefabName) {
            return "★BOSS";
        }
        if (data.prefabName.find("Fast") != std::string::npos || data.prefabName.find("Rush") != std::string::npos) {
            return "高速";
        }
        if (data.prefabName.find("Shoot") != std::string::npos || data.prefabName.find("Range") != std::string::npos) {
            return "射撃";
        }
        if (data.prefabName.find("Heavy") != std::string::npos || data.prefabName.find("Tank") != std::string::npos) {
            return "重装";
        }
        if (data.prefabName.find("Bomber") != std::string::npos || data.prefabName.find("Bomb") != std::string::npos) {
            return "爆弾";
        }
        return "敵";
    }

    float ComputeEffectiveTrapDurationSec(const RestraintTrapGimmickData& trap) {
        if (trap.triggerRush && trap.autoCalcDuration) {
            const int effectiveCount = (std::max)(kMinRushDurationEnemyCount, trap.rushEnemyCount);
            return static_cast<float>(effectiveCount) * trap.durationPerEnemySec;
        }
        return trap.restraintDurationSec;
    }
}

MapStudioGimmickRenderer::MapStudioGimmickRenderer() = default;

MapStudioGimmickRenderer::~MapStudioGimmickRenderer() {
    ReleaseResources();
}

void MapStudioGimmickRenderer::ReleaseResources() {
    if (discPool_.empty() && ringPool_.empty() && cylinderPool_.empty()) {
        return;
    }

    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }

    discPool_.clear();
    ringPool_.clear();
    cylinderPool_.clear();
    discCursor_ = 0;
    ringCursor_ = 0;
    cylinderCursor_ = 0;
}

void MapStudioGimmickRenderer::BeginFrame() {
    discCursor_ = 0;
    ringCursor_ = 0;
    cylinderCursor_ = 0;

    animRotationRad_ += kAnimRotationStepRad;
    if (animRotationRad_ >= kTwoPi) {
        animRotationRad_ -= kTwoPi;
    }

    animBobPhase_ += kAnimBobPhaseStep;
    if (animBobPhase_ >= kTwoPi) {
        animBobPhase_ -= kTwoPi;
    }
}

FlatRingObject* MapStudioGimmickRenderer::AcquireDisc() {
    if (discCursor_ >= discPool_.size()) {
        auto obj = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kDiscInnerRadius);
        obj->SetAutoRegisterHierarchy(false);
        obj->Initialize(kUnlitLightingMode);
        discPool_.push_back(std::move(obj));
    }
    return discPool_[discCursor_++].get();
}

FlatRingObject* MapStudioGimmickRenderer::AcquireRing() {
    if (ringCursor_ >= ringPool_.size()) {
        auto obj = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kRingInnerRadius);
        obj->SetAutoRegisterHierarchy(false);
        obj->Initialize(kUnlitLightingMode);
        ringPool_.push_back(std::move(obj));
    }
    return ringPool_[ringCursor_++].get();
}

CylinderObject* MapStudioGimmickRenderer::AcquireCylinder() {
    if (cylinderCursor_ >= cylinderPool_.size()) {
        auto obj = std::make_unique<CylinderObject>();
        obj->SetAutoRegisterHierarchy(false);
        obj->SetRadius(kUnitBaseRadius);
        obj->SetHeight(kUnitBaseHeight);
        obj->SetSubdivision(kCylinderSubdivisions);
        obj->Initialize(kUnlitLightingMode);
        cylinderPool_.push_back(std::move(obj));
    }
    return cylinderPool_[cylinderCursor_++].get();
}

void MapStudioGimmickRenderer::DrawFlatDisc(const Vector3& pos, float radius, const Vector4& color) {
    FlatRingObject* disc = AcquireDisc();
    if (!disc) return;

    disc->SetPosition(pos);
    disc->SetScale({ radius, radius, kOne });
    disc->SetRotate({ kHalfPi, kZero, kZero });
    disc->SetColor(color);
    disc->Update();
    disc->Draw(kWhiteTexKey, "", kAlphaPsoKey);
}

void MapStudioGimmickRenderer::DrawFlatRing(const Vector3& pos, float radius, const Vector4& color, float yawRad) {
    FlatRingObject* ring = AcquireRing();
    if (!ring) return;

    ring->SetPosition(pos);
    ring->SetScale({ radius, radius, kOne });
    ring->SetRotate({ kHalfPi, yawRad, kZero });
    ring->SetColor(color);
    ring->Update();
    ring->Draw(kWhiteTexKey, "", kAlphaPsoKey);
}

void MapStudioGimmickRenderer::DrawVerticalCylinder(
    const Vector3& basePos,
    float radius,
    float height,
    const Vector4& color,
    float yawRad) {
    CylinderObject* cyl = AcquireCylinder();
    if (!cyl) return;

    const float centerY = basePos.y + height * kHalf;
    cyl->SetPosition({ basePos.x, centerY, basePos.z });
    cyl->SetScale({ radius, height, radius });
    cyl->SetRotate({ kZero, yawRad, kZero });
    cyl->SetColor(color);
    cyl->Update();
    cyl->Draw(kWhiteTexKey, "", kAlphaPsoKey);
}

void MapStudioGimmickRenderer::DrawSelectionHighlight(const Vector3& localPos, float radius) {
    const float pulse = kOne + std::sin(animBobPhase_ * kSelectionPulseFreq) * kSelectionPulseAmp;
    const float outerRadius = radius * kSelectionOuterScale * pulse;
    const float innerRadius = radius * kSelectionInnerScale;

    DrawFlatRing({ localPos.x, kSelectionRingElevation, localPos.z }, outerRadius, kSelectionOuterColor);
    DrawFlatRing({ localPos.x, kSelectionRingElevation + kSelectionInnerRingYOffset, localPos.z }, innerRadius, kSelectionInnerColor);
}

MapStudioGimmickRenderer::GimmickColorSet MapStudioGimmickRenderer::ResolveEnemyColorSet(const EnemySpawnGimmickData& data) {
    if (data.isBoss || data.prefabName == kBossSpawnPrefabName) {
        return { kBossDiscColor, kBossRingColor, kBossCylColor, kBossBadgeColor };
    }
    if (data.prefabName.find("Fast") != std::string::npos || data.prefabName.find("Rush") != std::string::npos) {
        return { kFastDiscColor, kFastRingColor, kFastCylColor, kFastBadgeColor };
    }
    if (data.prefabName.find("Shoot") != std::string::npos || data.prefabName.find("Range") != std::string::npos) {
        return { kShooterDiscColor, kShooterRingColor, kShooterCylColor, kShooterBadgeColor };
    }
    if (data.prefabName.find("Heavy") != std::string::npos || data.prefabName.find("Tank") != std::string::npos) {
        return { kHeavyDiscColor, kHeavyRingColor, kHeavyCylColor, kHeavyBadgeColor };
    }
    if (data.prefabName.find("Bomber") != std::string::npos || data.prefabName.find("Bomb") != std::string::npos) {
        return { kBomberDiscColor, kBomberRingColor, kBomberCylColor, kBomberBadgeColor };
    }
    return { kNormalDiscColor, kNormalRingColor, kNormalCylColor, kNormalBadgeColor };
}

void MapStudioGimmickRenderer::DrawEnemySpawn3D(const EnemySpawnGimmickData& data, bool isSelected) {
    const float radius = std::clamp(data.spawnRadius, kMinSpawnRadius, kMaxSpawnRadius);
    const GimmickColorSet colors = ResolveEnemyColorSet(data);

    // 1. 地面塗りつぶし円盤
    DrawFlatDisc({ data.localPos.x, kGroundDiscElevation, data.localPos.z }, radius, colors.disc);

    // 2. 地面外周リング
    DrawFlatRing({ data.localPos.x, kGroundRingElevation, data.localPos.z }, radius, colors.ring);

    // 3. 警戒オーラ円柱（重装・ボマー・ボスは高さを強調して一目識別）
    const bool isHeavy = (data.prefabName.find("Heavy") != std::string::npos || data.prefabName.find("Tank") != std::string::npos);
    const bool isBomber = (data.prefabName.find("Bomber") != std::string::npos || data.prefabName.find("Bomb") != std::string::npos);
    const float cylHeight = data.isBoss
        ? kBossCylinderHeight
        : (isHeavy ? kHeavyCylinderHeight
            : (isBomber ? kBomberCylinderHeight
                : (kEnemyCylinderBaseHeight + static_cast<float>(data.count) * kEnemyCylinderHeightPerCount)));
    DrawVerticalCylinder({ data.localPos.x, kGroundDiscElevation, data.localPos.z }, radius, cylHeight, colors.cylinder, animRotationRad_);

    // 4. 選択中ハイライト
    if (isSelected) {
        DrawSelectionHighlight(data.localPos, radius);
    }
}

void MapStudioGimmickRenderer::DrawRestraintTrap3D(const RestraintTrapGimmickData& data, bool isSelected) {
    const float radius = std::clamp(data.trapRadius, kMinTrapRadius, kMaxTrapRadius);

    // 1. 紫色の地面円盤＆外周リング
    DrawFlatDisc({ data.localPos.x, kGroundDiscElevation, data.localPos.z }, radius, kTrapDiscColor);
    DrawFlatRing({ data.localPos.x, kGroundRingElevation, data.localPos.z }, radius, kTrapOuterRingColor);

    // 2. ラッシュ連動 ON の場合は内側へ警戒アクセントリングを追加して一目識別
    if (data.triggerRush) {
        DrawFlatRing(
            { data.localPos.x, kRushInnerRingElevation, data.localPos.z },
            radius * kTrapRushInnerRadiusRatio,
            kTrapRushInnerRingColor);
    }

    // 3. エネルギー檻円柱
    DrawVerticalCylinder(
        { data.localPos.x, kGroundDiscElevation, data.localPos.z },
        radius,
        kTrapCageHeight,
        kTrapCageColor,
        -animRotationRad_);

    // 4. 上空浮遊ロックリング
    const float lockRingY = kTrapFloatingRingBaseY + std::sin(animBobPhase_) * kTrapFloatingRingBobAmpY;
    DrawFlatRing({ data.localPos.x, lockRingY, data.localPos.z }, radius, kTrapLockRingColor, animRotationRad_);

    // 5. 選択中ハイライト
    if (isSelected) {
        DrawSelectionHighlight(data.localPos, radius);
    }
}

void MapStudioGimmickRenderer::DrawHoverPreview3D(const StudioGimmickHoverPreview& hoverPreview) {
    if (!hoverPreview.active || hoverPreview.kind == StudioGimmickKind::None) {
        return;
    }

    const float radius = (hoverPreview.kind == StudioGimmickKind::RestraintTrap)
        ? std::clamp(hoverPreview.radius, kMinTrapRadius, kMaxTrapRadius)
        : std::clamp(hoverPreview.radius, kMinSpawnRadius, kMaxSpawnRadius);

    Vector4 discColor = kHoverEnemyDisc;
    Vector4 ringColor = kHoverEnemyRing;

    if (hoverPreview.isBlockedByBuilding) {
        discColor = kHoverBlockedDisc;
        ringColor = kHoverBlockedRing;
    } else if (hoverPreview.kind == StudioGimmickKind::RestraintTrap) {
        discColor = kHoverTrapDisc;
        ringColor = hoverPreview.triggerRush ? kHoverRushRing : kHoverTrapRing;
    } else if (hoverPreview.isBoss) {
        discColor = kHoverBossDisc;
        ringColor = kHoverBossRing;
    }

    DrawFlatDisc({ hoverPreview.localPos.x, kHoverDiscElevation, hoverPreview.localPos.z }, radius, discColor);
    DrawFlatRing({ hoverPreview.localPos.x, kHoverRingElevation, hoverPreview.localPos.z }, radius, ringColor);
    DrawFlatDisc(
        { hoverPreview.localPos.x, kHoverRingElevation + kHoverDotYOffset, hoverPreview.localPos.z },
        kHoverCenterDotRadius, kHoverDotColor);

    if (hoverPreview.kind == StudioGimmickKind::RestraintTrap && hoverPreview.triggerRush && !hoverPreview.isBlockedByBuilding) {
        DrawFlatRing(
            { hoverPreview.localPos.x, kHoverRingElevation + kHoverRushInnerRingYOffset, hoverPreview.localPos.z },
            radius * kTrapRushInnerRadiusRatio,
            kHoverRushRing);
    }

    Vector4 ghostCylColor = ringColor;
    ghostCylColor.w *= kHoverGhostCylinderAlphaMul;
    DrawVerticalCylinder(
        { hoverPreview.localPos.x, kHoverDiscElevation, hoverPreview.localPos.z },
        radius,
        kHoverGhostHeight,
        ghostCylColor,
        animRotationRad_);
}

void MapStudioGimmickRenderer::Render3D(
    const MapGrid& mapGrid,
    const StudioGimmickDisplayOptions& options,
    const StudioGimmickSelection& selection,
    const StudioGimmickHoverPreview& hoverPreview) {
    BeginFrame();

    if (options.showEnemySpawns) {
        for (size_t i = 0; i < mapGrid.enemySpawns.size(); ++i) {
            const bool isSelected = (selection.kind == StudioGimmickKind::EnemySpawn && selection.index == static_cast<int>(i));
            DrawEnemySpawn3D(mapGrid.enemySpawns[i], isSelected);
        }
    }

    if (options.showRestraintTraps) {
        for (size_t i = 0; i < mapGrid.restraintTraps.size(); ++i) {
            const bool isSelected = (selection.kind == StudioGimmickKind::RestraintTrap && selection.index == static_cast<int>(i));
            DrawRestraintTrap3D(mapGrid.restraintTraps[i], isSelected);
        }
    }

    if (hoverPreview.active) {
        DrawHoverPreview3D(hoverPreview);
    }
}

bool MapStudioGimmickRenderer::ProjectWorldToViewport(
    const Vector3& worldPos,
    const Matrix4x4& viewProj,
    const Vector2& viewportScreenPos,
    const Vector2& viewportSize,
    Vector2& outScreenPos) {
    const float w =
        worldPos.x * viewProj.m[0][3] +
        worldPos.y * viewProj.m[1][3] +
        worldPos.z * viewProj.m[2][3] +
        viewProj.m[3][3];
    if (w <= kNearClipW) {
        return false;
    }

    const float invW = kOne / w;
    const float ndcX = (
        worldPos.x * viewProj.m[0][0] +
        worldPos.y * viewProj.m[1][0] +
        worldPos.z * viewProj.m[2][0] +
        viewProj.m[3][0]) * invW;
    const float ndcY = (
        worldPos.x * viewProj.m[0][1] +
        worldPos.y * viewProj.m[1][1] +
        worldPos.z * viewProj.m[2][1] +
        viewProj.m[3][1]) * invW;

    const float localX = (ndcX * kHalf + kHalf) * viewportSize.x;
    const float localY = (-ndcY * kHalf + kHalf) * viewportSize.y;

    if (localX < -kLabelClipMargin || localX > viewportSize.x + kLabelClipMargin ||
        localY < -kLabelClipMargin || localY > viewportSize.y + kLabelClipMargin) {
        return false;
    }

    outScreenPos = { viewportScreenPos.x + localX, viewportScreenPos.y + localY };
    return true;
}

void MapStudioGimmickRenderer::DrawLabelBadge(
    ImDrawList* drawList,
    const Vector2& screenPos,
    const char* text,
    const Vector4& accentColor,
    bool isSelected) {
    const ImVec2 textSize = ImGui::CalcTextSize(text);
    const float halfW = textSize.x * kHalf + kLabelPadX;
    const float halfH = textSize.y * kHalf + kLabelPadY;

    const ImVec2 rectMin(screenPos.x - halfW, screenPos.y - halfH);
    const ImVec2 rectMax(screenPos.x + halfW, screenPos.y + halfH);

    const ImU32 bgCol = isSelected ? kBadgeBgSelected : kBadgeBgNormal;
    const ImU32 borderCol = isSelected ? kBadgeSelectedBorder : ToImU32(accentColor);
    const float borderThick = isSelected ? kLabelSelectedBorderThickness : kLabelBorderThickness;

    drawList->AddRectFilled(rectMin, rectMax, bgCol, kLabelCornerRounding);
    drawList->AddRect(rectMin, rectMax, borderCol, kLabelCornerRounding, 0, borderThick);
    drawList->AddText(ImVec2(rectMin.x + kLabelPadX, rectMin.y + kLabelPadY), kBadgeTextColor, text);
}

void MapStudioGimmickRenderer::DrawViewportLabels(
    ImDrawList* drawList,
    const BaseCamera* camera,
    const Vector2& viewportScreenPos,
    const Vector2& viewportSize,
    const MapGrid& mapGrid,
    const StudioGimmickDisplayOptions& options,
    const StudioGimmickSelection& selection) const {
    if (!drawList || !camera || !options.showLabels2D) return;
    if (viewportSize.x <= kZero || viewportSize.y <= kZero) return;

    const Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    const ImVec2 clipMin(viewportScreenPos.x, viewportScreenPos.y);
    const ImVec2 clipMax(viewportScreenPos.x + viewportSize.x, viewportScreenPos.y + viewportSize.y);
    drawList->PushClipRect(clipMin, clipMax, true);

    char labelBuf[kLabelBufSize];

    if (options.showEnemySpawns) {
        for (size_t i = 0; i < mapGrid.enemySpawns.size(); ++i) {
            const auto& sp = mapGrid.enemySpawns[i];
            const bool isHeavy = (sp.prefabName.find("Heavy") != std::string::npos || sp.prefabName.find("Tank") != std::string::npos);
            const float labelY = sp.isBoss ? kBossLabelY : (isHeavy ? kHeavyLabelY : kEnemyLabelBaseY);
            Vector2 screenPos{};
            if (!ProjectWorldToViewport({ sp.localPos.x, labelY, sp.localPos.z }, viewProj, viewportScreenPos, viewportSize, screenPos)) {
                continue;
            }

            if (sp.isBoss || sp.prefabName == kBossSpawnPrefabName) {
                snprintf(labelBuf, sizeof(labelBuf), "★BOSS #%zu", i + kDisplayIndexOffset);
            } else {
                snprintf(labelBuf, sizeof(labelBuf), "%sx%d", ResolveShortEnemyPrefix(sp), sp.count);
            }

            const GimmickColorSet colors = ResolveEnemyColorSet(sp);
            const bool isSelected = (selection.kind == StudioGimmickKind::EnemySpawn && selection.index == static_cast<int>(i));
            DrawLabelBadge(drawList, screenPos, labelBuf, colors.badgeAccent, isSelected);
        }
    }

    if (options.showRestraintTraps) {
        for (size_t i = 0; i < mapGrid.restraintTraps.size(); ++i) {
            const auto& trap = mapGrid.restraintTraps[i];
            Vector2 screenPos{};
            if (!ProjectWorldToViewport(
                    { trap.localPos.x, kTrapLabelY, trap.localPos.z },
                    viewProj, viewportScreenPos, viewportSize, screenPos)) {
                continue;
            }

            if (trap.triggerRush) {
                snprintf(labelBuf, sizeof(labelBuf), "拘束 RUSHx%d", trap.rushEnemyCount);
            } else {
                snprintf(labelBuf, sizeof(labelBuf), "拘束 %.1fs", ComputeEffectiveTrapDurationSec(trap));
            }

            const Vector4 accent = trap.triggerRush ? kTrapRushBadgeColor : kTrapBadgeColor;
            const bool isSelected = (selection.kind == StudioGimmickKind::RestraintTrap && selection.index == static_cast<int>(i));
            DrawLabelBadge(drawList, screenPos, labelBuf, accent, isSelected);
        }
    }

    drawList->PopClipRect();
}

StudioGimmickSelection MapStudioGimmickRenderer::PickGimmickAtGroundPos(
    const MapGrid& mapGrid,
    const Vector3& groundLocalPos,
    const StudioGimmickDisplayOptions& options) {
    StudioGimmickSelection bestSelection{};
    float bestDistSq = (std::numeric_limits<float>::max)();

    if (options.showEnemySpawns) {
        for (size_t i = 0; i < mapGrid.enemySpawns.size(); ++i) {
            const auto& sp = mapGrid.enemySpawns[i];
            const float pickRadius = (std::max)(kMinPickRadius, sp.spawnRadius);
            const float dx = groundLocalPos.x - sp.localPos.x;
            const float dz = groundLocalPos.z - sp.localPos.z;
            const float distSq = dx * dx + dz * dz;
            if (distSq <= pickRadius * pickRadius && distSq < bestDistSq) {
                bestDistSq = distSq;
                bestSelection.kind = StudioGimmickKind::EnemySpawn;
                bestSelection.index = static_cast<int>(i);
            }
        }
    }

    if (options.showRestraintTraps) {
        for (size_t i = 0; i < mapGrid.restraintTraps.size(); ++i) {
            const auto& trap = mapGrid.restraintTraps[i];
            const float pickRadius = (std::max)(kMinPickRadius, trap.trapRadius);
            const float dx = groundLocalPos.x - trap.localPos.x;
            const float dz = groundLocalPos.z - trap.localPos.z;
            const float distSq = dx * dx + dz * dz;
            if (distSq <= pickRadius * pickRadius && distSq < bestDistSq) {
                bestDistSq = distSq;
                bestSelection.kind = StudioGimmickKind::RestraintTrap;
                bestSelection.index = static_cast<int>(i);
            }
        }
    }

    return bestSelection;
}

#endif // _USEIMGUI
