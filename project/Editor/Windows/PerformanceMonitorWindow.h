#pragma once
#ifdef _USEIMGUI
#include <chrono>

/// <summary>
/// FPS・フレーム時間・メモリ使用量の履歴をグラフ表示するパフォーマンスモニターウィンドウ
/// </summary>
class PerformanceMonitorWindow {
public:
    PerformanceMonitorWindow();
    ~PerformanceMonitorWindow() = default;

    /// <summary>パフォーマンスモニターウィンドウを描画します。</summary>
    void Draw(bool* show, const char* windowIdSuffix = nullptr);

private:
    struct FrameSample {
        float fps = 0.0f;
        float latencyMs = 0.0f;
        float memoryMb = 0.0f;
        float minFps = 0.0f;
        float maxFps = 0.0f;
        float midpointFps = 0.0f;
    };

    FrameSample SampleFrameMetrics();
    void DrawMetricsSummary(const FrameSample& sample) const;
    void DrawPerformanceGraph(const FrameSample& sample) const;

    // 履歴サイズ
    static constexpr int kHistorySize = 120;
    static constexpr float kDefaultMaxFps = 75.0f;
    static constexpr float kDefaultMaxMem = 128.0f;

    // 履歴配列
    float fpsHistory_[kHistorySize] = {};
    float midpointFpsHistory_[kHistorySize] = {};
    float memHistory_[kHistorySize] = {};
    int historyOffset_ = 0;

    // 測定用変数
    float minObservedFps_ = -1.0f;
    float maxObservedFps_ = -1.0f;
    float cachedMemoryMb_ = 0.0f;
    float memoryPollTimer_ = 0.0f;
    int frameCount_ = 0;

    std::chrono::steady_clock::time_point lastFrameTime_;
};
#endif
