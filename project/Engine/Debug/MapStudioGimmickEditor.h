#pragma once
#ifdef _USEIMGUI

#include "Engine/Debug/MapStudioGimmickRenderer.h"
#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapData.h"
#include <string>

/// <summary>
/// MapStudio で使用する統合編集ツール種別（ビル編集・ギミック編集）
/// </summary>
enum class StudioTool {
    BuildingPlace = 0,
    BuildingErase = 1,
    GimmickSelect = 2,
    PlaceEnemy = 3,
    PlaceBoss = 4,
    PlaceTrap = 5,
    PlaceRushTrap = 6,
    GimmickErase = 7
};

/// <summary>
/// ギミック配置・移動時の座標スナップモード
/// </summary>
enum class StudioSnapMode {
    Free = 0,
    Step05m = 1,
    Step10m = 2,
    Step20m = 3,
    TileCenter = 4
};

/// <summary>
/// MapStudioGimmickEditor の操作結果（Undo コミット要求・ステータス通知・カメラ注視要求）
/// </summary>
struct StudioGimmickEditResult {
    bool commitUndo = false;
    MapGrid undoBefore{};
    std::string statusMessage{};
    bool isStatusSuccess = true;
    bool requestCameraFocus = false;
    Vector3 cameraFocusPos = { 0.0f, 0.0f, 0.0f };
};

/// <summary>
/// MapStudio 3D ビューポートにおけるステージギミック（敵スポーン・ボス・拘束トラップ・ラッシュ）の
/// ツール状態管理、自由座標／スナップ計算、配置・選択・ドラッグ移動・消去、および詳細インスペクター UI を担当するモジュール
/// </summary>
class MapStudioGimmickEditor {
public:
    MapStudioGimmickEditor();
    ~MapStudioGimmickEditor() = default;

    /// <summary>
    /// 現在のツールがビル編集系であるかを判定します。
    /// </summary>
    static bool IsBuildingTool(StudioTool tool);

    /// <summary>
    /// 現在のツールがギミック新規配置系であるかを判定します。
    /// </summary>
    static bool IsGimmickPlacementTool(StudioTool tool);

    /// <summary>
    /// オーバーレイ操作ガイドに表示するツール名を取得します。
    /// </summary>
    static const char* GetToolGuideName(StudioTool tool);

    /// <summary>
    /// スナップモードの短い表示ラベルを取得します。
    /// </summary>
    static const char* GetSnapModeLabel(StudioSnapMode mode);

    /// <summary>
    /// 現在のツールを取得・設定します。
    /// </summary>
    StudioTool GetActiveTool() const { return activeTool_; }
    void SetActiveTool(StudioTool tool);

    /// <summary>
    /// スナップモードを取得・設定します。
    /// </summary>
    StudioSnapMode GetSnapMode() const { return snapMode_; }
    void SetSnapMode(StudioSnapMode mode) { snapMode_ = mode; }

    /// <summary>
    /// 現在適用されているスナップ設定とマップ範囲に従って地面ローカル座標を整形します。
    /// </summary>
    Vector3 SnapAndClampGroundPos(const MapGrid& mapGrid, const Vector3& rawLocalPos) const;

    /// <summary>
    /// 指定された地面ローカル座標が配置済みビル内部と干渉しているかを判定します。
    /// </summary>
    bool IsBlockedByBuilding(const MapGrid& mapGrid, const Vector3& localPos) const;

    /// <summary>
    /// 選択インデックスが MapGrid の配列範囲内に収まっているか検証し、不正なら選択解除します。
    /// </summary>
    static void ValidateSelection(const MapGrid& mapGrid, StudioGimmickSelection& selection);

    /// <summary>
    /// 進行中のドラッグ編集やインスペクター連続編集状態をリセットします（ファイル読込・Undo/Redo 時）。
    /// </summary>
    void ResetInteractionState();

    /// <summary>
    /// 3D ビューポートでのギミック操作（ホバーゴースト更新・クリック配置・選択・ドラッグ移動・消去）を実行します。
    /// </summary>
    void HandleViewportInteraction(
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickHoverPreview& outHoverPreview,
        const StudioGimmickDisplayOptions& displayOptions,
        bool isViewportHovered,
        bool isNavigating,
        bool hasGroundHit,
        const Vector3& rawGroundLocalPos,
        StudioGimmickEditResult& outResult);

    /// <summary>
    /// 選択中のギミックを削除します。
    /// </summary>
    bool DeleteSelectedGimmick(
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    /// <summary>
    /// 選択中のギミックを近傍座標へ複製し、複製先を選択状態にします。
    /// </summary>
    bool DuplicateSelectedGimmick(
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    /// <summary>
    /// コントロールバーのギミック編集ツール行・スナップ切替を描画します。
    /// </summary>
    void DrawGimmickToolBar();

    /// <summary>
    /// 右ペインインスペクター内のギミック詳細編集・配置プリセット・配置一覧を描画します。
    /// </summary>
    void DrawInspectorSection(
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

private:
    enum class ListFilter {
        All = 0,
        EnemySpawns = 1,
        RestraintTraps = 2
    };

    void UpdateHoverPreview(
        const MapGrid& mapGrid,
        const Vector3& snappedPos,
        bool isBlocked,
        StudioGimmickHoverPreview& outHoverPreview) const;

    void PlaceGimmickAt(
        MapGrid& mapGrid,
        const Vector3& snappedPos,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult) const;

    void MoveSelectedGimmickTo(
        MapGrid& mapGrid,
        const StudioGimmickSelection& selection,
        const Vector3& newLocalPos) const;

    bool TryGetSelectedPosition(
        const MapGrid& mapGrid,
        const StudioGimmickSelection& selection,
        Vector3& outPos) const;

    void DrawSelectedEnemyInspector(
        MapGrid& mapGrid,
        int index,
        const MapGrid& frameBefore,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    void DrawSelectedTrapInspector(
        MapGrid& mapGrid,
        int index,
        const MapGrid& frameBefore,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    void DrawPlacementDefaultsInspector();

    void DrawGimmickListInspector(
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    void TrackContinuousWidgetUndo(
        const MapGrid& frameBefore,
        const char* statusText,
        StudioGimmickEditResult& outResult);

private:
    static constexpr float kZero = 0.0f;
    static constexpr float kHalf = 0.5f;
    static constexpr float kSnapStep05m = 0.5f;
    static constexpr float kSnapStep10m = 1.0f;
    static constexpr float kSnapStep20m = 2.0f;
    static constexpr float kMapEdgePadding = 0.5f;
    static constexpr float kBuildingOverlapCheckRadius = 0.35f;
    static constexpr float kDuplicateOffsetX = 2.5f;
    static constexpr float kBossDefaultRadius = 6.0f;
    static constexpr float kBossDefaultSpreadRadius = 4.0f;
    static constexpr float kPosDragSpeed = 0.1f;
    static constexpr float kRadiusDragSpeed = 0.1f;
    static constexpr float kDurationDragSpeed = 0.1f;
    static constexpr float kListChildHeight = 190.0f;
    static constexpr float kToolButtonHeight = 24.0f;
    static constexpr float kSnapComboWidth = 112.0f;
    static constexpr size_t kLabelBufferSize = 96;

    StudioTool activeTool_ = StudioTool::BuildingPlace;
    StudioSnapMode snapMode_ = StudioSnapMode::Free;
    ListFilter listFilter_ = ListFilter::All;

    // 新規配置時のデフォルトテンプレート
    EnemySpawnGimmickData enemyTemplate_{};
    EnemySpawnGimmickData bossTemplate_{};
    RestraintTrapGimmickData trapTemplate_{};
    RestraintTrapGimmickData rushTrapTemplate_{};

    // 3D ビューポートでのドラッグ移動状態
    bool isDragging_ = false;
    bool dragMoved_ = false;
    Vector3 dragOffset_ = { 0.0f, 0.0f, 0.0f };
    MapGrid dragStartGrid_{};

    // インスペクター連続編集（ドラッグ・スライダー）の 1 ステップ集約用状態
    bool hasActiveInspectorEdit_ = false;
    MapGrid inspectorEditStartGrid_{};
};

#endif // _USEIMGUI
