#pragma once
#include "Engine/Math/MathStructs.h"
#include <string>

#ifdef _USEIMGUI
#include "Engine/Debug/PopAnimation.h"
#endif

/// <summary>
/// エディタ内のゲーム画面（Game View）ウィンドウ表示とマウス・座標変換状態を提供するクラス
/// </summary>
class GameViewWindow {
public:
#ifdef _USEIMGUI
    GameViewWindow();
    ~GameViewWindow() = default;

    /// <summary>フレーム開始時に可視性・フォーカス・ホバー状態をリセットします（非表示ワークスペース時の残留を防止）。</summary>
    static void ResetFrameState();

    /// <summary>Game View ウィンドウを描画します。</summary>
    void Draw(bool* show, bool* isVisible, const char* windowIdSuffix = nullptr);

    /// <summary>中央ポップ演出（再生・一時停止マーク等）を発火します。</summary>
    void TriggerPopAnimation(PopAnimation::Type type) { popAnim_.Trigger(type); }
#endif

    /// <summary>マウスが有効なゲーム画面領域上にあるか判定します。</summary>
    static bool IsMouseOnGameView();
    /// <summary>ゲーム画面ウィンドウが表示中（前面タブ）かどうかを返します。</summary>
    static bool IsGameViewVisible() { return sIsGameViewVisible_; }
    /// <summary>ゲーム画面ウィンドウがフォーカスされているかどうかを返します。</summary>
    static bool IsGameViewFocused() { return sIsGameViewFocused_; }
    /// <summary>ゲーム画面の表示サイズ（ピクセル）を取得します。</summary>
    static Vector2 GetGameViewSize();
    /// <summary>ゲーム画面上のローカルマウス座標を取得します。</summary>
    static Vector2 GetMousePosition();
    /// <summary>ゲーム画面の左上スクリーン座標を取得します。</summary>
    static Vector2 GetGameViewPosMin();
    /// <summary>3Dワールド座標からゲーム画面上のスクリーン座標へ変換します（画面分割対応：左オフセット比率・幅比率）。</summary>
    static bool WorldToScreen(
        const Vector3& worldPos, const class BaseCamera* camera, Vector2& outScreenPos,
        float vpOffsetXRatio = 0.0f, float vpWidthRatio = 1.0f);

private:
#ifdef _USEIMGUI
    PopAnimation popAnim_;
    static inline bool sIsMouseOnGameView_ = false;
    static inline bool sIsGameViewVisible_ = false;
    static inline bool sIsGameViewFocused_ = false;
    static inline Vector2 sGameViewSize_ = { 0.0f, 0.0f };
    static inline Vector2 sGameViewPosMin_ = { 0.0f, 0.0f };
#else
    static inline bool sIsGameViewVisible_ = true;
    static inline bool sIsGameViewFocused_ = true;
#endif
};
