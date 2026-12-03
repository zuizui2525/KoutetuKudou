#pragma once
#include "Engine/Math/MathStructs.h"
#include <string>

/// <summary>
/// エディタ内のシーン編集ビュー（Scene View）と ImGuizmo 操作・カメラ切替を管理するクラス
/// </summary>
class SceneViewWindow {
public:
#ifdef _USEIMGUI
    SceneViewWindow();
    ~SceneViewWindow() = default;

    /// <summary>フレーム開始時に可視性・フォーカス・ホバー状態をリセットします（非表示ワークスペース時の残留を防止）。</summary>
    static void ResetFrameState();

    /// <summary>Scene View ウィンドウおよび ImGuizmo オーバーレイを描画します。</summary>
    void Draw(bool* show, const char* windowIdSuffix = nullptr);

    /// <summary>
    /// ImGuizmo の操作モード種別（生整数リテラル排除）
    /// </summary>
    enum class GizmoOperation {
        Translate,
        Rotate,
        Scale
    };

    /// <summary>現在のギズモ操作モードを取得します。</summary>
    GizmoOperation GetGizmoOperation() const { return gizmoOperation_; }
    /// <summary>ギズモ操作モードを設定します。</summary>
    void SetGizmoOperation(GizmoOperation op) { gizmoOperation_ = op; }
#endif

    /// <summary>
    /// シーンビューのカメラ表示モード（俯瞰デバッグカメラ / メインカメラ）
    /// </summary>
    enum class CameraMode {
        DebugCamera, // 俯瞰フリーカメラ (DebugCamera)
        MainCamera   // ゲーム内メインカメラ (MainCamera)
    };
    /// <summary>現在のカメラ表示モードを取得します。</summary>
    static CameraMode GetCameraMode() { return sCameraMode_; }
    /// <summary>カメラ表示モードを設定します。</summary>
    static void SetCameraMode(CameraMode mode) { sCameraMode_ = mode; }

#ifdef _USEIMGUI
    /// <summary>ギズモ表示が有効かどうかを取得します。</summary>
    bool IsShowGizmo() const { return showGizmo_; }
    /// <summary>ギズモ表示の有効・無効を設定します。</summary>
    void SetShowGizmo(bool show) { showGizmo_ = show; }
#endif

    /// <summary>マウスが有効なシーンビュー領域上にあるか判定します。</summary>
    static bool IsMouseOnSceneView();
    /// <summary>シーンビューウィンドウが表示中（前面タブ）かどうかを返します。</summary>
    static bool IsSceneViewVisible() { return sIsSceneViewVisible_; }
    /// <summary>シーンビューウィンドウがフォーカスされているかどうかを返します。</summary>
    static bool IsSceneViewFocused() { return sIsSceneViewFocused_; }
    /// <summary>シーンビューの表示サイズ（ピクセル）を取得します。</summary>
    static Vector2 GetSceneViewSize();
    /// <summary>シーンビュー上のローカルマウス座標を取得します。</summary>
    static Vector2 GetMousePosition();
    /// <summary>シーンビューの左上スクリーン座標を取得します。</summary>
    static Vector2 GetSceneViewPosMin();
    /// <summary>3Dワールド座標からシーンビュー上のスクリーン座標へ変換します（画面分割対応：左オフセット比率・幅比率）。</summary>
    static bool WorldToScreen(
        const Vector3& worldPos, const class BaseCamera* camera, Vector2& outScreenPos,
        float vpOffsetXRatio = 0.0f, float vpWidthRatio = 1.0f);

private:
#ifdef _USEIMGUI
    void HandlePrefabDragDrop();
    void DrawOverlayBars(
        bool isPaused,
        const Vector2& imgPosMin,
        const Vector2& imgPosMax,
        bool& outCamOverlayHovered,
        bool& outGizmoOverlayHovered);
    void HandleViewportPicking(class BaseCamera* camera, float width, float height, bool isOverlayHovered);
    void DrawGizmoAndRecordUndo(class BaseCamera* camera, const Vector2& imgPosMin, float width, float height);

    bool showGizmo_ = true;                                      // ギズモを描画・利用するかどうかのフラグ
    GizmoOperation gizmoOperation_ = GizmoOperation::Translate;  // ギズモの操作モード
    static inline bool sIsMouseOnSceneView_ = false;
    static inline bool sIsSceneViewVisible_ = false;
    static inline bool sIsSceneViewFocused_ = false;
    static inline Vector2 sSceneViewSize_ = { 0.0f, 0.0f };
    static inline Vector2 sSceneViewPosMin_ = { 0.0f, 0.0f };
    static inline CameraMode sCameraMode_ = CameraMode::DebugCamera;
#else
    static inline bool sIsSceneViewVisible_ = false;
    static inline bool sIsSceneViewFocused_ = false;
    static inline CameraMode sCameraMode_ = CameraMode::MainCamera;
#endif
};
