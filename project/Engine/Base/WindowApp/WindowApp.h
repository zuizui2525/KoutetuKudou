#pragma once
#include <Windows.h>
#include <string>
#include <functional>

/// <summary>
/// Win32 ウィンドウの生成・表示・メッセージループ・終了ハンドラを管理するクラス
/// </summary>
class WindowApp {
public:
    // 定数
    static const int32_t kClientWidth = 1280;
    static const int32_t kClientHeight = 720;

    // コンストラクタ・デストラクタ
    WindowApp();
    ~WindowApp();

    /// <summary>
    /// 指定タイトル・クライアントサイズで Win32 ウィンドウを生成します。
    /// </summary>
    bool Initialize(const wchar_t* title, const int32_t width = kClientWidth, const int32_t height = kClientHeight);

    /// <summary>
    /// 生成済みウィンドウを画面へ表示します。
    /// </summary>
    void Show();

    /// <summary>
    /// Windows メッセージを処理し、WM_QUIT 受信時に true を返します。
    /// </summary>
    bool ProcessMessage();

    /// <summary>
    /// ウィンドウ閉じる操作（WM_CLOSE）時に呼び出される確認ハンドラを設定します。
    /// </summary>
    void SetCloseHandler(std::function<bool()> handler) { closeHandler_ = handler; }

    /// <summary>
    /// ウィンドウハンドル（HWND）を取得します。
    /// </summary>
    HWND GetHWND() const { return hwnd_; }

    /// <summary>
    /// アプリケーションインスタンスハンドル（HINSTANCE）を取得します。
    /// </summary>
    HINSTANCE GetInstance() const { return wc_.hInstance; }

    /// <summary>
    /// クライアント領域の矩形（RECT）を取得します。
    /// </summary>
    RECT GetClientRect() const { return wrc_; }

private:
    // ウィンドウプロシージャ（静的）
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    // 終了前ハンドラ（静的）
    static inline std::function<bool()> closeHandler_ = nullptr;

    // 内部データ
    HWND hwnd_ = nullptr;
    RECT wrc_ = { 0, 0, kClientWidth, kClientHeight };
    WNDCLASS wc_ = {};
};
