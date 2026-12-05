#pragma once
#ifdef _USEIMGUI
#include <string>
#include <windows.h>

class GameObject;
class IGameObject;
class SceneViewWindow;

/// <summary>
/// エディタのヒエラルキー（Hierarchy）パネル、インスペクター（Inspector）パネル、
/// および GameObject 作成・削除・フォーカス・シーン保存アクションを担当するクラス
/// </summary>
class DebugHierarchyPanel {
public:
    /// <summary>ヒエラルキーウィンドウを描画します。</summary>
    static void DrawHierarchyWindow(
        bool* show,
        const char* wsSuffix,
        SceneViewWindow* sceneViewWindow,
        bool& isSceneSelected,
        bool& showInternalObjects);

    /// <summary>インスペクターウィンドウを描画します。</summary>
    static void DrawInspectorWindow(
        bool* show,
        const char* wsSuffix,
        bool isSceneSelected);

    /// <summary>GameObject 新規作成メニュー項目群（メニューバー／ヒエラルキー共通）を描画します。</summary>
    static void RenderCreateGameObjectMenuItems();

    /// <summary>現在選択中のオブジェクトへアクティブカメラをフォーカスします。</summary>
    static void FocusOnSelectedObject();

    /// <summary>現在のシーン状態をメモリキャッシュへ一時退避します。</summary>
    static void CacheCurrentSceneAction(const std::string& currentSceneName);

    /// <summary>現在のシーン状態をディスク（.json）へ正式保存します。</summary>
    static void SaveCurrentSceneAction(const std::string& currentSceneName);

    /// <summary>アプリケーション終了前のセーブ確認ダイアログを表示します。</summary>
    static bool ConfirmExitAndSave(HWND hwnd);

    /// <summary>指定 GameObject を現在シーンから削除し、Undo 履歴へ積みます。</summary>
    static void DestroyGameObjectInCurrentScene(GameObject* gameObject);

    /// <summary>エディタ終了時に静的フォールバックオブジェクト一覧を解放します。</summary>
    static void ClearFallbackObjects();

private:
    static bool RenderEyeVisibilityButton(const char* strId, bool isVisible);
    static void DrawSceneRootNode(bool& isSceneSelected, bool& showInternalObjects);
    static void DrawHierarchyGameObjectRow(
        size_t index,
        GameObject* go,
        IGameObject* selected,
        SceneViewWindow* sceneViewWindow,
        bool& isSceneSelected,
        GameObject*& objToDelete);
    static void DrawHierarchyGenericRow(IGameObject* obj, bool isSelected, SceneViewWindow* sceneViewWindow);
    static void HandlePrefabDropTarget();
};
#endif
