#ifdef _USEIMGUI
#include "Editor/Windows/PerformanceMonitorWindow.h"
#include "Engine/Zuizui.h"
#include <imgui.h>
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace {
    constexpr float kMinDeltaTimeSec = 0.0001f;
    constexpr float kMaxDeltaTimeSec = 1.0f;
    constexpr float kMaxCapFps = 60.0f;
    constexpr float kSecondsPerFrameApprox = 1.0f / 60.0f;
    constexpr float kSecondsToMs = 1000.0f;
    constexpr float kBytesPerMegabyte = 1024.0f * 1024.0f;
    constexpr float kMemoryPollIntervalSec = 0.5f;
    constexpr int kMinSamplesForRange = 10;
    constexpr float kGraphMaxFps = 90.0f;
    constexpr float kGraphMemoryMarginMb = 50.0f;
    constexpr float kLeftMargin = 50.0f;
    constexpr float kRightMargin = 80.0f;
    constexpr float kMinGraphHeight = 120.0f;
    constexpr float kMinGraphWidth = 100.0f;
    constexpr float kBottomMargin = 20.0f;
    constexpr float kTickLabelOffsetX = 5.0f;
    constexpr float kMinMaxLabelOffsetX = 5.0f;
    constexpr float kMinMaxLabelOffsetY = 12.0f;
    constexpr float kSeriesCollisionThresholdY = 12.0f;
    constexpr float kSeriesCollisionShiftY = 6.0f;
    constexpr float kRightLabelOffsetX = 5.0f;
    constexpr float kRightLabelOffsetY = 6.0f;

    constexpr ImVec4 kColorMinFps = { 1.0f, 0.4f, 0.4f, 1.0f };
    constexpr ImVec4 kColorMaxFps = { 0.4f, 1.0f, 0.4f, 1.0f };
    constexpr ImVec4 kColorMidFps = { 1.0f, 0.8f, 0.0f, 1.0f };
    constexpr ImVec4 kColorCurrentFps = { 0.0f, 1.0f, 0.2f, 1.0f };
    constexpr ImVec4 kColorMemory = { 0.2f, 0.6f, 1.0f, 1.0f };
    constexpr ImVec4 kColorTransparent = { 0.0f, 0.0f, 0.0f, 0.0f };
    constexpr ImVec4 kColorTickText = { 0.6f, 0.6f, 0.6f, 0.8f };
    constexpr ImVec4 kColorTickLine = { 1.0f, 1.0f, 1.0f, 0.08f };
    constexpr ImVec4 kColorMinLine = { 1.0f, 0.3f, 0.3f, 0.35f };
    constexpr ImVec4 kColorMaxLine = { 0.3f, 1.0f, 0.3f, 0.35f };

    float ComputeGraphY(float val, float scaleMax, float rectMinY, float rectMaxY) {
        const float t = std::clamp(val / scaleMax, 0.0f, 1.0f);
        return rectMaxY - t * (rectMaxY - rectMinY);
    }

    void DrawGraphHoverTooltip(
        const float* fpsHist,
        const float* midHist,
        const float* memHist,
        int historySize,
        int drawOffset,
        const ImVec2& rectMin,
        const ImVec2& rectMax) {
        const ImVec2 mousePos = ImGui::GetMousePos();
        const float fraction = (mousePos.x - rectMin.x) / (rectMax.x - rectMin.x);
        const int hoveredDataIdx = std::clamp(static_cast<int>(fraction * historySize), 0, historySize - 1);
        const int actualIdx = (drawOffset + hoveredDataIdx) % historySize;

        ImGui::BeginTooltip();
        const int framesAgo = historySize - 1 - hoveredDataIdx;
        ImGui::Text(
            "Time: %d frames ago (approx. %.1fs ago)",
            framesAgo,
            static_cast<float>(framesAgo) * kSecondsPerFrameApprox);
        ImGui::Separator();
        ImGui::TextColored(kColorCurrentFps, "Current: %.1f FPS", fpsHist[actualIdx]);
        ImGui::TextColored(kColorMidFps, "Midpoint: %.1f FPS", midHist[actualIdx]);
        ImGui::TextColored(kColorMemory, "Memory: %.1f MB", memHist[actualIdx]);
        ImGui::EndTooltip();
    }
}

PerformanceMonitorWindow::PerformanceMonitorWindow() {
    lastFrameTime_ = std::chrono::steady_clock::now();
}

PerformanceMonitorWindow::FrameSample PerformanceMonitorWindow::SampleFrameMetrics() {
    float realDeltaTime = Zuizui::GetInstance()->GetDxCommon()->GetDeltaTime();
    realDeltaTime = std::clamp(realDeltaTime, kMinDeltaTimeSec, kMaxDeltaTimeSec);

    const float rawFps = 1.0f / realDeltaTime;
    const float currentFps = (rawFps > kMaxCapFps) ? kMaxCapFps : rawFps;
    const float currentMs = realDeltaTime * kSecondsToMs;

    memoryPollTimer_ -= realDeltaTime;
    if (memoryPollTimer_ <= 0.0f || cachedMemoryMb_ == 0.0f) {
        PROCESS_MEMORY_COUNTERS pmc{};
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            cachedMemoryMb_ = static_cast<float>(pmc.WorkingSetSize) / kBytesPerMegabyte;
        }
        memoryPollTimer_ = kMemoryPollIntervalSec;
    }

    fpsHistory_[historyOffset_] = currentFps;
    memHistory_[historyOffset_] = cachedMemoryMb_;
    frameCount_++;

    float minFpsVal = currentFps;
    float maxFpsVal = currentFps;
    if (frameCount_ > kMinSamplesForRange) {
        minFpsVal = fpsHistory_[0];
        maxFpsVal = fpsHistory_[0];
        for (int i = 1; i < kHistorySize; ++i) {
            if (fpsHistory_[i] <= 0.0f) continue;
            if (fpsHistory_[i] < minFpsVal) {
                minFpsVal = fpsHistory_[i];
            }
            if (fpsHistory_[i] > maxFpsVal) {
                maxFpsVal = fpsHistory_[i];
            }
        }
    }
    if (maxFpsVal > kMaxCapFps) {
        maxFpsVal = kMaxCapFps;
    }

    const float midpointFps = (maxFpsVal + minFpsVal) * 0.5f;
    const int lastWriteIdx = (historyOffset_ + kHistorySize - 1) % kHistorySize;
    midpointFpsHistory_[lastWriteIdx] = midpointFps;
    historyOffset_ = (historyOffset_ + 1) % kHistorySize;

    FrameSample sample{};
    sample.fps = currentFps;
    sample.latencyMs = currentMs;
    sample.memoryMb = cachedMemoryMb_;
    sample.minFps = minFpsVal;
    sample.maxFps = maxFpsVal;
    sample.midpointFps = midpointFps;
    return sample;
}

void PerformanceMonitorWindow::DrawMetricsSummary(const FrameSample& sample) const {
    ImGui::Text("FPS: %.1f", sample.fps);
    ImGui::SameLine();
    ImGui::TextColored(kColorMinFps, " (Min: %.1f)", sample.minFps);
    ImGui::SameLine();
    ImGui::TextColored(kColorMaxFps, " Max: %.1f", sample.maxFps);
    ImGui::SameLine();
    ImGui::TextColored(kColorMidFps, " Mid: %.1f", sample.midpointFps);

    ImGui::Text("レイテンシ: %.2f ms", sample.latencyMs);
    ImGui::Text("メモリ使用量: %.1f MB", sample.memoryMb);
}

void PerformanceMonitorWindow::DrawPerformanceGraph(const FrameSample& sample) const {
    float maxMem = kDefaultMaxMem;
    for (int i = 0; i < kHistorySize; ++i) {
        if (memHistory_[i] > maxMem) {
            maxMem = memHistory_[i];
        }
    }
    const float graphMaxMem = maxMem + kGraphMemoryMarginMb;

    ImGui::Text("パフォーマンス推移グラフ");

    const float totalWidth = ImGui::GetContentRegionAvail().x;
    const float graphHeight = (std::max)(kMinGraphHeight, ImGui::GetContentRegionAvail().y - kBottomMargin);
    ImGui::Dummy(ImVec2(totalWidth, graphHeight));

    const ImVec2 containerMin = ImGui::GetItemRectMin();
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    const float graphWidth = (std::max)(kMinGraphWidth, totalWidth - (kLeftMargin + kRightMargin));
    const ImVec2 graphSize = ImVec2(graphWidth, graphHeight);
    const ImVec2 plotPos = ImVec2(containerMin.x + kLeftMargin, containerMin.y);

    ImGui::SetCursorScreenPos(plotPos);
    ImGui::PushStyleColor(ImGuiCol_PlotLines, kColorCurrentFps);
    ImGui::PlotLines("##CurrentFPS", fpsHistory_, kHistorySize, historyOffset_, nullptr, 0.0f, kGraphMaxFps, graphSize);
    ImGui::PopStyleColor();

    ImGui::SetCursorScreenPos(plotPos);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kColorTransparent);
    ImGui::PushStyleColor(ImGuiCol_PlotLines, kColorMidFps);
    ImGui::PlotLines("##MidpointFPS", midpointFpsHistory_, kHistorySize, historyOffset_, nullptr, 0.0f, kGraphMaxFps, graphSize);
    ImGui::PopStyleColor(2);

    ImGui::SetCursorScreenPos(plotPos);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, kColorTransparent);
    ImGui::PushStyleColor(ImGuiCol_PlotLines, kColorMemory);
    ImGui::PlotLines("##MemGraph", memHistory_, kHistorySize, historyOffset_, nullptr, 0.0f, graphMaxMem, graphSize);
    ImGui::PopStyleColor(2);

    const bool isGraphHovered = ImGui::IsItemHovered();
    const ImVec2 rectMin = ImGui::GetItemRectMin();
    const ImVec2 rectMax = ImGui::GetItemRectMax();

    // 左側目盛りと水平グリッド補助線
    constexpr float kFpsTickValues[] = { 0.0f, 30.0f, 60.0f };
    const ImU32 tickTextColor = ImGui::ColorConvertFloat4ToU32(kColorTickText);
    const ImU32 tickLineColor = ImGui::ColorConvertFloat4ToU32(kColorTickLine);

    for (float val : kFpsTickValues) {
        const float yPos = ComputeGraphY(val, kGraphMaxFps, rectMin.y, rectMax.y);
        char tickText[16];
        sprintf_s(tickText, "%.0fFPS", val);
        const ImVec2 textSize = ImGui::CalcTextSize(tickText);
        const float textX = rectMin.x - textSize.x - kTickLabelOffsetX;
        const float textY = yPos - textSize.y * 0.5f;

        if (textX >= containerMin.x) {
            drawList->AddText(ImVec2(textX, textY), tickTextColor, tickText);
        }
        drawList->AddLine(ImVec2(rectMin.x, yPos), ImVec2(rectMax.x, yPos), tickLineColor, 1.0f);
    }

    if (sample.minFps >= 0.0f && sample.maxFps >= 0.0f) {
        const float yMinLine = ComputeGraphY(sample.minFps, kGraphMaxFps, rectMin.y, rectMax.y);
        const float yMaxLine = ComputeGraphY(sample.maxFps, kGraphMaxFps, rectMin.y, rectMax.y);
        const ImU32 minColor = ImGui::ColorConvertFloat4ToU32(kColorMinLine);
        const ImU32 maxColor = ImGui::ColorConvertFloat4ToU32(kColorMaxLine);

        drawList->AddLine(ImVec2(rectMin.x, yMinLine), ImVec2(rectMax.x, yMinLine), minColor, 1.0f);
        drawList->AddLine(ImVec2(rectMin.x, yMaxLine), ImVec2(rectMax.x, yMaxLine), maxColor, 1.0f);
        drawList->AddText(ImVec2(rectMin.x + kMinMaxLabelOffsetX, yMinLine - kMinMaxLabelOffsetY), minColor, "Min FPS");
        drawList->AddText(ImVec2(rectMin.x + kMinMaxLabelOffsetX, yMaxLine - kMinMaxLabelOffsetY), maxColor, "Max FPS");
    }

    float yCurrent = ComputeGraphY(sample.fps, kGraphMaxFps, rectMin.y, rectMax.y);
    float yMidpoint = ComputeGraphY(sample.midpointFps, kGraphMaxFps, rectMin.y, rectMax.y);
    const float yMemory = ComputeGraphY(sample.memoryMb, graphMaxMem, rectMin.y, rectMax.y);

    if (std::abs(yCurrent - yMidpoint) < kSeriesCollisionThresholdY) {
        if (yCurrent < yMidpoint) {
            yCurrent -= kSeriesCollisionShiftY;
            yMidpoint += kSeriesCollisionShiftY;
        } else {
            yCurrent += kSeriesCollisionShiftY;
            yMidpoint -= kSeriesCollisionShiftY;
        }
    }

    const float labelX = rectMax.x + kRightLabelOffsetX;
    drawList->AddText(
        ImVec2(labelX, yCurrent - kRightLabelOffsetY),
        ImGui::ColorConvertFloat4ToU32(kColorCurrentFps),
        "Current");
    drawList->AddText(
        ImVec2(labelX, yMidpoint - kRightLabelOffsetY),
        ImGui::ColorConvertFloat4ToU32(kColorMidFps),
        "Midpoint");
    drawList->AddText(
        ImVec2(labelX, yMemory - kRightLabelOffsetY),
        ImGui::ColorConvertFloat4ToU32(kColorMemory),
        "Memory");

    if (isGraphHovered) {
        DrawGraphHoverTooltip(fpsHistory_, midpointFpsHistory_, memHistory_, kHistorySize, historyOffset_, rectMin, rectMax);
    }
}

void PerformanceMonitorWindow::Draw(bool* show, const char* windowIdSuffix) {
    std::string windowTitle = "パフォーマンス監視###Performance Monitor";
    if (windowIdSuffix && windowIdSuffix[0] != '\0') {
        windowTitle += "_";
        windowTitle += windowIdSuffix;
    }

    if (!ImGui::Begin(windowTitle.c_str(), show)) {
        ImGui::End();
        return;
    }

    const FrameSample sample = SampleFrameMetrics();
    DrawMetricsSummary(sample);
    ImGui::Separator();
    DrawPerformanceGraph(sample);

    ImGui::End();
}
#endif
