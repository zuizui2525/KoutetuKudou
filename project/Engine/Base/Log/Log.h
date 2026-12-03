#pragma once
#include <string>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <chrono>
#include <format>
#include <Windows.h>
#include <vector>
#include <deque>

/// <summary>
/// ログエントリの重要度種別
/// </summary>
enum class LogType {
    Info,
    Warning,
    Error
};

/// <summary>
/// コンソール履歴に蓄積される1件分のログ情報
/// </summary>
struct LogEntry {
    std::string fullMessage; // タイムスタンプ付きのフルメッセージ
    float timestamp = 0.0f;   // 記録時のタイムスタンプ
    LogType type = LogType::Info;
};

/// <summary>
/// ファイル出力・デバッグ出力・エディタ内コンソール履歴を統合管理する静的ロガークラス
/// </summary>
class Log {
public:
    Log() = default;
    ~Log() = default;

    /// <summary>
    /// UTF-8 文字列をログファイル・デバッグ出力・コンソール履歴へ出力します。
    /// </summary>
    static void Write(const std::string& message);

    /// <summary>
    /// ワイド文字列を UTF-8 変換してログファイル・デバッグ出力・コンソール履歴へ出力します。
    /// </summary>
    static void Write(const std::wstring& message);

    /// <summary>
    /// UTF-8 文字列を指定ストリームおよびログ出力先へ書き込みます。
    /// </summary>
    static void Write(std::ostream& os, const std::string& message);

    /// <summary>
    /// ワイド文字列を指定ストリームおよびログ出力先へ書き込みます。
    /// </summary>
    static void Write(std::ostream& os, const std::wstring& message);

    /// <summary>
    /// 蓄積されているログメッセージ文字列の一覧を取得します。
    /// </summary>
    static std::vector<std::string> GetLogMessages();

    /// <summary>
    /// コンソールに蓄積された全ログ履歴を消去します。
    /// </summary>
    static void ClearLog();

    /// <summary>
    /// エディタ内のログコンソールウィンドウ（ImGui）を描画します。
    /// </summary>
    static void DrawConsoleWindow(float maxTimestamp = -1.0f, const char* windowIdSuffix = nullptr);

    /// <summary>
    /// OS・CPU・メモリ等の実行環境情報をログへ出力します。
    /// </summary>
    static void LogSystemInfo();

    /// <summary>
    /// 稼働中（ポーズ除外）の累積経過時間（秒）を取得します。
    /// </summary>
    static float GetElapsedTime();

    /// <summary>
    /// ゲーム内稼働タイマーを deltaTime（秒）ぶん進めます。
    /// </summary>
    static void Update(float deltaTime);

    /// <summary>
    /// コンソールウィンドウ表示フラグへのポインタを取得します（メニュー切替用）。
    /// </summary>
    static bool* GetShowConsolePtr();

private:
    static void Initialize();

    static std::ofstream logStream_;   // ログファイル出力用
    static std::string logFileName_;   // ログファイル名
    static bool isInitialized_;         // 初期化フラグ
    static std::chrono::steady_clock::time_point startTime_; // 起動時の基準時間
    static float activeElapsedTime_;                          // ポーズ中進まない経過時間

    static std::deque<LogEntry> logEntries_; // 蓄積されたログ
    static constexpr size_t kMaxLogLines = 500;   // 最大保持行数

    static bool showConsole_;                     // コンソールウィンドウの表示フラグ
    static size_t lastLogSize_;                   // 自動スクロール追跡用のログサイズ
};
