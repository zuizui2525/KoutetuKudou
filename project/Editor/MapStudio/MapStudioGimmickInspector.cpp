#ifdef _USEIMGUI
#include "Editor/MapStudio/MapStudioGimmickInspector.h"
#include <imgui.h>
#include <algorithm>
#include <cstdio>

namespace {
    constexpr float kHalfFactor = 0.5f;
    constexpr float kInspectorIndent = 8.0f;
    constexpr float kMinTriggerLocalZOffset = 1000.0f;
    constexpr int kDisplayIndexOffset = 1;
    constexpr int kMinRushDurationEnemyCount = 1;
    constexpr int kTrapListIdOffset = 10000;
    constexpr float kRowDeleteButtonOffsetX = 28.0f;

    // ツールボタンハイライトカラー
    constexpr ImVec4 kSelectBtnColor   = { 0.22f, 0.56f, 0.85f, 1.0f };
    constexpr ImVec4 kEnemyBtnColor    = { 0.82f, 0.44f, 0.14f, 1.0f };
    constexpr ImVec4 kBossBtnColor     = { 0.68f, 0.20f, 0.82f, 1.0f };
    constexpr ImVec4 kTrapBtnColor     = { 0.56f, 0.22f, 0.78f, 1.0f };
    constexpr ImVec4 kRushTrapBtnColor = { 0.82f, 0.18f, 0.45f, 1.0f };
    constexpr ImVec4 kEraseBtnColor    = { 0.78f, 0.22f, 0.22f, 1.0f };
    constexpr ImVec4 kDeleteBtnColor   = { 0.72f, 0.20f, 0.22f, 1.0f };

    // バッジ・見出しカラー
    constexpr ImVec4 kEnemyHeaderColor = { 1.00f, 0.65f, 0.25f, 1.0f };
    constexpr ImVec4 kBossHeaderColor  = { 0.96f, 0.40f, 1.00f, 1.0f };
    constexpr ImVec4 kTrapHeaderColor  = { 0.84f, 0.48f, 1.00f, 1.0f };
    constexpr ImVec4 kRushHeaderColor  = { 1.00f, 0.35f, 0.58f, 1.0f };
    constexpr ImVec4 kWarningTextColor = { 1.00f, 0.38f, 0.38f, 1.0f };

    constexpr const char* kEnemyPrefabLabels[] = {
        "Enemy (通常敵 - 橙)",
        "FastEnemy (俊足/突撃 - 水色)",
        "Shooter (遠距離/射撃 - 緑)",
        "HeavyEnemy (大型/重装 - 赤)",
        "BomberEnemy (遠距離爆弾投擲 - 黄橙)",
        "BossEnemy (ボス敵 - 紫)"
    };

    constexpr const char* kEnemyPrefabNames[] = {
        "Enemy",
        "FastEnemy",
        "Shooter",
        "HeavyEnemy",
        "BomberEnemy",
        "BossEnemy"
    };

    constexpr int kEnemyPrefabOptionCount = static_cast<int>(sizeof(kEnemyPrefabNames) / sizeof(kEnemyPrefabNames[0]));
    constexpr int kBossPrefabOptionIndex = kEnemyPrefabOptionCount - 1;

    constexpr const char* kEnemyArchetypeLabels[] = {
        "0: ParallelChaser (横並走＆前方強襲)",
        "1: Ambush (定点待ち伏せ)",
        "2: FlyBy (突撃すれ違い)",
        "3: RushSurround (包囲ラッシュ)",
        "4: HeavyPursuer (大型重装追跡)",
        "5: Bomber (遠距離爆弾投擲)"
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
        outHalfW = static_cast<float>(mapGrid.width) * mapGrid.tileSize * kHalfFactor;
        outHalfH = static_cast<float>(mapGrid.height) * mapGrid.tileSize * kHalfFactor;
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

void MapStudioGimmickInspector::DrawGimmickToolBar(MapStudioGimmickEditor& editor) {
    const StudioTool activeTool = editor.GetActiveTool();

    if (DrawStyledToolButton("◎ 選択/移動##ToolGimmickSelect", activeTool == StudioTool::GimmickSelect, kSelectBtnColor, kToolButtonHeight)) {
        editor.SetActiveTool(StudioTool::GimmickSelect);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("● 敵##ToolPlaceEnemy", activeTool == StudioTool::PlaceEnemy, kEnemyBtnColor, kToolButtonHeight)) {
        editor.SetActiveTool(StudioTool::PlaceEnemy);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("★ ボス##ToolPlaceBoss", activeTool == StudioTool::PlaceBoss, kBossBtnColor, kToolButtonHeight)) {
        editor.SetActiveTool(StudioTool::PlaceBoss);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("◆ 拘束##ToolPlaceTrap", activeTool == StudioTool::PlaceTrap, kTrapBtnColor, kToolButtonHeight)) {
        editor.SetActiveTool(StudioTool::PlaceTrap);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("◆ ラッシュ##ToolPlaceRushTrap", activeTool == StudioTool::PlaceRushTrap, kRushTrapBtnColor, kToolButtonHeight)) {
        editor.SetActiveTool(StudioTool::PlaceRushTrap);
    }
    ImGui::SameLine();
    if (DrawStyledToolButton("✕ 消去##ToolGimmickErase", activeTool == StudioTool::GimmickErase, kEraseBtnColor, kToolButtonHeight)) {
        editor.SetActiveTool(StudioTool::GimmickErase);
    }

    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    int snapCount = 0;
    const char* const* snapNames = MapStudioGimmickEditor::GetSnapModeNames(snapCount);
    int snapIdx = static_cast<int>(editor.GetSnapMode());
    ImGui::SetNextItemWidth(kSnapComboWidth);
    if (ImGui::Combo("##SnapModeCombo", &snapIdx, snapNames, snapCount)) {
        editor.SetSnapMode(static_cast<StudioSnapMode>(snapIdx));
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("座標スナップ設定（Altキー押下で一時切替）");
    }
}

void MapStudioGimmickInspector::TrackContinuousWidgetUndo(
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

void MapStudioGimmickInspector::DrawSelectedEnemyInspector(
    MapStudioGimmickEditor& editor,
    MapGrid& mapGrid,
    int index,
    const MapGrid& frameBefore,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    auto& sp = mapGrid.enemySpawns[static_cast<size_t>(index)];

    float halfW = kZero;
    float halfH = kZero;
    ComputeMapHalfExtents(mapGrid, halfW, halfH);
    const float limitX = (std::max)(kZero, halfW - MapStudioGimmickEditor::kMapEdgePadding);
    const float limitZ = (std::max)(kZero, halfH - MapStudioGimmickEditor::kMapEdgePadding);

    const ImVec4 titleCol = sp.isBoss ? kBossHeaderColor : kEnemyHeaderColor;
    ImGui::TextColored(titleCol, "%s #%d", sp.isBoss ? "★ ボス出現ポイント" : "● 敵スポーン地点", index + kDisplayIndexOffset);

    if (editor.IsBlockedByBuilding(mapGrid, sp.localPos)) {
        ImGui::TextColored(kWarningTextColor, "※ビルと重なっています（通路へ移動してください）");
    }

    const float prevZ = sp.localPos.z;
    ImGui::DragFloat("ローカルX (m)##SpPosX", &sp.localPos.x, kPosDragSpeed, -limitX, limitX, "%.2f m");
    TrackContinuousWidgetUndo(frameBefore, "敵スポーン位置を更新しました", outResult);

    if (ImGui::DragFloat("ローカルZ (m)##SpPosZ", &sp.localPos.z, kPosDragSpeed, -limitZ, limitZ, "%.2f m")) {
        sp.triggerLocalZ += (sp.localPos.z - prevZ);
    }
    TrackContinuousWidgetUndo(frameBefore, "敵スポーン位置を更新しました", outResult);

    int prefabIdx = FindPrefabIndex(sp.prefabName);
    if (ImGui::Combo("敵プレハブ##SpPrefab", &prefabIdx, kEnemyPrefabLabels, kEnemyPrefabOptionCount)) {
        sp.prefabName = kEnemyPrefabNames[prefabIdx];
        sp.isBoss = (prefabIdx == kBossPrefabOptionIndex);
        if (sp.isBoss) {
            sp.count = kMinSpawnEnemyCount;
        } else if (sp.prefabName == kHeavySpawnPrefabName) {
            sp.enemyType = kEnemyArchetypeHeavyPursuer;
        } else if (sp.prefabName == kFastSpawnPrefabName) {
            sp.enemyType = kEnemyArchetypeFlyBy;
        } else if (sp.prefabName == kShooterSpawnPrefabName) {
            sp.enemyType = kEnemyArchetypeAmbush;
        } else if (sp.prefabName == kBomberSpawnPrefabName) {
            sp.enemyType = kEnemyArchetypeBomber;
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

    int archetype = std::clamp(sp.enemyType, kEnemyArchetypeMin, kEnemyArchetypeMax);
    if (ImGui::Combo("行動AIタイプ##SpArchetype", &archetype, kEnemyArchetypeLabels, kEnemyArchetypeOptionCount)) {
        sp.enemyType = archetype;
        outResult.commitUndo = true;
        outResult.undoBefore = frameBefore;
        outResult.statusMessage = "敵AIタイプを変更しました";
        outResult.isStatusSuccess = true;
    }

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

    if (ImGui::Checkbox("円形エリア侵入で出現##SpCircleTrig", &sp.useCircleTrigger)) {
        outResult.commitUndo = true;
        outResult.undoBefore = frameBefore;
        outResult.statusMessage = "出現トリガー方式を変更しました";
        outResult.isStatusSuccess = true;
    }

    if (sp.useCircleTrigger) {
        ImGui::DragFloat(
            "感知マージン##SpMargin", &sp.triggerMarginRadius,
            kRadiusDragSpeed, kMinSpawnTriggerMargin, kMaxSpawnTriggerMargin, "%.1f m");
        TrackContinuousWidgetUndo(frameBefore, "感知マージンを更新しました", outResult);
    } else {
        ImGui::DragFloat(
            "トリガーローカルZ##SpTrigZ", &sp.triggerLocalZ,
            kPosDragSpeed, -kMinTriggerLocalZOffset, kMinTriggerLocalZOffset, "%.1f m");
        TrackContinuousWidgetUndo(frameBefore, "トリガーZを更新しました", outResult);
        if (ImGui::SmallButton("25m手前に揃える##AlignSpTrigZ")) {
            sp.triggerLocalZ = sp.localPos.z - kDefaultSpawnTriggerAhead;
            outResult.commitUndo = true;
            outResult.undoBefore = frameBefore;
            outResult.statusMessage = "トリガー位置を25m手前に揃えました";
            outResult.isStatusSuccess = true;
        }
    }

    ImGui::Spacing();
    if (ImGui::Button("カメラ注視##FocusSelectedSp")) {
        outResult.requestCameraFocus = true;
        outResult.cameraFocusPos = sp.localPos;
    }
    ImGui::SameLine();
    if (ImGui::Button("複製##DupSelectedSp")) {
        editor.DuplicateSelectedGimmick(mapGrid, selection, outResult);
        return;
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
    if (ImGui::Button("削除##DelSelectedSp")) {
        hasActiveInspectorEdit_ = false;
        editor.DeleteSelectedGimmick(mapGrid, selection, outResult);
    }
    ImGui::PopStyleColor();
}

void MapStudioGimmickInspector::DrawSelectedTrapInspector(
    MapStudioGimmickEditor& editor,
    MapGrid& mapGrid,
    int index,
    const MapGrid& frameBefore,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    auto& trap = mapGrid.restraintTraps[static_cast<size_t>(index)];

    float halfW = kZero;
    float halfH = kZero;
    ComputeMapHalfExtents(mapGrid, halfW, halfH);
    const float limitX = (std::max)(kZero, halfW - MapStudioGimmickEditor::kMapEdgePadding);
    const float limitZ = (std::max)(kZero, halfH - MapStudioGimmickEditor::kMapEdgePadding);

    const ImVec4 titleCol = trap.triggerRush ? kRushHeaderColor : kTrapHeaderColor;
    ImGui::TextColored(titleCol, "%s #%d", trap.triggerRush ? "◆ 拘束ラッシュトラップ" : "◆ 拘束停止円トラップ", index + kDisplayIndexOffset);

    if (editor.IsBlockedByBuilding(mapGrid, trap.localPos)) {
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
            ImGui::SliderFloat(
                "敵1体あたり秒数##TrapDurPerEnemy", &trap.durationPerEnemySec,
                kMinTrapDurationPerEnemySec, kMaxTrapDurationPerEnemySec, "%.1f 秒/体");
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
        editor.DuplicateSelectedGimmick(mapGrid, selection, outResult);
        return;
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
    if (ImGui::Button("削除##DelSelectedTrap")) {
        hasActiveInspectorEdit_ = false;
        editor.DeleteSelectedGimmick(mapGrid, selection, outResult);
    }
    ImGui::PopStyleColor();
}

void MapStudioGimmickInspector::DrawPlacementDefaultsInspector(MapStudioGimmickEditor& editor) {
    if (!ImGui::CollapsingHeader("配置デフォルト設定 (Placement Defaults)")) {
        return;
    }

    ImGui::Indent(kInspectorIndent);

    int snapCount = 0;
    const char* const* snapNames = MapStudioGimmickEditor::GetSnapModeNames(snapCount);
    int snapIdx = static_cast<int>(editor.GetSnapMode());
    if (ImGui::Combo("スナップ間隔##InspectorSnap", &snapIdx, snapNames, snapCount)) {
        editor.SetSnapMode(static_cast<StudioSnapMode>(snapIdx));
    }

    auto& enemyTemplate = editor.GetEnemyTemplate();
    auto& trapTemplate = editor.GetTrapTemplate();
    auto& rushTrapTemplate = editor.GetRushTrapTemplate();

    ImGui::Separator();
    ImGui::TextColored(kEnemyHeaderColor, "通常敵スポーン既定値");
    int prefabIdx = FindPrefabIndex(enemyTemplate.prefabName);
    if (ImGui::Combo("プレハブ##DefSpPrefab", &prefabIdx, kEnemyPrefabLabels, kBossPrefabOptionIndex)) {
        enemyTemplate.prefabName = kEnemyPrefabNames[prefabIdx];
    }
    ImGui::Combo("AIタイプ##DefSpType", &enemyTemplate.enemyType, kEnemyArchetypeLabels, kEnemyArchetypeOptionCount);
    ImGui::SliderInt("出現数##DefSpCount", &enemyTemplate.count, kMinSpawnEnemyCount, kMaxSpawnEnemyCount, "%d 体");
    if (ImGui::SliderFloat("感知半径##DefSpRadius", &enemyTemplate.spawnRadius, kMinSpawnRadius, kMaxSpawnRadius, "%.1f m")) {
        enemyTemplate.spreadRadius = std::clamp(enemyTemplate.spreadRadius, kMinSpawnSpreadRadius, enemyTemplate.spawnRadius);
    }

    ImGui::Separator();
    ImGui::TextColored(kTrapHeaderColor, "拘束・ラッシュトラップ既定値");
    ImGui::SliderFloat("拘束トラップ半径##DefTrapRad", &trapTemplate.trapRadius, kMinTrapRadius, kMaxTrapRadius, "%.1f m");
    ImGui::SliderFloat("拘束時間##DefTrapDur", &trapTemplate.restraintDurationSec, kMinTrapDurationSec, kMaxTrapDurationSec, "%.1f 秒");
    ImGui::SliderFloat("ラッシュ半径##DefRushRad", &rushTrapTemplate.trapRadius, kMinTrapRadius, kMaxTrapRadius, "%.1f m");
    ImGui::SliderInt("ラッシュ敵数##DefRushCnt", &rushTrapTemplate.rushEnemyCount, kMinTrapRushCount, kMaxTrapRushCount, "%d 体");

    ImGui::Unindent(kInspectorIndent);
}

void MapStudioGimmickInspector::DrawGimmickListInspector(
    MapStudioGimmickEditor& editor,
    MapGrid& mapGrid,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    char headerBuf[kLabelBufferSize];
    std::snprintf(headerBuf, sizeof(headerBuf), "配置ギミック一覧 (敵:%zu / トラップ:%zu)###GimmickListHeader",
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
                std::snprintf(rowBuf, sizeof(rowBuf), "[BOSS #%zu] (%.1f, %.1f) R=%.1f",
                    i + kDisplayIndexOffset, sp.localPos.x, sp.localPos.z, sp.spawnRadius);
            } else {
                std::snprintf(rowBuf, sizeof(rowBuf), "[敵 #%zu] %s x%d (%.1f, %.1f)",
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
                std::snprintf(rowBuf, sizeof(rowBuf), "[RUSH #%zu] x%d (%.1f, %.1f) R=%.1f",
                    i + kDisplayIndexOffset, trap.rushEnemyCount, trap.localPos.x, trap.localPos.z, trap.trapRadius);
            } else {
                std::snprintf(rowBuf, sizeof(rowBuf), "[TRAP #%zu] %.1fs (%.1f, %.1f) R=%.1f",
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
        hasActiveInspectorEdit_ = false;
        editor.DeleteSelectedGimmick(mapGrid, target, outResult);
        if (selection == pendingDelete) {
            selection.Clear();
        } else {
            MapStudioGimmickEditor::ValidateSelection(mapGrid, selection);
        }
    }

    ImGui::Unindent(kInspectorIndent);
}

void MapStudioGimmickInspector::DrawInspectorSection(
    MapStudioGimmickEditor& editor,
    MapGrid& mapGrid,
    StudioGimmickSelection& selection,
    StudioGimmickEditResult& outResult) {
    MapStudioGimmickEditor::ValidateSelection(mapGrid, selection);
    const MapGrid frameBefore = mapGrid;

    if (ImGui::CollapsingHeader("ギミック編集 (Stage Gimmick)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent(kInspectorIndent);

        if (selection.kind == StudioGimmickKind::EnemySpawn) {
            DrawSelectedEnemyInspector(editor, mapGrid, selection.index, frameBefore, selection, outResult);
        } else if (selection.kind == StudioGimmickKind::RestraintTrap) {
            DrawSelectedTrapInspector(editor, mapGrid, selection.index, frameBefore, selection, outResult);
        } else {
            ImGui::TextDisabled("未選択です。");
            ImGui::TextDisabled("・配置ツール: 3Dマップ上をクリックで追加");
            ImGui::TextDisabled("・選択/移動ツール: クリック選択＆ドラッグ移動");
            ImGui::TextDisabled("・Deleteキー: 選択中ギミックを削除");
        }

        ImGui::Unindent(kInspectorIndent);
    }

    DrawPlacementDefaultsInspector(editor);
    DrawGimmickListInspector(editor, mapGrid, selection, outResult);
}

#endif // _USEIMGUI
