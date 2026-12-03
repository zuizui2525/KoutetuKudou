#pragma once
#ifdef _USEIMGUI

#include "Editor/MapStudio/MapStudioGimmickEditor.h"
#include "Scripts/Stage/MapData.h"

/// <summary>
/// MapStudio のギミック関連 ImGui UI（コントロールバーのギミックツール行、
/// 選択中敵スポーン／拘束トラップ詳細インスペクター、配置デフォルト設定、配置一覧）を担当する専用ビューモジュール。
/// </summary>
class MapStudioGimmickInspector {
public:
    MapStudioGimmickInspector() = default;
    ~MapStudioGimmickInspector() = default;

    /// <summary>
    /// 進行中のインスペクター連続編集状態をリセットします（ファイル読込・Undo/Redo 時）。
    /// </summary>
    void ResetEditState() { hasActiveInspectorEdit_ = false; }

    /// <summary>
    /// 下部コントロールバーのギミック編集ツール行およびスナップ切替コンボを描画します。
    /// </summary>
    void DrawGimmickToolBar(MapStudioGimmickEditor& editor);

    /// <summary>
    /// 右ペインインスペクターのギミック詳細編集・配置デフォルト設定・配置一覧を描画します。
    /// </summary>
    void DrawInspectorSection(
        MapStudioGimmickEditor& editor,
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

private:
    enum class ListFilter {
        All = 0,
        EnemySpawns = 1,
        RestraintTraps = 2
    };

    void DrawSelectedEnemyInspector(
        MapStudioGimmickEditor& editor,
        MapGrid& mapGrid,
        int index,
        const MapGrid& frameBefore,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    void DrawSelectedTrapInspector(
        MapStudioGimmickEditor& editor,
        MapGrid& mapGrid,
        int index,
        const MapGrid& frameBefore,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    void DrawPlacementDefaultsInspector(MapStudioGimmickEditor& editor);

    void DrawGimmickListInspector(
        MapStudioGimmickEditor& editor,
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    void TrackContinuousWidgetUndo(
        const MapGrid& frameBefore,
        const char* statusText,
        StudioGimmickEditResult& outResult);

private:
    static constexpr float kZero = 0.0f;
    static constexpr float kPosDragSpeed = 0.1f;
    static constexpr float kRadiusDragSpeed = 0.1f;
    static constexpr float kListChildHeight = 190.0f;
    static constexpr float kToolButtonHeight = 24.0f;
    static constexpr float kSnapComboWidth = 112.0f;
    static constexpr size_t kLabelBufferSize = 96;

    ListFilter listFilter_ = ListFilter::All;

    // インスペクター連続編集（ドラッグ・スライダー）の 1 ステップ集約用状態
    bool hasActiveInspectorEdit_ = false;
    MapGrid inspectorEditStartGrid_{};
};

#endif // _USEIMGUI
