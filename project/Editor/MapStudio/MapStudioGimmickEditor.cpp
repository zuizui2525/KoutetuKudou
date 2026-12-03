#ifdef _USEIMGUI
#include "Editor/MapStudio/MapStudioGimmickEditor.h"
#include "Scripts/Stage/MapCollisionService.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace {
    constexpr Vector3 kLocalOrigin = { 0.0f, 0.0f, 0.0f };
    constexpr float kMoveEpsilonSq = 1e-6f;
    constexpr float kHalfFactor = 0.5f;

    constexpr const char* kSnapModeNames[] = {
        "自由座標",
        "0.5m刻み",
        "1.0m刻み",
        "2.0m刻み",
        "タイル中心"
    };
    constexpr int kSnapModeCount = static_cast<int>(sizeof(kSnapModeNames) / sizeof(kSnapModeNames[0]));

    void ComputeMapHalfExtents(const MapGrid& mapGrid, float& outHalfW, float& outHalfH) {
        outHalfW = static_cast<float>(mapGrid.width) * mapGrid.tileSize * kHalfFactor;
        outHalfH = static_cast<float>(mapGrid.height) * mapGrid.tileSize * kHalfFactor;
    }
}

MapStudioGimmickEditor::MapStudioGimmickEditor() {
    enemyTemplate_.prefabName = kDefaultSpawnPrefabName;
    enemyTemplate_.count = kDefaultSpawnEnemyCount;
    enemyTemplate_.spawnRadius = kDefaultSpawnRadius;
    enemyTemplate_.spreadRadius = kDefaultSpawnSpreadRadius;
    enemyTemplate_.isBoss = false;
    enemyTemplate_.useCircleTrigger = true;
    enemyTemplate_.triggerMarginRadius = kDefaultSpawnTriggerMargin;
    enemyTemplate_.enemyType = kEnemyArchetypeParallelChaser;

    bossTemplate_ = enemyTemplate_;
    bossTemplate_.prefabName = kBossSpawnPrefabName;
    bossTemplate_.count = kMinSpawnEnemyCount;
    bossTemplate_.spawnRadius = kBossDefaultRadius;
    bossTemplate_.spreadRadius = kBossDefaultSpreadRadius;
    bossTemplate_.isBoss = true;

    trapTemplate_.trapRadius = kDefaultTrapRadius;
    trapTemplate_.triggerRush = false;
    trapTemplate_.rushEnemyCount = kDefaultTrapRushCount;
    trapTemplate_.autoCalcDuration = false;
    trapTemplate_.durationPerEnemySec = kDefaultTrapDurationPerEnemySec;
    trapTemplate_.restraintDurationSec = kDefaultTrapDurationSec;

    rushTrapTemplate_ = trapTemplate_;
    rushTrapTemplate_.triggerRush = true;
    rushTrapTemplate_.autoCalcDuration = true;
}

bool MapStudioGimmickEditor::IsBuildingTool(StudioTool tool) {
    return tool == StudioTool::BuildingPlace || tool == StudioTool::BuildingErase;
}

bool MapStudioGimmickEditor::IsGimmickPlacementTool(StudioTool tool) {
    return tool == StudioTool::PlaceEnemy ||
           tool == StudioTool::PlaceBoss ||
           tool == StudioTool::PlaceTrap ||
           tool == StudioTool::PlaceRushTrap;
}

const char* MapStudioGimmickEditor::GetToolGuideName(StudioTool tool) {
    switch (tool) {
        case StudioTool::BuildingPlace: return "ビル配置";
        case StudioTool::BuildingErase: return "空白消去";
        case StudioTool::GimmickSelect: return "ギミック選択/移動";
        case StudioTool::PlaceEnemy:    return "敵スポーン配置";
        case StudioTool::PlaceBoss:     return "ボス配置";
        case StudioTool::PlaceTrap:     return "拘束トラップ配置";
        case StudioTool::PlaceRushTrap: return "ラッシュトラップ配置";
        case StudioTool::GimmickErase:  return "ギミック消去";
        default:                        return "編集";
    }
}

const char* MapStudioGimmickEditor::GetSnapModeLabel(StudioSnapMode mode) {
    const int idx = static_cast<int>(mode);
    if (idx >= 0 && idx < kSnapModeCount) {
        return kSnapModeNames[idx];
    }
    return kSnapModeNames[0];
}

const char* const* MapStudioGimmickEditor::GetSnapModeNames(int& outCount) {
    outCount = kSnapModeCount;
    return kSnapModeNames;
}

void MapStudioGimmickEditor::SetActiveTool(StudioTool tool) {
    if (activeTool_ != tool) {
        activeTool_ = tool;
        isDragging_ = false;
        dragMoved_ = false;
    }
}

void MapStudioGimmickEditor::ResetInteractionState() {
    isDragging_ = false;
    dragMoved_ = false;
}

Vector3 MapStudioGimmickEditor::SnapAndClampGroundPos(const MapGrid& mapGrid, const Vector3& rawLocalPos) const {
    float halfW = kZero;
    float halfH = kZero;
    ComputeMapHalfExtents(mapGrid, halfW, halfH);

    const float limitX = (std::max)(kZero, halfW - kMapEdgePadding);
    const float limitZ = (std::max)(kZero, halfH - kMapEdgePadding);

    // Alt キー押下中は自由座標 ⇔ 1.0m スナップを一時切替
    const bool isAltDown = ImGui::IsKeyDown(ImGuiKey_LeftAlt) || ImGui::IsKeyDown(ImGuiKey_RightAlt);
    StudioSnapMode effectiveMode = snapMode_;
    if (isAltDown) {
        effectiveMode = (snapMode_ == StudioSnapMode::Free) ? StudioSnapMode::Step10m : StudioSnapMode::Free;
    }

    Vector3 result = { rawLocalPos.x, kZero, rawLocalPos.z };

    if (effectiveMode == StudioSnapMode::TileCenter) {
        const float tileSize = mapGrid.tileSize;
        if (tileSize > kZero) {
            const int gx = std::clamp(static_cast<int>(std::floor((result.x + halfW) / tileSize)), 0, mapGrid.width - 1);
            const int gz = std::clamp(static_cast<int>(std::floor((result.z + halfH) / tileSize)), 0, mapGrid.height - 1);
            result.x = -halfW + (static_cast<float>(gx) + kHalf) * tileSize;
            result.z = -halfH + (static_cast<float>(gz) + kHalf) * tileSize;
        }
    } else if (effectiveMode != StudioSnapMode::Free) {
        float step = kSnapStep10m;
        if (effectiveMode == StudioSnapMode::Step05m) {
            step = kSnapStep05m;
        } else if (effectiveMode == StudioSnapMode::Step20m) {
            step = kSnapStep20m;
        }
        result.x = std::round(result.x / step) * step;
        result.z = std::round(result.z / step) * step;
    }

    result.x = std::clamp(result.x, -limitX, limitX);
    result.z = std::clamp(result.z, -limitZ, limitZ);
    return result;
}

bool MapStudioGimmickEditor::IsBlockedByBuilding(const MapGrid& mapGrid, const Vector3& localPos) const {
    return MapCollisionService::IsInsideGrid(mapGrid, kLocalOrigin, localPos, kBuildingOverlapCheckRadius);
}

void MapStudioGimmickEditor::ValidateSelection(const MapGrid& mapGrid, StudioGimmickSelection& selection) {
    if (selection.kind == StudioGimmickKind::EnemySpawn) {
        if (selection.index < 0 || selection.index >= static_cast<int>(mapGrid.enemySpawns.size())) {
            selection.Clear();
        }
    } else if (selection.kind == StudioGimmickKind::RestraintTrap) {
        if (selection.index < 0 || selection.index >= static_cast<int>(mapGrid.restraintTraps.size())) {
            selection.Clear();
        }
    } else {
        selection.Clear();
    }
}

void MapStudioGimmickEditor::UpdateHoverPreview(
    const MapGrid& mapGrid,
    const Vector3& snappedPos,
    bool isBlocked,
    StudioGimmickHoverPreview& outHoverPreview) const {
    (void)mapGrid;
    outHoverPreview = StudioGimmickHoverPreview{};

    if (!IsGimmickPlacementTool(activeTool_)) {
        return;
    }

    outHoverPreview.active = true;
    outHoverPreview.localPos = snappedPos;
    outHoverPreview.isBlockedByBuilding = isBlocked;

    switch (activeTool_) {
        case StudioTool::PlaceEnemy:
            outHoverPreview.kind = StudioGimmickKind::EnemySpawn;
            outHoverPreview.isBoss = false;
            outHoverPreview.radius = enemyTemplate_.spawnRadius;
            break;
        case StudioTool::PlaceBoss:
            outHoverPreview.kind = StudioGimmickKind::EnemySpawn;
            outHoverPreview.isBoss = true;
            outHoverPreview.radius = bossTemplate_.spawnRadius;
            break;
        case StudioTool::PlaceTrap:
            outHoverPreview.kind = StudioGimmickKind::RestraintTrap;
            outHoverPreview.triggerRush = false;
            outHoverPreview.radius = trapTemplate_.trapRadius;
            break;
        case StudioTool::PlaceRushTrap:
            outHoverPreview.kind = StudioGimmickKind::RestraintTrap;
            outHoverPreview.triggerRush = true;
            outHoverPreview.radius = rushTrapTemplate_.trapRadius;
            break;
        default:
            outHoverPreview.active = false;
            break;
    }
}

void MapStudioGimmickEditor::PlaceGimmickAt(
    MapGrid& mapGrid,
    const Vector3& snappedPos,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) const {
    outResult.undoBefore = mapGrid;

    if (activeTool_ == StudioTool::PlaceEnemy || activeTool_ == StudioTool::PlaceBoss) {
        EnemySpawnGimmickData data = (activeTool_ == StudioTool::PlaceBoss) ? bossTemplate_ : enemyTemplate_;
        data.localPos = { snappedPos.x, kZero, snappedPos.z };
        data.triggerLocalZ = data.localPos.z - kDefaultSpawnTriggerAhead;
        mapGrid.enemySpawns.push_back(std::move(data));

        selection.kind = StudioGimmickKind::EnemySpawn;
        selection.index = static_cast<int>(mapGrid.enemySpawns.size()) - 1;

        outResult.commitUndo = true;
        outResult.statusMessage = (activeTool_ == StudioTool::PlaceBoss)
            ? "ボス出現ポイントを配置しました"
            : "敵スポーン地点を配置しました";
        outResult.isStatusSuccess = true;
        return;
    }

    if (activeTool_ == StudioTool::PlaceTrap || activeTool_ == StudioTool::PlaceRushTrap) {
        RestraintTrapGimmickData data = (activeTool_ == StudioTool::PlaceRushTrap) ? rushTrapTemplate_ : trapTemplate_;
        data.localPos = { snappedPos.x, kZero, snappedPos.z };
        mapGrid.restraintTraps.push_back(data);

        selection.kind = StudioGimmickKind::RestraintTrap;
        selection.index = static_cast<int>(mapGrid.restraintTraps.size()) - 1;

        outResult.commitUndo = true;
        outResult.statusMessage = (activeTool_ == StudioTool::PlaceRushTrap)
            ? "拘束ラッシュトラップを配置しました"
            : "拘束停止円トラップを配置しました";
        outResult.isStatusSuccess = true;
    }
}

bool MapStudioGimmickEditor::TryGetSelectedPosition(
    const MapGrid& mapGrid,
    const StudioGimmickSelection& selection,
    Vector3& outPos) const {
    if (selection.kind == StudioGimmickKind::EnemySpawn &&
        selection.index >= 0 && selection.index < static_cast<int>(mapGrid.enemySpawns.size())) {
        outPos = mapGrid.enemySpawns[static_cast<size_t>(selection.index)].localPos;
        return true;
    }
    if (selection.kind == StudioGimmickKind::RestraintTrap &&
        selection.index >= 0 && selection.index < static_cast<int>(mapGrid.restraintTraps.size())) {
        outPos = mapGrid.restraintTraps[static_cast<size_t>(selection.index)].localPos;
        return true;
    }
    return false;
}

void MapStudioGimmickEditor::MoveSelectedGimmickTo(
    MapGrid& mapGrid,
    const StudioGimmickSelection& selection,
    const Vector3& newLocalPos) const {
    if (selection.kind == StudioGimmickKind::EnemySpawn &&
        selection.index >= 0 && selection.index < static_cast<int>(mapGrid.enemySpawns.size())) {
        auto& sp = mapGrid.enemySpawns[static_cast<size_t>(selection.index)];
        const float deltaZ = newLocalPos.z - sp.localPos.z;
        sp.localPos.x = newLocalPos.x;
        sp.localPos.z = newLocalPos.z;
        sp.triggerLocalZ += deltaZ;
        return;
    }
    if (selection.kind == StudioGimmickKind::RestraintTrap &&
        selection.index >= 0 && selection.index < static_cast<int>(mapGrid.restraintTraps.size())) {
        auto& trap = mapGrid.restraintTraps[static_cast<size_t>(selection.index)];
        trap.localPos.x = newLocalPos.x;
        trap.localPos.z = newLocalPos.z;
    }
}

void MapStudioGimmickEditor::HandleViewportInteraction(
    MapGrid& mapGrid,
    StudioGimmickSelection& selection,
    StudioGimmickHoverPreview& outHoverPreview,
    const StudioGimmickDisplayOptions& displayOptions,
    bool isViewportHovered,
    bool isNavigating,
    bool hasGroundHit,
    const Vector3& rawGroundLocalPos,
    StudioGimmickEditResult& outResult) {
    outHoverPreview = StudioGimmickHoverPreview{};
    ValidateSelection(mapGrid, selection);

    if (IsBuildingTool(activeTool_)) {
        isDragging_ = false;
        dragMoved_ = false;
        return;
    }

    const bool mouseLeftDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    const bool mouseLeftClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    // ドラッグ終了チェック（ビューポート外でボタンを離した場合も含む）
    if (isDragging_ && !mouseLeftDown) {
        isDragging_ = false;
        if (dragMoved_) {
            outResult.commitUndo = true;
            outResult.undoBefore = std::move(dragStartGrid_);
            outResult.statusMessage = "ギミックを移動しました";
            outResult.isStatusSuccess = true;
        }
        dragMoved_ = false;
        return;
    }

    // ドラッグ移動中
    if (isDragging_ && mouseLeftDown) {
        if (hasGroundHit && !isNavigating && selection.IsValid()) {
            const Vector3 rawTarget = {
                rawGroundLocalPos.x + dragOffset_.x,
                kZero,
                rawGroundLocalPos.z + dragOffset_.z
            };
            const Vector3 snappedPos = SnapAndClampGroundPos(mapGrid, rawTarget);
            const bool blocked = IsBlockedByBuilding(mapGrid, snappedPos);

            if (blocked) {
                outHoverPreview.active = true;
                outHoverPreview.localPos = snappedPos;
                outHoverPreview.isBlockedByBuilding = true;
                outHoverPreview.kind = selection.kind;
                if (selection.kind == StudioGimmickKind::EnemySpawn) {
                    const auto& sp = mapGrid.enemySpawns[static_cast<size_t>(selection.index)];
                    outHoverPreview.isBoss = sp.isBoss;
                    outHoverPreview.radius = sp.spawnRadius;
                } else {
                    const auto& trap = mapGrid.restraintTraps[static_cast<size_t>(selection.index)];
                    outHoverPreview.triggerRush = trap.triggerRush;
                    outHoverPreview.radius = trap.trapRadius;
                }
            } else {
                Vector3 currentPos{};
                if (TryGetSelectedPosition(mapGrid, selection, currentPos)) {
                    const float dx = snappedPos.x - currentPos.x;
                    const float dz = snappedPos.z - currentPos.z;
                    if (dx * dx + dz * dz > kMoveEpsilonSq) {
                        MoveSelectedGimmickTo(mapGrid, selection, snappedPos);
                        dragMoved_ = true;
                    }
                }
            }
        }
        return;
    }

    if (!isViewportHovered || isNavigating || !hasGroundHit) {
        return;
    }

    // 1. 新規ギミック配置ツール
    if (IsGimmickPlacementTool(activeTool_)) {
        const Vector3 snappedPos = SnapAndClampGroundPos(mapGrid, rawGroundLocalPos);
        const bool blocked = IsBlockedByBuilding(mapGrid, snappedPos);
        UpdateHoverPreview(mapGrid, snappedPos, blocked, outHoverPreview);

        if (mouseLeftClicked) {
            if (blocked) {
                outResult.statusMessage = "ビルの上にはギミックを配置できません";
                outResult.isStatusSuccess = false;
            } else {
                PlaceGimmickAt(mapGrid, snappedPos, selection, outResult);
            }
        }
        return;
    }

    // 2. ギミック選択・ドラッグ移動ツール
    if (activeTool_ == StudioTool::GimmickSelect) {
        if (mouseLeftClicked) {
            const StudioGimmickSelection picked =
                MapStudioGimmickRenderer::PickGimmickAtGroundPos(mapGrid, rawGroundLocalPos, displayOptions);
            selection = picked;

            if (picked.IsValid()) {
                Vector3 pickedPos{};
                if (TryGetSelectedPosition(mapGrid, picked, pickedPos)) {
                    isDragging_ = true;
                    dragMoved_ = false;
                    dragStartGrid_ = mapGrid;
                    dragOffset_ = { pickedPos.x - rawGroundLocalPos.x, kZero, pickedPos.z - rawGroundLocalPos.z };
                }
            }
        }
        return;
    }

    // 3. ギミック消去ツール
    if (activeTool_ == StudioTool::GimmickErase) {
        const StudioGimmickSelection hovered =
            MapStudioGimmickRenderer::PickGimmickAtGroundPos(mapGrid, rawGroundLocalPos, displayOptions);
        if (hovered.IsValid()) {
            outHoverPreview.active = true;
            outHoverPreview.isBlockedByBuilding = true;
            outHoverPreview.kind = hovered.kind;
            if (hovered.kind == StudioGimmickKind::EnemySpawn) {
                const auto& sp = mapGrid.enemySpawns[static_cast<size_t>(hovered.index)];
                outHoverPreview.localPos = sp.localPos;
                outHoverPreview.radius = sp.spawnRadius;
            } else {
                const auto& trap = mapGrid.restraintTraps[static_cast<size_t>(hovered.index)];
                outHoverPreview.localPos = trap.localPos;
                outHoverPreview.radius = trap.trapRadius;
            }

            if (mouseLeftClicked) {
                StudioGimmickSelection target = hovered;
                DeleteSelectedGimmick(mapGrid, target, outResult);
                if (selection == hovered) {
                    selection.Clear();
                } else {
                    ValidateSelection(mapGrid, selection);
                }
            }
        }
    }
}

bool MapStudioGimmickEditor::DeleteSelectedGimmick(
    MapGrid& mapGrid,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    ValidateSelection(mapGrid, selection);
    if (!selection.IsValid()) {
        return false;
    }

    outResult.undoBefore = mapGrid;
    if (selection.kind == StudioGimmickKind::EnemySpawn) {
        mapGrid.enemySpawns.erase(mapGrid.enemySpawns.begin() + selection.index);
        outResult.statusMessage = "敵スポーン地点を削除しました";
    } else if (selection.kind == StudioGimmickKind::RestraintTrap) {
        mapGrid.restraintTraps.erase(mapGrid.restraintTraps.begin() + selection.index);
        outResult.statusMessage = "拘束トラップを削除しました";
    }

    selection.Clear();
    isDragging_ = false;
    dragMoved_ = false;
    outResult.commitUndo = true;
    outResult.isStatusSuccess = true;
    return true;
}

bool MapStudioGimmickEditor::DuplicateSelectedGimmick(
    MapGrid& mapGrid,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    ValidateSelection(mapGrid, selection);
    if (!selection.IsValid()) {
        return false;
    }

    outResult.undoBefore = mapGrid;
    if (selection.kind == StudioGimmickKind::EnemySpawn) {
        EnemySpawnGimmickData copy = mapGrid.enemySpawns[static_cast<size_t>(selection.index)];
        const Vector3 shifted = SnapAndClampGroundPos(
            mapGrid, { copy.localPos.x + kDuplicateOffsetX, kZero, copy.localPos.z });
        copy.localPos = shifted;
        mapGrid.enemySpawns.push_back(std::move(copy));
        selection.index = static_cast<int>(mapGrid.enemySpawns.size()) - 1;
        outResult.statusMessage = "敵スポーン地点を複製しました";
    } else if (selection.kind == StudioGimmickKind::RestraintTrap) {
        RestraintTrapGimmickData copy = mapGrid.restraintTraps[static_cast<size_t>(selection.index)];
        const Vector3 shifted = SnapAndClampGroundPos(
            mapGrid, { copy.localPos.x + kDuplicateOffsetX, kZero, copy.localPos.z });
        copy.localPos = shifted;
        mapGrid.restraintTraps.push_back(copy);
        selection.index = static_cast<int>(mapGrid.restraintTraps.size()) - 1;
        outResult.statusMessage = "拘束トラップを複製しました";
    }

    outResult.commitUndo = true;
    outResult.isStatusSuccess = true;
    return true;
}

#endif // _USEIMGUI
