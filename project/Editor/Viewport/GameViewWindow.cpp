#include "Editor/Viewport/GameViewWindow.h"
#include "Editor/Viewport/ViewportProjectionUtils.h"
#include "Engine/Zuizui.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <windows.h>
#include <algorithm>

#ifdef _USEIMGUI
#include "Engine/Graphics/PostProcess/PostProcess.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/SceneTransitionManager.h"
#include <imgui.h>
#include "Editor/Core/DebugEditor.h"

namespace {
    // ゲーム状態に応じたGameView枠線（ボーダー）の定数 (マジックナンバー排除)
    static constexpr float kGameViewBorderThickness = 4.0f;
    static constexpr ImU32 kPausedBorderColor = IM_COL32(235, 55, 55, 255);       // 一時停止中: 鮮明な赤
    static constexpr ImU32 kRunningBorderColor = IM_COL32(45, 140, 245, 255);     // 再生中: 爽やかな青
}

GameViewWindow::GameViewWindow() = default;

void GameViewWindow::ResetFrameState() {
    sIsGameViewVisible_ = false;
    sIsGameViewFocused_ = false;
    sIsMouseOnGameView_ = false;
}

void GameViewWindow::Draw(bool* show, bool* isVisible, const char* windowIdSuffix) {
    *isVisible = false;
    ResetFrameState();

    std::string windowTitle = "ゲーム画面###Game View";
    if (windowIdSuffix && windowIdSuffix[0] != '\0') {
        windowTitle += "_";
        windowTitle += windowIdSuffix;
    }

    if (ImGui::Begin(windowTitle.c_str(), show)) {
        *isVisible = true;
        sIsGameViewVisible_ = true;
        sIsGameViewFocused_ = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);

        // ゲーム画面描画エリア（内部のみWindowPaddingを0にする）
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::BeginChild("GameRenderArea", ImVec2(0, 0), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        PostProcess* postProcess = SceneManager::GetInstance()->GetPostProcess();
        if (postProcess) {
            // 子ウィンドウのサイズを取得し、アスペクト比を維持したサイズを計算
            ImVec2 contentSize = ImGui::GetContentRegionAvail();

            // ゲーム画面の本来のアスペクト比（16:9）を定数定義（マジックナンバー排除）
            constexpr float kGameAspectWidth = 16.0f;
            constexpr float kGameAspectHeight = 9.0f;
            constexpr float kGameAspectRatio = kGameAspectWidth / kGameAspectHeight;

            float width = contentSize.x;
            float height = contentSize.x / kGameAspectRatio;

            if (height > contentSize.y) {
                height = contentSize.y;
                width = contentSize.y * kGameAspectRatio;
            }

            // 中央揃え用のパディング計算
            ImVec2 cursorPadding = ImVec2(
                (contentSize.x - width) * 0.5f,
                (contentSize.y - height) * 0.5f
            );
            ImGui::SetCursorPos(cursorPadding);

            // ポストプロセスの最終結果テクスチャを描画
            D3D12_GPU_DESCRIPTOR_HANDLE finalSrv = postProcess->GetFinalSrvGpuHandle();
            ImTextureID texID = (ImTextureID)finalSrv.ptr;

            ImVec2 imgPosMin = ImGui::GetCursorScreenPos();
            ImGui::Image(texID, ImVec2(width, height));

            // マウスがゲーム描画画像上にあるか判定（ドラッグ中も判定を維持）
            sIsMouseOnGameView_ = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

            // ゲーム描画領域のサイズとスクリーン座標（左上）を保存
            sGameViewSize_ = { width, height };
            sGameViewPosMin_ = { imgPosMin.x, imgPosMin.y };

            // 現在の再生／一時停止状態を取得
            bool isPaused = false;
            if (auto debugEditor = Zuizui::GetInstance()->GetDebugEditor()) {
                isPaused = debugEditor->IsPaused();
            }

            // 外枠の色（ボーダー）を描画して、再生中（青）か停止中（赤）かを一目で判別可能にする
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            ImU32 borderColor = isPaused ? kPausedBorderColor : kRunningBorderColor;
            ImVec2 imgPosMax = ImVec2(imgPosMin.x + width, imgPosMin.y + height);

            // シーン画面遷移オーバーレイ（フェード、透明度、ワイプ）の描画
            SceneTransitionManager::GetInstance()->DrawEditorOverlay(
                drawList,
                Vector2{ imgPosMin.x, imgPosMin.y },
                Vector2{ imgPosMax.x, imgPosMax.y }
            );

            drawList->AddRect(imgPosMin, imgPosMax, borderColor, 0.0f, 0, kGameViewBorderThickness);

            // 中央座標の計算
            ImVec2 center = ImVec2(imgPosMin.x + width * 0.5f, imgPosMin.y + height * 0.5f);

            // 再生/一時停止ポップアニメーションの更新と描画
            popAnim_.Update(ImGui::GetIO().DeltaTime);
            popAnim_.Draw(ImGui::GetWindowDrawList(), center);

        } else {
            ImGui::Text("No Active PostProcess");
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
    } else {
        sIsMouseOnGameView_ = false;
    }
    ImGui::End();
}
#endif

// -------------------------------------------------------------
// 静的関数の実装（_USEIMGUIの定義に関わらず利用可能）
// -------------------------------------------------------------

bool GameViewWindow::IsMouseOnGameView() {
#ifdef _USEIMGUI
    return sIsMouseOnGameView_;
#else
    return true; // ImGuiが無ければ画面全体がゲーム画面なので常にtrue
#endif
}

Vector2 GameViewWindow::GetGameViewSize() {
#ifdef _USEIMGUI
    return sGameViewSize_;
#else
    return ViewportProjectionUtils::GetClientWindowSize();
#endif
}

Vector2 GameViewWindow::GetMousePosition() {
#ifdef _USEIMGUI
    ImVec2 mousePos = ImGui::GetMousePos();
    Vector2 localPos = Vector2{ mousePos.x - sGameViewPosMin_.x, mousePos.y - sGameViewPosMin_.y };
    if (sGameViewSize_.x > ViewportProjectionUtils::kZeroCoord && sGameViewSize_.y > ViewportProjectionUtils::kZeroCoord) {
        localPos.x = std::clamp(localPos.x, ViewportProjectionUtils::kZeroCoord, sGameViewSize_.x);
        localPos.y = std::clamp(localPos.y, ViewportProjectionUtils::kZeroCoord, sGameViewSize_.y);
    }
    return localPos;
#else
    return ViewportProjectionUtils::GetClampedClientMousePosition(GetGameViewSize());
#endif
}

Vector2 GameViewWindow::GetGameViewPosMin() {
#ifdef _USEIMGUI
    return sGameViewPosMin_;
#else
    return Vector2{ ViewportProjectionUtils::kZeroCoord, ViewportProjectionUtils::kZeroCoord };
#endif
}

bool GameViewWindow::WorldToScreen(
    const Vector3& worldPos,
    const BaseCamera* camera,
    Vector2& outScreenPos,
    float vpOffsetXRatio,
    float vpWidthRatio
) {
    return ViewportProjectionUtils::WorldToViewportScreen(
        worldPos, camera, GetGameViewPosMin(), GetGameViewSize(), outScreenPos, vpOffsetXRatio, vpWidthRatio);
}
