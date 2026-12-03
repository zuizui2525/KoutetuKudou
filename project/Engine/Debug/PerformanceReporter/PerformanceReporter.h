#pragma once
#include <string>
#include <vector>
#include <deque>
#include <chrono>
#include <thread>
#include <atomic>
#include <unordered_map>
#include <d3d12.h>
#include <wrl.h>
#include <dxgi1_4.h> // DXGI 1.4 for QueryVideoMemoryInfo
#include <psapi.h>    // for GetProcessMemoryInfo

#include "SharedPerfData.h"

/// <summary>
/// FPS・メモリ監視、フレームリングバッファ録画、パフォーマンス異常時の自動レポートパッケージ出力を統括するクラス
/// </summary>
class PerformanceReporter {
public:
    /// <summary>
    /// 統計ログに記録する1フレーム分のFPS・メモリ計測エントリ
    /// </summary>
    struct PerfLogEntry {
        float time = 0.0f;
        float fps = 0.0f;
        float memory = 0.0f; // CPUメモリ使用量 (MB)
        float vram = 0.0f;   // GPU VRAM使用量 (MB)
    };

    /// <summary>パフォーマンスレポーターと共有メモリ・DXGIアダプタを初期化します。</summary>
    static void Initialize(ID3D12Device* device, ID3D12CommandQueue* commandQueue, UINT width, UINT height);
    /// <summary>非同期ダンプ完了を待機し、共有メモリおよびGPUリソースを解放します。</summary>
    static void Finalize();

    /// <summary>毎フレームの計測更新を行います（FPS・経過時間・CPU/GPUメモリを自己計測）。</summary>
    static void Update();

    /// <summary>手動またはイベント発生時にパフォーマンスレポートパッケージの出力を開始します。</summary>
    static void TriggerReport(const std::string& reason, const std::string& detail);

    /// <summary>描画フレーム完了時のバックバッファをリングバッファへキャプチャ予約します。</summary>
    static void CaptureFrame(ID3D12GraphicsCommandList* cmdList, ID3D12Resource* backBuffer, D3D12_RESOURCE_STATES currentState);

    /// <summary>ロード処理の所要時間計測を開始します。</summary>
    static void StartLoadTimer();
    /// <summary>ロード時間計測を終了し、許容秒数を超過した場合にレポートを出力します。</summary>
    static void EndLoadTimer(const std::string& loadName, float maxAllowedSeconds = 3.0f);

    /// <summary>レポートへ添付する任意のデバッグ用メタデータ（キーと値）を登録します。</summary>
    static void SetMetaData(const std::string& key, const std::string& value);

    /// <summary>自動レポートを発火するFPS低下しきい値を設定します。</summary>
    static void SetFpsDropThreshold(float threshold) { fpsDropThreshold_ = threshold; }
    /// <summary>自動レポートを発火するFPS低下しきい値を取得します。</summary>
    static float GetFpsDropThreshold() { return fpsDropThreshold_; }
    /// <summary>パフォーマンス監視・自動レポート機能の有効・無効を設定します。</summary>
    static void SetEnabled(bool enabled) { isEnabled_ = enabled; }
    /// <summary>パフォーマンス監視・自動レポート機能が有効かを返します。</summary>
    static bool IsEnabled() { return isEnabled_; }
    /// <summary>現在バックグラウンドでレポートパッケージを書き出し中かを返します。</summary>
    static bool IsDumping() { return isDumping_; }

private:
    // キャプチャされた1フレームのデータ
    struct CapturedFrame {
        Microsoft::WRL::ComPtr<ID3D12Resource> gpuTexture;
        float timestamp = 0.0f;
    };

    // バックグラウンドスレッドに渡すデータ
    struct DumpData {
        std::wstring mp4Path;
        std::wstring pngPath;
        std::string jsonPath;
        std::string promptPath;
        std::string folderName;
        std::vector<std::vector<BYTE>> rawFrames; // MP4用ピクセルバッファ (BGRA)
        std::vector<BYTE> screenshotRgba;         // スクリーンショット用RGBAバッファ
        std::vector<PerfLogEntry> perfLog;
        std::vector<std::string> logMessages;     // 直近のシステムログメッセージ
        std::unordered_map<std::string, std::string> customMetaData; // カスタム登録されたメタデータ
        std::string reason;
        std::string detail;
        std::tm tm_info;
        UINT width = 0;
        UINT height = 0;
    };

    // レポートパッケージの出力（メインスレッド：GPUバッファリードバック）
    static void DumpReportPackage(const std::string& reason, const std::string& detail);

    // 非同期書き出しスレッドのメイン処理と出力ヘルパー
    static void ExecuteDumpThread(DumpData data);
    static void WriteSystemLogJson(const DumpData& data);
    static void WriteAnalysisPromptMarkdown(const DumpData& data);
    static void NotifyOrLaunchViewer(const std::string& folderName);
    static void LaunchViewerIfInstalled();

    // MP4およびPNGのファイル書き出しヘルパー
    static void SaveMp4File(const std::wstring& filePath, const std::vector<std::vector<BYTE>>& rawFrames, UINT width, UINT height);
    static void SavePngFile(const std::wstring& filePath, BYTE* rawRgbaData, UINT width, UINT height);

    // 文字列変換ヘルパー
    static std::wstring ConvertToWstring(const std::string& str);

    // 静的メンバー変数
    static ID3D12Device* device_;
    static ID3D12CommandQueue* commandQueue_;
    static Microsoft::WRL::ComPtr<IDXGIAdapter3> dxgiAdapter3_;
    static UINT bufferWidth_;
    static UINT bufferHeight_;

    static float fpsDropThreshold_;
    static bool isEnabled_;
    static bool isTriggeredThisFrame_;
    static float cooldownTimer_;

    // ロード時間計測用
    static std::chrono::steady_clock::time_point loadStartTime_;
    static bool isLoading_;

    // 自己計測用の基準時間と前フレーム時間
    static std::chrono::steady_clock::time_point sessionStartTime_;
    static std::chrono::steady_clock::time_point lastFrameTime_;

    // リプレイ用リングバッファ
    static std::deque<CapturedFrame> frameRingBuffer_;
    static size_t maxRingBufferSize_;
    static float runningTime_;

    // 統計ログバッファ
    static std::deque<PerfLogEntry> perfLog_;

    // 非同期ダンプ用スレッドとステート
    static std::thread dumpThread_;
    static std::atomic<bool> isDumping_;

    // セッション（ゲーム起動）フォルダ名
    static std::string sessionFolderName_;

    // 外部から登録されたカスタムメタデータ
    static std::unordered_map<std::string, std::string> customMetaData_;

    // トリガー制限用カウント
    static int triggerCount_;

    // 移動平均FPS算出用
    static std::deque<float> fpsDeltaHistory_;
    static float fpsDeltaSum_;
    static uint64_t totalFrameCount_;

    // 共有メモリ管理ハンドラ
    static void* hMapFile_;
    static ZuizuiPerf::SharedPerfData* sharedData_;

    // 定数（マジックナンバー排除）
    static constexpr size_t kFpsLogLimit = 300; // 統計ログの最大保持フレーム数（60fps換算で約5秒分）
    static constexpr float kDefaultFpsDropThreshold = 30.0f;
    static constexpr size_t kFpsHistorySampleLimit = 60; // FPS移動平均の最大サンプルフレーム数
};
