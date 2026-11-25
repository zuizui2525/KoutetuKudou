#ifdef _USEIMGUI
#include "Engine/Debug/MapStudioGimmickEditor.h"
#include "Scripts/Stage/MapCollisionService.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
    constexpr Vector3 kLocalOrigin = { 0.0f, 0.0f, 0.0f };
    constexpr float kInspectorIndent = 8.0f;
    constexpr float kMinTriggerLocalZOffset = 1000.0f;
    constexpr int kDisplayIndexOffset = 1;
    constexpr int kMinRushDurationEnemyCount = 1;
    constexpr int kTrapListIdOffset = 10000;
    constexpr float kRowDeleteButtonOffsetX = 28.0f;
    constexpr float kMoveEpsilonSq = 1e-6f;

    // ツールボタンハイライトカラー
    constexpr ImVec4 kSelectBtnColor = { 0.22f, 0.56f, 0.85f, 1.0f };
    constexpr ImVec4 kEnemyBtnColor = { 0.82f, 0.44f, 0.14f, 1.0f };
    constexpr ImVec4 kBossBtnColor = { 0.68f, 0.20f, 0.82f, 1.0f };
    constexpr ImVec4 kTrapBtnColor = { 0.56f, 0.22f, 0.78f, 1.0f };
    constexpr ImVec4 kRushTrapBtnColor = { 0.82f, 0.18f, 0.45f, 1.0f };
    constexpr ImVec4 kEraseBtnColor = { 0.78f, 0.22f, 0.22f, 1.0f };
    constexpr ImVec4 kDeleteBtnColor = { 0.72f, 0.20f, 0.22f, 1.0f };

    // バッジ・見出しカラー
    constexpr ImVec4 kEnemyHeaderColor = { 1.00f, 0.65f, 0.25f, 1.0f };
    constexpr ImVec4 kBossHeaderColor = { 0.96f, 0.40f, 1.00f, 1.0f };
    constexpr ImVec4 kTrapHeaderColor = { 0.84f, 0.48f, 1.00f, 1.0f };
    constexpr ImVec4 kRushHeaderColor = { 1.00f, 0.35f, 0.58f, 1.0f };
    constexpr ImVec4 kWarningTextColor = { 1.00f, 0.38f, 0.38f, 1.0f };

    constexpr const char* kSnapModeNames[] = {
        "自由座標",
        "0.5m刻み",
        "1.0m刻み",
        "2.0m刻み",
        "タイル中心"
    };

    constexpr const char* kEnemyPrefabLabels[] = {
        "Enemy (通常敵 - 橙)",
        "FastEnemy (俊足/突撃 - 水色)",
        "Shooter (遠距離/射撃 - 緑)",
        "HeavyEnemy (大型/重装 - 赤)",
        "BossEnemy (ボス敵 - 紫)"
    };

    constexpr const char* kEnemyPrefabNames[] = {
        "Enemy",
        "FastEnemy",
        "Shooter",
        "HeavyEnemy",
        "BossEnemy"
    };

    constexpr int kEnemyPrefabOptionCount = static_cast<int>(sizeof(kEnemyPrefabNames) / sizeof(kEnemyPrefabNames[0]));
    constexpr int kBossPrefabOptionIndex = kEnemyPrefabOptionCount - 1;

    constexpr const char* kEnemyArchetypeLabels[] = {
        "0: ParallelChaser (横並走＆前方強襲)",
        "1: Ambush (定点待ち伏せ)",
        "2: FlyBy (突撃すれ違い)"
    };
    constexpr int kEnemyArchetypeOptionCount = static_cast<int>(sizeof(kEnemyArchetypeLabels) / sizeof(kEnemyArchetypeLabels[0]));

    int FindPrefabIndex(const std::string& prefabName) {
        for (int i = 0; i < kEnemyPrefabOptionCount; ++i) {
            if (prefabName == kEnemyPrefabNames[i]) {
                return i;
            }
        }
        return 0;
    }

    float ComputeEffectiveTrapDuration(const RestraintTrapGimmickData& trap) {
        if (trap.triggerRush && trap.autoCalcDuration) {
            const int effectiveCount = (std::max)(kMinRushDurationEnemyCount, trap.rushEnemyCount);
            return static_cast<float>(effectiveCount) * trap.durationPerEnemySec;
        }
        return trap.restraintDurationSec;
    }

    void ComputeMapHalfExtents(const MapGrid& mapGrid, float& outHalfW, float& outHalfH) {
        outHalfW = static_cast<float>(mapGrid.width) * mapGrid.tileSize * 0.5f;
        outHalfH = static_cast<float>(mapGrid.height) * mapGrid.tileSize * 0.5f;
    }

    bool DrawStyledToolButton(const char* label, bool isActive, const ImVec4& activeColor, float height) {
        if (isActive) {
            ImGui::PushStyleColor(ImGuiCol_Button, activeColor);
        }
        const bool clicked = ImGui::Button(label, ImVec2(0.0f, height));
        if (isActive) {
            ImGui::PopStyleColor();
        }
        return clicked;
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
    if (idx >= 0 && idx < IM_ARRAYSIZE(kSnapModeNames)) {
        return kSnapModeNames[idx];
    }
    return kSnapModeNames[0];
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
    hasActiveInspectorEdit_ = false;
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
    hasActiveInspectorEdit_ = false;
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

void MapStudioGimmickEditor::DrawGimmickToolBar() {
    if (DrawStyledToolButton("◎ 選択/移動##ToolGimmickSelect", activeTool_ == StudioTool::GimmickSelect, kSelectBtnColor, kToolButtonHeight)) {
        SetActiveTool(StudioTool::GimmickSelect);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("● 敵##ToolPlaceEnemy", activeTool_ == StudioTool::PlaceEnemy, kEnemyBtnColor, kToolButtonHeight)) {
        SetActiveTool(StudioTool::PlaceEnemy);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("★ ボス##ToolPlaceBoss", activeTool_ == StudioTool::PlaceBoss, kBossBtnColor, kToolButtonHeight)) {
        SetActiveTool(StudioTool::PlaceBoss);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("◆ 拘束##ToolPlaceTrap", activeTool_ == StudioTool::PlaceTrap, kTrapBtnColor, kToolButtonHeight)) {
        SetActiveTool(StudioTool::PlaceTrap);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("◆ ラッシュ##ToolPlaceRushTrap", activeTool_ == StudioTool::PlaceRushTrap, kRushTrapBtnColor, kToolButtonHeight)) {
        SetActiveTool(StudioTool::PlaceRushTrap);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("✕ 消去##ToolGimmickErase", activeTool_ == StudioTool::GimmickErase, kEraseBtnColor, kToolButtonHeight)) {
        SetActiveTool(StudioTool::GimmickErase);
    }

    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    int snapIdx = static_cast<int>(snapMode_);
    ImGui::SetNextItemWidth(kSnapComboWidth);
    if (ImGui::Combo("##SnapModeCombo", &snapIdx, kSnapModeNames, IM_ARRAYSIZE(kSnapModeNames))) {
        snapMode_ = static_cast<StudioSnapMode>(snapIdx);
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("座標スナップ設定（Altキー押下で一時切替）");
    }
}

void MapStudioGimmickEditor::TrackContinuousWidgetUndo(
    const MapGrid& frameBefore,
    const char* statusText,
    StudioGimmickEditResult& outResult) {
    if (ImGui::IsItemActivated()) {
        hasActiveInspectorEdit_ = true;
        inspectorEditStartGrid_ = frameBefore;
    }
    if (ImGui::IsItemDeactivatedAfterEdit() && hasActiveInspectorEdit_) {
        outResult.commitUndo = true;
        outResult.undoBefore = std::move(inspectorEditStartGrid_);
        outResult.statusMessage = statusText;
        outResult.isStatusSuccess = true;
        hasActiveInspectorEdit_ = false;
    }
}

void MapStudioGimmickEditor::DrawSelectedEnemyInspector(
    MapGrid& mapGrid,
    int index,
    const MapGrid& frameBefore,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    auto& sp = mapGrid.enemySpawns[static_cast<size_t>(index)];

    float halfW = kZero;
    float halfH = kZero;
    ComputeMapHalfExtents(mapGrid, halfW, halfH);
    const float limitX = (std::max)(kZero, halfW - kMapEdgePadding);
    const float limitZ = (std::max)(kZero, halfH - kMapEdgePadding);

    const ImVec4 titleCol = sp.isBoss ? kBossHeaderColor : kEnemyHeaderColor;
    ImGui::TextColored(titleCol, "%s #%d", sp.isBoss ? "★ ボス出現ポイント" : "● 敵スポーン地点", index + kDisplayIndexOffset);

    if (IsBlockedByBuilding(mapGrid, sp.localPos)) {
        ImGui::TextColored(kWarningTextColor, "※ビルと重なっています（通路へ移動してください）");
    }

    // ローカル座標 X / Z
    float prevZ = sp.localPos.z;
    ImGui::DragFloat("ローカルX (m)##SpPosX", &sp.localPos.x, kPosDragSpeed, -limitX, limitX, "%.2f m");
    TrackContinuousWidgetUndo(frameBefore, "敵スポーン位置を更新しました", outResult);

    if (ImGui::DragFloat("ローカルZ (m)##SpPosZ", &sp.localPos.z, kPosDragSpeed, -limitZ, limitZ, "%.2f m")) {
        sp.triggerLocalZ += (sp.localPos.z - prevZ);
    }
    TrackContinuousWidgetUndo(frameBefore, "敵スポーン位置を更新しました", outResult);

    // プレハブ種別・ボス設定
    int prefabIdx = FindPrefabIndex(sp.prefabName);
    if (ImGui::Combo("敵プレハブ##SpPrefab", &prefabIdx, kEnemyPrefabLabels, kEnemyPrefabOptionCount)) {
        sp.prefabName = kEnemyPrefabNames[prefabIdx];
        sp.isBoss = (prefabIdx == kBossPrefabOptionIndex);
        if (sp.isBoss) {
            sp.count = kMinSpawnEnemyCount;
        }
        outResult.commitUndo = true;
        outResult.undoBefore = frameBefore;
        outResult.statusMessage = "敵プレハブを変更しました";
        outResult.isStatusSuccess = true;
    }

    if (ImGui::Checkbox("ボス属性##SpIsBoss", &sp.isBoss)) {
        sp.prefabName = sp.isBoss ? kBossSpawnPrefabName : kDefaultSpawnPrefabName;
        if (sp.isBoss) {
            sp.count = kMinSpawnEnemyCount;
        }
        outResult.commitUndo = true;
        outResult.undoBefore = frameBefore;
        outResult.statusMessage = "ボス属性を変更しました";
        outResult.isStatusSuccess = true;
    }

    // 行動アーキタイプ
    int archetype = std::clamp(sp.enemyType, kEnemyArchetypeMin, kEnemyArchetypeMax);
    if (ImGui::Combo("行動AIタイプ##SpArchetype", &archetype, kEnemyArchetypeLabels, kEnemyArchetypeOptionCount)) {
        sp.enemyType = archetype;
        outResult.commitUndo = true;
        outResult.undoBefore = frameBefore;
        outResult.statusMessage = "敵AIタイプを変更しました";
        outResult.isStatusSuccess = true;
    }

    // 同時出現数・感知半径・分散半径
    if (!sp.isBoss) {
        ImGui::SliderInt("同時出現数##SpCount", &sp.count, kMinSpawnEnemyCount, kMaxSpawnEnemyCount, "%d 体");
        TrackContinuousWidgetUndo(frameBefore, "同時出現数を更新しました", outResult);
    }

    if (ImGui::SliderFloat("感知・出現半径##SpRadius", &sp.spawnRadius, kMinSpawnRadius, kMaxSpawnRadius, "%.1f m")) {
        sp.spreadRadius = std::clamp(sp.spreadRadius, kMinSpawnSpreadRadius, sp.spawnRadius);
    }
    TrackContinuousWidgetUndo(frameBefore, "感知半径を更新しました", outResult);

    if (!sp.isBoss && sp.count > kMinSpawnEnemyCount) {
        ImGui::SliderFloat("分散半径##SpSpread", &sp.spreadRadius, kMinSpawnSpreadRadius, sp.spawnRadius, "%.1f m");
        TrackContinuousWidgetUndo(frameBefore, "分散半径を更新しました", outResult);
    }

    // 出現トリガー方式
    if (ImGui::Checkbox("円形エリア侵入で出現##SpCircleTrig", &sp.useCircleTrigger)) {
        outResult.commitUndo = true;
        outResult.undoBefore = frameBefore;
        outResult.statusMessage = "出現トリガー方式を変更しました";
        outResult.isStatusSuccess = true;
    }

    if (sp.useCircleTrigger) {
        ImGui::DragFloat("感知マージン##SpMargin", &sp.triggerMarginRadius, kRadiusDragSpeed, kMinSpawnTriggerMargin, kMaxSpawnTriggerMargin, "%.1f m");
        TrackContinuousWidgetUndo(frameBefore, "感知マージンを更新しました", outResult);
    } else {
        ImGui::DragFloat("トリガーローカルZ##SpTrigZ", &sp.triggerLocalZ, kPosDragSpeed, -kMinTriggerLocalZOffset, kMinTriggerLocalZOffset, "%.1f m");
        TrackContinuousWidgetUndo(frameBefore, "トリガーZを更新しました", outResult);
        if (ImGui::SmallButton("25m手前に揃える##AlignSpTrigZ")) {
            sp.triggerLocalZ = sp.localPos.z - kDefaultSpawnTriggerAhead;
            outResult.commitUndo = true;
            outResult.undoBefore = frameBefore;
            outResult.statusMessage = "トリガー位置を25m手前に揃えました";
            outResult.isStatusSuccess = true;
        }
    }

    // 操作ボタン群
    ImGui::Spacing();
    if (ImGui::Button("カメラ注視##FocusSelectedSp")) {
        outResult.requestCameraFocus = true;
        outResult.cameraFocusPos = sp.localPos;
    }
    ImGui::SameLine();
    if (ImGui::Button("複製##DupSelectedSp")) {
        DuplicateSelectedGimmick(mapGrid, selection, outResult);
        return;
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
    if (ImGui::Button("削除##DelSelectedSp")) {
        DeleteSelectedGimmick(mapGrid, selection, outResult);
    }
    ImGui::PopStyleColor();
}

void MapStudioGimmickEditor::DrawSelectedTrapInspector(
    MapGrid& mapGrid,
    int index,
    const MapGrid& frameBefore,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    auto& trap = mapGrid.restraintTraps[static_cast<size_t>(index)];

    float halfW = kZero;
    float halfH = kZero;
    ComputeMapHalfExtents(mapGrid, halfW, halfH);
    const float limitX = (std::max)(kZero, halfW - kMapEdgePadding);
    const float limitZ = (std::max)(kZero, halfH - kMapEdgePadding);

    const ImVec4 titleCol = trap.triggerRush ? kRushHeaderColor : kTrapHeaderColor;
    ImGui::TextColored(titleCol, "%s #%d", trap.triggerRush ? "◆ 拘束ラッシュトラップ" : "◆ 拘束停止円トラップ", index + kDisplayIndexOffset);

    if (IsBlockedByBuilding(mapGrid, trap.localPos)) {
        ImGui::TextColored(kWarningTextColor, "※ビルと重なっています（通路へ移動してください）");
    }

    ImGui::DragFloat("ローカルX (m)##TrapPosX", &trap.localPos.x, kPosDragSpeed, -limitX, limitX, "%.2f m");
    TrackContinuousWidgetUndo(frameBefore, "トラップ位置を更新しました", outResult);

    ImGui::DragFloat("ローカルZ (m)##TrapPosZ", &trap.localPos.z, kPosDragSpeed, -limitZ, limitZ, "%.2f m");
    TrackContinuousWidgetUndo(frameBefore, "トラップ位置を更新しました", outResult);

    ImGui::SliderFloat("トラップ半径##TrapRad", &trap.trapRadius, kMinTrapRadius, kMaxTrapRadius, "%.1f m");
    TrackContinuousWidgetUndo(frameBefore, "トラップ半径を更新しました", outResult);

    if (ImGui::Checkbox("360度エネミーラッシュ連動##TrapRushToggle", &trap.triggerRush)) {
        outResult.commitUndo = true;
        outResult.undoBefore = frameBefore;
        outResult.statusMessage = "ラッシュ連動設定を変更しました";
        outResult.isStatusSuccess = true;
    }

    if (trap.triggerRush) {
        ImGui::SliderInt("ラッシュ敵数##TrapRushCount", &trap.rushEnemyCount, kMinTrapRushCount, kMaxTrapRushCount, "%d 体");
        TrackContinuousWidgetUndo(frameBefore, "ラッシュ敵数を更新しました", outResult);

        if (ImGui::Checkbox("敵数から拘束時間を自動算出##TrapAutoDur", &trap.autoCalcDuration)) {
            outResult.commitUndo = true;
            outResult.undoBefore = frameBefore;
            outResult.statusMessage = "拘束時間算出モードを変更しました";
            outResult.isStatusSuccess = true;
        }

        if (trap.autoCalcDuration) {
            ImGui::SliderFloat("敵1体あたり秒数##TrapDurPerEnemy", &trap.durationPerEnemySec, kMinTrapDurationPerEnemySec, kMaxTrapDurationPerEnemySec, "%.1f 秒/体");
            TrackContinuousWidgetUndo(frameBefore, "敵1体あたり拘束時間を更新しました", outResult);
            ImGui::TextDisabled("実効拘束時間: %.1f 秒 (%d体 × %.1f秒)",
                ComputeEffectiveTrapDuration(trap), trap.rushEnemyCount, trap.durationPerEnemySec);
        } else {
            ImGui::SliderFloat("固定拘束時間##TrapFixedDur", &trap.restraintDurationSec, kMinTrapDurationSec, kMaxTrapDurationSec, "%.1f 秒");
            TrackContinuousWidgetUndo(frameBefore, "拘束時間を更新しました", outResult);
        }
    } else {
        ImGui::SliderFloat("拘束時間##TrapManualDur", &trap.restraintDurationSec, kMinTrapDurationSec, kMaxTrapDurationSec, "%.1f 秒");
        TrackContinuousWidgetUndo(frameBefore, "拘束時間を更新しました", outResult);
    }

    ImGui::Spacing();
    if (ImGui::Button("カメラ注視##FocusSelectedTrap")) {
        outResult.requestCameraFocus = true;
        outResult.cameraFocusPos = trap.localPos;
    }
    ImGui::SameLine();
    if (ImGui::Button("複製##DupSelectedTrap")) {
        DuplicateSelectedGimmick(mapGrid, selection, outResult);
        return;
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
    if (ImGui::Button("削除##DelSelectedTrap")) {
        DeleteSelectedGimmick(mapGrid, selection, outResult);
    }
    ImGui::PopStyleColor();
}

void MapStudioGimmickEditor::DrawPlacementDefaultsInspector() {
    if (!ImGui::CollapsingHeader("配置デフォルト設定 (Placement Defaults)")) {
        return;
    }

    ImGui::Indent(kInspectorIndent);

    int snapIdx = static_cast<int>(snapMode_);
    if (ImGui::Combo("スナップ間隔##InspectorSnap", &snapIdx, kSnapModeNames, IM_ARRAYSIZE(kSnapModeNames))) {
        snapMode_ = static_cast<StudioSnapMode>(snapIdx);
    }

    ImGui::Separator();
    ImGui::TextColored(kEnemyHeaderColor, "通常敵スポーン既定値");
    int prefabIdx = FindPrefabIndex(enemyTemplate_.prefabName);
    if (ImGui::Combo("プレハブ##DefSpPrefab", &prefabIdx, kEnemyPrefabLabels, kBossPrefabOptionIndex)) {
        enemyTemplate_.prefabName = kEnemyPrefabNames[prefabIdx];
    }
    ImGui::Combo("AIタイプ##DefSpType", &enemyTemplate_.enemyType, kEnemyArchetypeLabels, kEnemyArchetypeOptionCount);
    ImGui::SliderInt("出現数##DefSpCount", &enemyTemplate_.count, kMinSpawnEnemyCount, kMaxSpawnEnemyCount, "%d 体");
    if (ImGui::SliderFloat("感知半径##DefSpRadius", &enemyTemplate_.spawnRadius, kMinSpawnRadius, kMaxSpawnRadius, "%.1f m")) {
        enemyTemplate_.spreadRadius = std::clamp(enemyTemplate_.spreadRadius, kMinSpawnSpreadRadius, enemyTemplate_.spawnRadius);
    }

    ImGui::Separator();
    ImGui::TextColored(kTrapHeaderColor, "拘束・ラッシュトラップ既定値");
    ImGui::SliderFloat("拘束トラップ半径##DefTrapRad", &trapTemplate_.trapRadius, kMinTrapRadius, kMaxTrapRadius, "%.1f m");
    ImGui::SliderFloat("拘束時間##DefTrapDur", &trapTemplate_.restraintDurationSec, kMinTrapDurationSec, kMaxTrapDurationSec, "%.1f 秒");
    ImGui::SliderFloat("ラッシュ半径##DefRushRad", &rushTrapTemplate_.trapRadius, kMinTrapRadius, kMaxTrapRadius, "%.1f m");
    ImGui::SliderInt("ラッシュ敵数##DefRushCnt", &rushTrapTemplate_.rushEnemyCount, kMinTrapRushCount, kMaxTrapRushCount, "%d 体");

    ImGui::Unindent(kInspectorIndent);
}

void MapStudioGimmickEditor::DrawGimmickListInspector(
    MapGrid& mapGrid,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    char headerBuf[kLabelBufferSize];
    snprintf(headerBuf, sizeof(headerBuf), "配置ギミック一覧 (敵:%zu / トラップ:%zu)###GimmickListHeader",
        mapGrid.enemySpawns.size(), mapGrid.restraintTraps.size());

    if (!ImGui::CollapsingHeader(headerBuf, ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::Indent(kInspectorIndent);

    int filterVal = static_cast<int>(listFilter_);
    ImGui::RadioButton("すべて##ListAll", &filterVal, static_cast<int>(ListFilter::All));
    ImGui::SameLine();
    ImGui::RadioButton("敵##ListEnemy", &filterVal, static_cast<int>(ListFilter::EnemySpawns));
    ImGui::SameLine();
    ImGui::RadioButton("トラップ##ListTrap", &filterVal, static_cast<int>(ListFilter::RestraintTraps));
    listFilter_ = static_cast<ListFilter>(filterVal);

    StudioGimmickSelection pendingDelete{};
    ImGui::BeginChild("StudioGimmickListChild", ImVec2(kZero, kListChildHeight), true);

    char rowBuf[kLabelBufferSize];
    int shownCount = 0;

    if (listFilter_ == ListFilter::All || listFilter_ == ListFilter::EnemySpawns) {
        for (size_t i = 0; i < mapGrid.enemySpawns.size(); ++i) {
            const auto& sp = mapGrid.enemySpawns[i];
            ++shownCount;
            const bool isSelected = (selection.kind == StudioGimmickKind::EnemySpawn && selection.index == static_cast<int>(i));

            ImGui::PushID(static_cast<int>(i));
            if (sp.isBoss) {
                snprintf(rowBuf, sizeof(rowBuf), "[BOSS #%zu] (%.1f, %.1f) R=%.1f",
                    i + kDisplayIndexOffset, sp.localPos.x, sp.localPos.z, sp.spawnRadius);
            } else {
                snprintf(rowBuf, sizeof(rowBuf), "[敵 #%zu] %s x%d (%.1f, %.1f)",
                    i + kDisplayIndexOffset, sp.prefabName.c_str(), sp.count, sp.localPos.x, sp.localPos.z);
            }

            if (ImGui::Selectable(rowBuf, isSelected, ImGuiSelectableFlags_AllowOverlap)) {
                selection.kind = StudioGimmickKind::EnemySpawn;
                selection.index = static_cast<int>(i);
                outResult.requestCameraFocus = true;
                outResult.cameraFocusPos = sp.localPos;
            }
            const float deleteButtonPosX = (std::max)(kZero, ImGui::GetWindowContentRegionMax().x - kRowDeleteButtonOffsetX);
            ImGui::SameLine(deleteButtonPosX);
            ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
            if (ImGui::SmallButton("×##DelRowSp")) {
                pendingDelete = { StudioGimmickKind::EnemySpawn, static_cast<int>(i) };
            }
            ImGui::PopStyleColor();
            ImGui::PopID();
        }
    }

    if (listFilter_ == ListFilter::All || listFilter_ == ListFilter::RestraintTraps) {
        for (size_t i = 0; i < mapGrid.restraintTraps.size(); ++i) {
            const auto& trap = mapGrid.restraintTraps[i];
            ++shownCount;
            const bool isSelected = (selection.kind == StudioGimmickKind::RestraintTrap && selection.index == static_cast<int>(i));

            ImGui::PushID(static_cast<int>(i) + kTrapListIdOffset);
            if (trap.triggerRush) {
                snprintf(rowBuf, sizeof(rowBuf), "[RUSH #%zu] x%d (%.1f, %.1f) R=%.1f",
                    i + kDisplayIndexOffset, trap.rushEnemyCount, trap.localPos.x, trap.localPos.z, trap.trapRadius);
            } else {
                snprintf(rowBuf, sizeof(rowBuf), "[TRAP #%zu] %.1fs (%.1f, %.1f) R=%.1f",
                    i + kDisplayIndexOffset, ComputeEffectiveTrapDuration(trap), trap.localPos.x, trap.localPos.z, trap.trapRadius);
            }

            if (ImGui::Selectable(rowBuf, isSelected, ImGuiSelectableFlags_AllowOverlap)) {
                selection.kind = StudioGimmickKind::RestraintTrap;
                selection.index = static_cast<int>(i);
                outResult.requestCameraFocus = true;
                outResult.cameraFocusPos = trap.localPos;
            }
            const float deleteButtonPosX = (std::max)(kZero, ImGui::GetWindowContentRegionMax().x - kRowDeleteButtonOffsetX);
            ImGui::SameLine(deleteButtonPosX);
            ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
            if (ImGui::SmallButton("×##DelRowTrap")) {
                pendingDelete = { StudioGimmickKind::RestraintTrap, static_cast<int>(i) };
            }
            ImGui::PopStyleColor();
            ImGui::PopID();
        }
    }

    if (shownCount == 0) {
        ImGui::TextDisabled("ギミックはまだ配置されていません。\n下部の配置ツールで3Dマップ上をクリックしてください。");
    }

    ImGui::EndChild();

    if (pendingDelete.IsValid()) {
        StudioGimmickSelection target = pendingDelete;
        DeleteSelectedGimmick(mapGrid, target, outResult);
        if (selection == pendingDelete) {
            selection.Clear();
        } else {
            ValidateSelection(mapGrid, selection);
        }
    }

    ImGui::Unindent(kInspectorIndent);
}

void MapStudioGimmickEditor::DrawInspectorSection(
    MapGrid& mapGrid,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    ValidateSelection(mapGrid, selection);
    const MapGrid frameBefore = mapGrid;

    if (ImGui::CollapsingHeader("ギミック編集 (Stage Gimmick)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent(kInspectorIndent);

        if (selection.kind == StudioGimmickKind::EnemySpawn) {
            DrawSelectedEnemyInspector(mapGrid, selection.index, frameBefore, selection, outResult);
        } else if (selection.kind == StudioGimmickKind::RestraintTrap) {
            DrawSelectedTrapInspector(mapGrid, selection.index, frameBefore, selection, outResult);
        } else {
            ImGui::TextDisabled("未選択です。");
            ImGui::TextDisabled("・配置ツール: 3Dマップ上をクリックで追加");
            ImGui::TextDisabled("・選択/移動ツール: クリック選択＆ドラッグ移動");
            ImGui::TextDisabled("・Deleteキー: 選択中ギミックを削除");
        }

        ImGui::Unindent(kInspectorIndent);
    }

    DrawPlacementDefaultsInspector();
    DrawGimmickListInspector(mapGrid, selection, outResult);
}

#endif // _USEIMGUI
