#pragma once

#include "Engine/Math/MathStructs.h"
#include "Editor/MapStudio/MapStudioCameraController.h"
#include "Editor/MapStudio/MapStudioPreviewRenderer.h"
#include "Editor/MapStudio/MapStudioGimmickRenderer.h"
#include "Editor/MapStudio/MapStudioGimmickEditor.h"
#include "Editor/MapStudio/MapStudioGimmickInspector.h"
#include "Scripts/Stage/MapData.h"
#include <d3d12.h>
#include <memory>
#include <string>
#include <vector>

/// <summary>
/// 独立3Dプレビュー画面・オービット／フライカメラ・専用インスペクターを備える3Dマップ制作スタジオ。
/// カメラ制御は MapStudioCameraController、3D描画は MapStudioPreviewRenderer、
/// ギミック可視化・編集は MapStudioGimmickRenderer / MapStudioGimmickEditor へ委譲し、
/// 本クラスはUIレイアウト・Undo/Redo履歴・アセットI/Oの調停に専念します。
/// </summary>
class MapStudioWindow {
public:
    static constexpr float kDefaultInspectorWidth = 380.0f;
    static constexpr float kMinInspectorWidth     = 260.0f;
    static constexpr float kMinViewportWidth      = 220.0f;
    static constexpr float kSplitterWidth         = 6.0f;
    static constexpr size_t kMaxPathLength        = 256;
    static constexpr size_t kMaxUndoHistory       = 50;

#ifdef _USEIMGUI
    MapStudioWindow();
    ~MapStudioWindow();

    /// <summary>
    /// スタジオウィンドウの描画（UI操作受付後に同フレームで3Dプレビューを更新描画します）
    /// </summary>
    void Draw(bool* open, ID3D12GraphicsCommandList* cmdList);

    /// <summary>
    /// プレビュー画面リソースの初期化
    /// </summary>
    bool Initialize();

    /// <summary>
    /// プレビュー画面の3D描画実行
    /// </summary>
    void RenderPreview(ID3D12GraphicsCommandList* cmdList);

    /// <summary>
    /// 指定アセットファイルを開いて編集対象にする
    /// </summary>
    bool OpenMapAsset(const std::string& filePath);

    /// <summary>
    /// 現在のマップデータをファイルへ保存する
    /// </summary>
    bool SaveMapAsset(const std::string& filePath = "");

    /// <summary>MapStudio ウィンドウが表示中かを返します。</summary>
    bool IsOpen() const { return isOpen_; }
    /// <summary>MapStudio ウィンドウの開閉状態を設定します。</summary>
    void SetOpen(bool open) { isOpen_ = open; }
    /// <summary>現在編集中のマップグリッドデータを取得します。</summary>
    const MapGrid& GetEditingGrid() const { return mapGrid_; }
#endif

private:
#ifdef _USEIMGUI
    void DrawToolbar();
    void DrawViewport();
    void DrawViewportOverlays(float vpWidth, float vpHeight);
    void DrawControlBar();
    void DrawStudioInspector();

    void CommitPendingBuildingBatch();
    void PlaceBuilding(int x, int z);
    void RemoveBuilding(int x, int z);
    void PushSnapshotUndo(MapGrid before);
    void ApplyGimmickEditResult(StudioGimmickEditResult& result);
    void HandleKeyboardShortcuts();
    void ExecuteUndo();
    void ExecuteRedo();

    void OpenSaveFileDialog();
    void OpenLoadFileDialog();

private:
    bool isInitialized_ = false;
    bool isOpen_ = false;

    // 委譲モジュール
    std::unique_ptr<MapStudioCameraController> cameraController_;
    std::unique_ptr<MapStudioPreviewRenderer> previewRenderer_;
    std::unique_ptr<MapStudioGimmickRenderer> gimmickRenderer_;
    std::unique_ptr<MapStudioGimmickEditor> gimmickEditor_;
    std::unique_ptr<MapStudioGimmickInspector> gimmickInspector_;

    // UI・ビューポート状態
    float inspectorWidth_ = kDefaultInspectorWidth;
    Vector2 viewportSize_ = { 0.0f, 0.0f };
    Vector2 viewportScreenPos_ = { 0.0f, 0.0f };
    bool isViewportHovered_ = false;
    int selectedBgColorIndex_ = 0;

    // マップデータ
    MapGrid mapGrid_;
    std::string currentMapName_ = "Stage1_Area0";
    char mapNameBuffer_[kMaxPathLength] = "Stage1_Area0";

    // ホバー・ドラッグ編集状態
    int hoveredGridX_ = -1;
    int hoveredGridZ_ = -1;
    Vector3 hoveredLocalPos_ = { 0.0f, 0.0f, 0.0f };
    bool isHoveredValid_ = false;
    int lastEditedGridX_ = -1;
    int lastEditedGridZ_ = -1;

    // Undo / Redo 履歴
    struct TileAction {
        int x = 0;
        int z = 0;
        int prevTile = kTileEmpty;
        int nextTile = kTileEmpty;
    };
    using ActionBatch = std::vector<TileAction>;
    struct UndoStep {
        bool isSnapshot = false;
        ActionBatch actions;
        MapGrid snapshotBefore;
        MapGrid snapshotAfter;
    };
    std::vector<UndoStep> undoStack_;
    std::vector<UndoStep> redoStack_;
    ActionBatch currentBatch_;

    // ステータスメッセージ＆モーダル状態
    std::string statusMessage_;
    bool isStatusSuccess_ = true;
    bool showResetModal_ = false;

    // ギミック表示・選択・ホバー状態
    StudioGimmickDisplayOptions gimmickDisplayOptions_{};
    StudioGimmickSelection selectedGimmick_{};
    StudioGimmickHoverPreview gimmickHoverPreview_{};
    bool showBuildings_ = true;
#endif
};
