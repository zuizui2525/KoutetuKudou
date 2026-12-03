#pragma once
#include <string>

#ifdef _USEIMGUI

/// <summary>
/// エディタ通知バナーの種別（色・アイコン装飾の切り替え用）
/// </summary>
enum class NotificationType {
    Success,
    Info,
    Warning,
};

/// <summary>
/// エディタ用トースト通知（通知バナー）管理クラス
/// 画面中央上部に操作完了（セーブ、シーン切替、画面サイズ変更等）の通知をポップアップ表示します。
/// </summary>
class EditorNotification {
public:
    /// <summary>通知メッセージを表示します（デフォルト表示時間 2.5 秒）。</summary>
    static void Show(const std::string& message, NotificationType type = NotificationType::Success, float duration = 2.5f);

    /// <summary>成功通知を即座に表示します。</summary>
    static void ShowSuccess(const std::string& message, float duration = 2.5f) {
        Show(message, NotificationType::Success, duration);
    }

    /// <summary>情報通知を即座に表示します。</summary>
    static void ShowInfo(const std::string& message, float duration = 2.5f) {
        Show(message, NotificationType::Info, duration);
    }

    /// <summary>警告通知を即座に表示します。</summary>
    static void ShowWarning(const std::string& message, float duration = 3.0f) {
        Show(message, NotificationType::Warning, duration);
    }

    /// <summary>毎フレームの更新・描画を行います（DebugEditor::Draw 内から呼び出す）。</summary>
    static void Draw();

private:
    struct ToastItem {
        std::string message;
        NotificationType type = NotificationType::Success;
        float remainingTime = 0.0f;
        float totalDuration = 2.5f;
    };

    static ToastItem sCurrentToast_;
};

#else

/// <summary>
/// エディタ通知バナーの種別（Releaseビルド用スタブ）
/// </summary>
enum class NotificationType { Success, Info, Warning };

/// <summary>
/// エディタ用トースト通知管理クラス（Releaseビルド用空スタブ）
/// </summary>
class EditorNotification {
public:
    /// <summary>通知メッセージを表示します（スタブ・処理なし）。</summary>
    static void Show(const std::string&, NotificationType = NotificationType::Success, float = 0.0f) {}
    /// <summary>成功通知を表示します（スタブ・処理なし）。</summary>
    static void ShowSuccess(const std::string&, float = 0.0f) {}
    /// <summary>情報通知を表示します（スタブ・処理なし）。</summary>
    static void ShowInfo(const std::string&, float = 0.0f) {}
    /// <summary>警告通知を表示します（スタブ・処理なし）。</summary>
    static void ShowWarning(const std::string&, float = 0.0f) {}
    /// <summary>通知を描画します（スタブ・処理なし）。</summary>
    static void Draw() {}
};

#endif
