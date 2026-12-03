#pragma once
#ifdef _USEIMGUI
#include <cstddef>
#include <string>
#include <vector>

/// <summary>
/// ワークスペース（作業ページ）ごとのウィンドウ表示状態
/// </summary>
struct WorkspaceWindowState {
    bool showSceneView      = false;
    bool showGameView       = false;
    bool showHierarchy      = false;
    bool showInspector      = false;
    bool showConsole        = true;
    bool showParticleStudio = false;
    bool showPostProcess    = false;
    bool showEffectList     = false;
    bool showPerfMonitor    = false;
    bool showContentBrowser = false;
    bool showMapStudio      = false;
};

/// <summary>
/// ワークスペース（作業ページ）の定義情報
/// </summary>
struct WorkspaceDefinition {
    std::string id;                       // 一意識別子
    std::string name;                     // タブ表示名
    bool isParticleStudio = false;        // パーティクルスタジオ専用か
    bool isCustom = false;                // ユーザー定義のカスタムページか
    WorkspaceWindowState windowState{};   // そのページで表示されているウィンドウの開閉状態
    std::string layoutData;               // そのページ専用のウィンドウ配置・サイズ・ドッキング情報 (ini)
};

/// <summary>
/// エディタのワークスペース種別
/// </summary>
enum class EditorWorkspace {
    Layout,         // シーン・ゲーム開発ワークスペース（通常画面）
    ParticleStudio, // GPUパーティクル制作・編集専用ワークスペース
    Custom          // ユーザー追加カスタムワークスペース
};

/// <summary>
/// エディタのワークスペース（作業ページ）定義・切替・JSON設定保存／復元・ImGuiレイアウト(.ini)管理を担当するクラス
/// </summary>
class DebugWorkspaceManager {
public:
    DebugWorkspaceManager();
    ~DebugWorkspaceManager() = default;

    /// <summary>現在アクティブなワークスペースの一意識別子（ID）を取得します。</summary>
    const std::string& GetCurrentWorkspaceId() const;

    /// <summary>現在アクティブなワークスペース種別を取得します。</summary>
    EditorWorkspace GetCurrentWorkspace() const { return currentWorkspace_; }

    /// <summary>現在アクティブなワークスペースのインデックスを取得します。</summary>
    size_t GetActiveWorkspaceIndex() const { return activeWorkspaceIndex_; }

    /// <summary>ワークスペース定義一覧を取得します。</summary>
    const std::vector<WorkspaceDefinition>& GetWorkspaces() const { return workspaces_; }

    /// <summary>ワークスペース定義一覧（変更可能）を取得します。</summary>
    std::vector<WorkspaceDefinition>& GetWorkspaces() { return workspaces_; }

    /// <summary>指定インデックスのワークスペース状態を安全修復しつつ取得します。</summary>
    const WorkspaceWindowState* GetRepairedWindowState(size_t index);

    /// <summary>現在アクティブなワークスペースのウィンドウ開閉状態を更新します。</summary>
    void UpdateActiveWindowState(const WorkspaceWindowState& state);

    /// <summary>現在アクティブなワークスペースの ImGui レイアウトをメモリ・ディスクへ退避し、指定インデックスへ切り替えます。</summary>
    bool SwitchToWorkspace(size_t index, const WorkspaceWindowState& currentState);

    /// <summary>指定種別の標準ワークスペースのインデックスを探索して返します（見つからない場合は size()）。</summary>
    size_t FindWorkspaceIndex(EditorWorkspace ws) const;

    /// <summary>指定名のユーザー定義カスタムワークスペースを追加し、切り替えます。</summary>
    bool AddCustomWorkspace(const std::string& name, const WorkspaceWindowState& currentState, bool isLayoutLocked);

    /// <summary>指定インデックスのカスタムワークスペースを削除し、安全なページへ遷移します。</summary>
    bool RemoveCustomWorkspace(size_t index, const WorkspaceWindowState& currentState, bool isLayoutLocked);

    /// <summary>指定ワークスペースのレイアウト配置を初期状態へリセットします。</summary>
    bool ResetWorkspaceLayout(size_t index, bool isLayoutLocked);

    /// <summary>指定ワークスペース専用の ImGui レイアウト（.ini）をディスクへ保存します。</summary>
    void SaveWorkspaceLayoutIni(const WorkspaceDefinition& ws) const;

    /// <summary>指定ワークスペース専用の ImGui レイアウト（.ini）をディスクから読み込みます。</summary>
    void LoadWorkspaceLayoutIni(WorkspaceDefinition& ws) const;

    /// <summary>全ワークスペース定義を JSON 設定ファイルへ保存します。</summary>
    void SaveWorkspacesConfig(const WorkspaceWindowState& currentState, bool isLayoutLocked);

    /// <summary>全ワークスペース定義を JSON 設定ファイルから読み込みます。</summary>
    bool LoadWorkspacesConfig(bool& outIsLayoutLocked);

private:
    static WorkspaceWindowState MakeDefaultMainWindowState();
    static WorkspaceWindowState MakeDefaultParticleStudioWindowState();
    static void RepairMainWorkspaceIfHidden(WorkspaceWindowState& state);
    void SyncCurrentWorkspaceType();

private:
    EditorWorkspace currentWorkspace_ = EditorWorkspace::Layout;
    std::vector<WorkspaceDefinition> workspaces_;
    size_t activeWorkspaceIndex_ = 0;
};
#endif
