#pragma once
#ifdef _USEIMGUI
#include "Editor/Core/DebugWorkspaceManager.h"
#include <memory>
#include <string>
#include <vector>
#include <windows.h>

struct ID3D12GraphicsCommandList;

/// <summary>
/// ウィンドウのアスペクト比・解像度プリセット種別
/// </summary>
enum class AspectType {
    Aspect16_9_Low,
    Aspect16_9_High,
    Aspect4_3,
    Aspect1_1
};

/// <summary>
/// ImGui ベースの開発エディタ全体を統括するクラス（メニューバー・ワークスペース・ヒエラルキー・インスペクター・各スタジオ管理）
/// </summary>
class DebugEditor {
public:
    DebugEditor();
    ~DebugEditor();

    /// <summary>各デバッグウィンドウとワークスペース設定を初期化します。</summary>
    void Initialize();
    /// <summary>エディタ全体のImGuiウィンドウ群を描画します。</summary>
    void Draw(ID3D12GraphicsCommandList* commandList);

    /// <summary>DebugEditor のシングルトンインスタンスを取得します。</summary>
    static DebugEditor* GetInstance() { return sInstance_; }
    /// <summary>現在アクティブなワークスペースの一意識別子（ID）を取得します。</summary>
    const std::string& GetCurrentWorkspaceId() const;
    /// <summary>ワークスペースごとのサフィックスを付与したImGuiウィンドウ識別名を生成します。</summary>
    static std::string FormatWorkspaceWindowName(const char* baseTitle, const char* baseId, const char* wsSuffix);

    /// <summary>GameView または SceneView が表示されているかを返します（App.cpp の描画バッチング制御用）。</summary>
    bool IsGameViewVisible() const { return isGameViewVisible_ || showSceneView_; }
    /// <summary>現在ゲーム実行が一時停止中かを返します。</summary>
    bool IsPaused() const { return isPaused_; }
    /// <summary>ゲーム実行の一時停止状態を設定します。</summary>
    void SetPause(bool paused) { isPaused_ = paused; }
    /// <summary>指定ウィンドウのフルスクリーン表示を切り替えます。</summary>
    void ToggleFullscreen(HWND hwnd);

    /// <summary>ウィンドウ境界リサイズのレイアウトロックが有効かを返します。</summary>
    bool IsLayoutLocked() const { return isLayoutLocked_; }
    /// <summary>ウィンドウ境界リサイズのレイアウトロックを設定します。</summary>
    void SetLayoutLocked(bool locked) { isLayoutLocked_ = locked; }

    /// <summary>現在のワークスペース種別を取得します。</summary>
    EditorWorkspace GetWorkspace() const { return workspaceManager_.GetCurrentWorkspace(); }
    /// <summary>指定種別の標準ワークスペースへ切り替えます。</summary>
    void SetWorkspace(EditorWorkspace ws);
    /// <summary>インデックス指定でワークスペースを切り替えます。</summary>
    void SwitchToWorkspace(size_t index);
    /// <summary>指定名のユーザー定義カスタムワークスペースを追加します。</summary>
    void AddCustomWorkspace(const std::string& name);
    /// <summary>指定インデックスのカスタムワークスペースを削除します。</summary>
    void RemoveCustomWorkspace(size_t index);

    /// <summary>指定ワークスペースに保存されたウィンドウ開閉状態を現在のエディタへ反映します。</summary>
    void ApplyWorkspaceWindowState(size_t index);
    /// <summary>現在のウィンドウ開閉状態をアクティブワークスペース定義へ同期します。</summary>
    void SyncCurrentWorkspaceWindowState();

    /// <summary>全ワークスペース定義を JSON 設定ファイルへ保存します。</summary>
    void SaveWorkspacesConfig();

    /// <summary>MapStudio（マップエディター）ウィンドウインスタンスを取得します。</summary>
    class MapStudioWindow* GetMapStudioWindow() const { return mapStudioWindow_.get(); }
    /// <summary>MapStudio ウィンドウを開き、指定マップアセットがあれば読み込みます。</summary>
    void OpenMapStudio(const std::string& mapAssetPath = "");
    /// <summary>全ワークスペース定義を JSON 設定ファイルから読み込みます。</summary>
    void LoadWorkspacesConfig();
    /// <summary>指定ワークスペースのレイアウト配置を初期状態へリセットします。</summary>
    void ResetWorkspaceLayout(size_t index);
    /// <summary>指定ワークスペース専用の ImGui レイアウト（.ini）を保存します。</summary>
    void SaveWorkspaceLayoutIni(const WorkspaceDefinition& ws);
    /// <summary>指定ワークスペース専用の ImGui レイアウト（.ini）を読み込みます。</summary>
    void LoadWorkspaceLayoutIni(WorkspaceDefinition& ws);

private:
    WorkspaceWindowState CollectCurrentWindowState() const;
    void DrawMenuBar(HWND hwnd);
    void DrawFileAndEditMenus(HWND hwnd);
    void DrawSceneMenu();
    void DrawViewMenu();
    void DrawWindowMenu(HWND hwnd);
    void DrawHelpMenu();
    void DrawWorkspaceTabs();
    void DrawMenuBarRightControls();
    void DrawDeleteSceneConfirmModal();
    void DrawShortcutsWindow();
    void DrawHelpSearchResults();
    void DrawHelpTabBar();

    // 各ウィンドウクラスのインスタンス
    std::unique_ptr<class SceneViewWindow> sceneViewWindow_;
    std::unique_ptr<class GameViewWindow> gameViewWindow_;
    std::unique_ptr<class PerformanceMonitorWindow> perfMonitorWindow_;
    std::unique_ptr<class ContentBrowserWindow> contentBrowserWindow_;
    std::unique_ptr<class ParticleStudioWindow> particleStudioWindow_;
    std::unique_ptr<class MapStudioWindow> mapStudioWindow_;

    // 各ウィンドウの表示・非表示フラグ
    bool showSceneView_ = true;
    bool showGameView_ = true;
    bool showParticleStudio_ = false;
    bool showMapStudio_ = false;
    bool showPerfMonitor_ = true;
    bool showHierarchy_ = true;
    bool showInspector_ = true;
    bool showContentBrowser_ = true;
    bool showShortcutsWindow_ = false;
    int helpWindowTargetTab_ = -1; // ヘルプウィンドウでフォーカスするタブインデックス (-1: 切り替えなし)
    static constexpr size_t kHelpSearchBufferSize = 128;
    char helpSearchBuffer_[kHelpSearchBufferSize] = "";
    bool helpSearchExactMatch_ = false;
    bool isGameViewVisible_ = false;
    bool showInternalObjects_ = false; // 内部オブジェクト（柱など）をヒエラルキーに表示するかどうか

    // ウィンドウ状態・ワークスペース管理のメンバ変数
    DebugWorkspaceManager workspaceManager_;
    bool isFullscreen_ = false;
    WINDOWPLACEMENT wpPrev_ = { sizeof(WINDOWPLACEMENT) };
    AspectType currentAspect_ = AspectType::Aspect16_9_Low;
    bool isPaused_ = false;
    bool isSceneSelected_ = false;
    bool isLayoutLocked_ = false; // ウィンドウ間の境界リサイズを固定・ロックするかどうか

    static inline DebugEditor* sInstance_ = nullptr;
};
#endif
