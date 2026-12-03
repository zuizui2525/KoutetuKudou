#pragma once
#ifdef _USEIMGUI

#include "Editor/MapStudio/MapStudioGimmickRenderer.h"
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
/// ギミック編集の操作結果（Undo コミット要求・ステータス通知・カメラ注視要求）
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
/// MapStudio 3D ビューポートにおけるステージギミックのツール状態管理、座標スナップ計算、
/// ビル重複チェック、クリック配置・選択・ドラッグ移動・複製・削除ロジックを担当するモジュール。
/// （ImGui ツールバー／詳細インスペクター UI は MapStudioGimmickInspector が担当します）
/// </summary>
class MapStudioGimmickEditor {
public:
    static constexpr float kMapEdgePadding = 0.5f;

    MapStudioGimmickEditor();
    ~MapStudioGimmickEditor() = default;

    /// <summary>指定ツールがビル配置／消去系ツールかどうかを判定します。</summary>
    static bool IsBuildingTool(StudioTool tool);
    /// <summary>指定ツールが新規ギミック配置ツールかどうかを判定します。</summary>
    static bool IsGimmickPlacementTool(StudioTool tool);
    /// <summary>指定ツールの操作ガイド表示名を取得します。</summary>
    static const char* GetToolGuideName(StudioTool tool);
    /// <summary>指定スナップモードの表示ラベルを取得します。</summary>
    static const char* GetSnapModeLabel(StudioSnapMode mode);
    /// <summary>全スナップモード表示名の配列と件数を取得します。</summary>
    static const char* const* GetSnapModeNames(int& outCount);

    /// <summary>現在選択中の編集ツールを取得します。</summary>
    StudioTool GetActiveTool() const { return activeTool_; }
    /// <summary>アクティブな編集ツールを切り替えます。</summary>
    void SetActiveTool(StudioTool tool);

    /// <summary>現在の座標スナップモードを取得します。</summary>
    StudioSnapMode GetSnapMode() const { return snapMode_; }
    /// <summary>座標スナップモードを設定します。</summary>
    void SetSnapMode(StudioSnapMode mode) { snapMode_ = mode; }

    /// <summary>通常敵スポーンの新規配置用テンプレートを取得します。</summary>
    EnemySpawnGimmickData& GetEnemyTemplate() { return enemyTemplate_; }
    /// <summary>ボス敵スポーンの新規配置用テンプレートを取得します。</summary>
    EnemySpawnGimmickData& GetBossTemplate() { return bossTemplate_; }
    /// <summary>通常拘束トラップの新規配置用テンプレートを取得します。</summary>
    RestraintTrapGimmickData& GetTrapTemplate() { return trapTemplate_; }
    /// <summary>ラッシュ拘束トラップの新規配置用テンプレートを取得します。</summary>
    RestraintTrapGimmickData& GetRushTrapTemplate() { return rushTrapTemplate_; }

    /// <summary>生の地面ローカル座標にスナップおよびマップ境界クランプを適用します。</summary>
    Vector3 SnapAndClampGroundPos(const MapGrid& mapGrid, const Vector3& rawLocalPos) const;
    /// <summary>指定ローカル座標がビル占有セルと重なっているか判定します。</summary>
    bool IsBlockedByBuilding(const MapGrid& mapGrid, const Vector3& localPos) const;
    /// <summary>選択中ギミックのインデックス整合性を検証し、無効なら選択解除します。</summary>
    static void ValidateSelection(const MapGrid& mapGrid, StudioGimmickSelection& selection);
    /// <summary>ドラッグ移動中などの一時インタラクション状態をリセットします。</summary>
    void ResetInteractionState();

    /// <summary>3Dビューポート上のクリック・ドラッグ操作を処理し、ギミックの配置・選択・移動・削除を実行します。</summary>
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

    /// <summary>現在選択中のギミックをマップデータから削除します。</summary>
    bool DeleteSelectedGimmick(
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

    /// <summary>現在選択中のギミックを近傍へ複製して選択状態にします。</summary>
    bool DuplicateSelectedGimmick(
        MapGrid& mapGrid,
        StudioGimmickSelection& selection,
        StudioGimmickEditResult& outResult);

private:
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

private:
    static constexpr float kZero = 0.0f;
    static constexpr float kHalf = 0.5f;
    static constexpr float kSnapStep05m = 0.5f;
    static constexpr float kSnapStep10m = 1.0f;
    static constexpr float kSnapStep20m = 2.0f;
    static constexpr float kBuildingOverlapCheckRadius = 0.35f;
    static constexpr float kDuplicateOffsetX = 2.5f;
    static constexpr float kBossDefaultRadius = 6.0f;
    static constexpr float kBossDefaultSpreadRadius = 4.0f;

    StudioTool activeTool_ = StudioTool::BuildingPlace;
    StudioSnapMode snapMode_ = StudioSnapMode::Free;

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
};

#endif // _USEIMGUI
