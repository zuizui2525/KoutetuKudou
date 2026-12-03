#ifdef _USEIMGUI
#include "Editor/MapStudio/MapStudioWindow.h"
#include "Editor/Core/EditorNotification.h"
#include "Scripts/Stage/MapAssetSerializer.h"
#include "Scripts/Stage/MapRendererScript.h"
#include <imgui.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <windows.h>
#include <commdlg.h>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kDefaultWindowWidth  = 1100.0f;
    constexpr float kDefaultWindowHeight = 750.0f;
    constexpr float kMinViewportHeight   = 150.0f;
    constexpr float kControlBarHeight    = 76.0f;
    constexpr float kMapNameInputWidth   = 180.0f;
    constexpr float kInspectorIndent     = 8.0f;

    constexpr int   kMinGridWidth       = 10;
    constexpr int   kMaxGridWidth       = 60;
    constexpr int   kMinGridHeight      = 10;
    constexpr int   kMaxGridHeight      = 100;
    constexpr float kMinTileSize        = 2.0f;
    constexpr float kMaxTileSize        = 10.0f;
    constexpr float kMinBuildingHeight  = 4.0f;
    constexpr float kMaxBuildingHeight  = 40.0f;

    constexpr ImVec4 kSplitterColorNormal  = { 0.20f, 0.21f, 0.24f, 0.6f };
    constexpr ImVec4 kSplitterColorHovered = { 0.35f, 0.60f, 0.95f, 0.9f };
    constexpr ImVec4 kSplitterColorActive  = { 0.25f, 0.70f, 1.00f, 1.0f };
    constexpr ImVec4 kInspectorHeaderColor = { 0.40f, 0.75f, 1.00f, 1.0f };
    constexpr ImVec4 kWarningTextColor     = { 1.00f, 0.40f, 0.40f, 1.0f };
    constexpr ImVec4 kStatusSuccessColor   = { 0.20f, 1.00f, 0.30f, 1.0f };
    constexpr ImVec4 kStatusErrorColor     = { 1.00f, 0.30f, 0.30f, 1.0f };

    constexpr const char* kDefaultInitialMapPath = "resources/Maps/Stage1_Area0.json";
    constexpr const char* kMapDirPrefix          = "resources/Maps/";
    constexpr const char* kJsonExtension         = ".json";
    constexpr size_t kOverlayBufSize             = 128;

    std::string WideToUTF8(const std::wstring& wstr) {
        if (wstr.empty()) return "";
        const int sizeNeeded = ::WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()), nullptr, 0, nullptr, nullptr);
        if (sizeNeeded <= 0) return "";
        std::string strTo(static_cast<size_t>(sizeNeeded), '\0');
        ::WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()), strTo.data(), sizeNeeded, nullptr, nullptr);
        return strTo;
    }
}

MapStudioWindow::MapStudioWindow() {
    cameraController_ = std::make_unique<MapStudioCameraController>();
    previewRenderer_  = std::make_unique<MapStudioPreviewRenderer>();
    cameraController_->ResetCamera(mapGrid_);
}

MapStudioWindow::~MapStudioWindow() {
    gimmickInspector_.reset();
    gimmickEditor_.reset();
    gimmickRenderer_.reset();
    if (previewRenderer_) {
        previewRenderer_->ReleaseResources();
        previewRenderer_.reset();
    }
    cameraController_.reset();
}

bool MapStudioWindow::Initialize() {
    if (isInitialized_) return true;

    if (!cameraController_) {
        cameraController_ = std::make_unique<MapStudioCameraController>();
    }
    if (!previewRenderer_) {
        previewRenderer_ = std::make_unique<MapStudioPreviewRenderer>();
    }
    if (!previewRenderer_->Initialize(mapGrid_)) {
        return false;
    }

    gimmickRenderer_  = std::make_unique<MapStudioGimmickRenderer>();
    gimmickEditor_    = std::make_unique<MapStudioGimmickEditor>();
    gimmickInspector_ = std::make_unique<MapStudioGimmickInspector>();

    cameraController_->ResetCamera(mapGrid_);
    OpenMapAsset(kDefaultInitialMapPath);

    isInitialized_ = true;
    return true;
}

void MapStudioWindow::RenderPreview(ID3D12GraphicsCommandList* cmdList) {
    if (!isInitialized_ || !previewRenderer_ || !cameraController_) {
        return;
    }

    MapStudioRenderContext ctx{};
    ctx.camera                = cameraController_->GetCamera();
    ctx.mapGrid               = &mapGrid_;
    ctx.gimmickRenderer       = gimmickRenderer_.get();
    ctx.gimmickDisplayOptions = gimmickDisplayOptions_;
    ctx.selectedGimmick       = selectedGimmick_;
    ctx.gimmickHoverPreview   = gimmickHoverPreview_;
    ctx.activeTool            = gimmickEditor_ ? gimmickEditor_->GetActiveTool() : StudioTool::BuildingPlace;
    ctx.showBuildings         = showBuildings_;
    ctx.isHoveredValid        = isHoveredValid_;
    ctx.hoveredGridX          = hoveredGridX_;
    ctx.hoveredGridZ          = hoveredGridZ_;
    ctx.bgColorIndex          = selectedBgColorIndex_;

    previewRenderer_->Render(cmdList, ctx);
}

void MapStudioWindow::Draw(bool* open, ID3D12GraphicsCommandList* cmdList) {
    if (!open || !(*open)) {
        isOpen_ = false;
        return;
    }
    isOpen_ = true;

    if (!isInitialized_) {
        if (!Initialize()) {
            return;
        }
    }

    // ビューポート操作中やホバー中はフローティング時のウィンドウ誤移動を抑止
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_MenuBar;
    const bool isNavigating = cameraController_ && cameraController_->IsNavigating();
    if (isViewportHovered_ || isNavigating) {
        windowFlags |= ImGuiWindowFlags_NoMove;
    }

    ImGui::SetNextWindowSize(ImVec2(kDefaultWindowWidth, kDefaultWindowHeight), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Map Studio (3Dマップエディター)###MapStudio", open, windowFlags)) {
        HandleKeyboardShortcuts();
        DrawToolbar();

        const float availableWidth = ImGui::GetContentRegionAvail().x;
        const float maxInspectorWidth = (std::max)(kMinInspectorWidth, availableWidth - kMinViewportWidth - kSplitterWidth);
        inspectorWidth_ = std::clamp(inspectorWidth_, kMinInspectorWidth, maxInspectorWidth);
        const float leftWidth = (std::max)(kMinViewportWidth, availableWidth - inspectorWidth_ - kSplitterWidth);

        // 左ペイン (メインビューポート + 下部操作バー)
        ImGui::BeginChild("ViewportArea", ImVec2(leftWidth, kZero), false);
        {
            DrawViewport();
            DrawControlBar();
        }
        ImGui::EndChild();

        ImGui::SameLine(kZero, kZero);

        // 境界スプリッター
        ImGui::PushStyleColor(ImGuiCol_Button, kSplitterColorNormal);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kSplitterColorHovered);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, kSplitterColorActive);
        ImGui::Button("##vsplitter", ImVec2(kSplitterWidth, -1.0f));
        ImGui::PopStyleColor(3);

        if (ImGui::IsItemActive()) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
            inspectorWidth_ -= ImGui::GetIO().MouseDelta.x;
            inspectorWidth_ = std::clamp(inspectorWidth_, kMinInspectorWidth, maxInspectorWidth);
        }

        ImGui::SameLine(kZero, kZero);

        // 右ペイン (スタジオ・インスペクター)
        ImGui::BeginChild("InspectorArea", ImVec2(kZero, kZero), true);
        {
            DrawStudioInspector();
        }
        ImGui::EndChild();
    } else {
        isViewportHovered_ = false;
    }
    ImGui::End();

    // 今フレームのカメラ入力・ビル配置・ギミック編集・背景色設定をすべて確定してから
    // 同じフレーム内にオフスクリーン 3D プレビューを描画（DrawImGui 実行時に遅延ゼロで反映）
    RenderPreview(cmdList);
}

void MapStudioWindow::DrawToolbar() {
    if (ImGui::BeginMenuBar()) {
        if (ImGui::MenuItem("カメラリセット") && cameraController_) {
            cameraController_->ResetCamera(mapGrid_);
        }
        if (ImGui::MenuItem("見下ろし視点 (Top-down)") && cameraController_) {
            cameraController_->SetTopDownView(mapGrid_);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("元に戻す (Ctrl+Z)", nullptr, false, !undoStack_.empty())) {
            ExecuteUndo();
        }
        if (ImGui::MenuItem("やり直す (Ctrl+Y)", nullptr, false, !redoStack_.empty())) {
            ExecuteRedo();
        }
        ImGui::EndMenuBar();
    }

    ImGui::Text("マップ名:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(kMapNameInputWidth);
    if (ImGui::InputText("##MapName", mapNameBuffer_, sizeof(mapNameBuffer_))) {
        currentMapName_ = mapNameBuffer_;
    }

    ImGui::SameLine();
    if (ImGui::Button("JSON保存")) {
        SaveMapAsset(std::string(kMapDirPrefix) + currentMapName_ + kJsonExtension);
    }

    ImGui::SameLine();
    if (ImGui::Button("JSON読込")) {
        OpenMapAsset(std::string(kMapDirPrefix) + currentMapName_ + kJsonExtension);
    }

    ImGui::SameLine();
    const size_t buildingCount = mapGrid_.GetBuildingCount();
    ImGui::TextDisabled(" | ビル: %zu 棟 | 敵: %zu | トラップ: %zu (%d x %d)",
        buildingCount, mapGrid_.enemySpawns.size(), mapGrid_.restraintTraps.size(), mapGrid_.width, mapGrid_.height);

    ImGui::Separator();
}

void MapStudioWindow::DrawViewport() {
    const ImVec2 contentSize = ImGui::GetContentRegionAvail();
    const float vpHeight = (std::max)(kMinViewportHeight, contentSize.y - kControlBarHeight);
    const float vpWidth  = contentSize.x;
    viewportSize_ = { vpWidth, vpHeight };

    // プレビューテクスチャを描画
    const ImTextureID texID = previewRenderer_
        ? static_cast<ImTextureID>(previewRenderer_->GetSrvGpuHandle().ptr)
        : static_cast<ImTextureID>(0);
    const ImVec2 cursorPos = ImGui::GetCursorScreenPos();
    viewportScreenPos_ = { cursorPos.x, cursorPos.y };
    ImGui::Image(texID, ImVec2(vpWidth, vpHeight));

    isViewportHovered_ = ImGui::IsItemHovered();

    // 1. 最新フレームのビューポートサイズとホバー状態でカメラ入力を即時更新
    if (cameraController_) {
        cameraController_->UpdateInput(isViewportHovered_, viewportSize_);
    }

    ImGuiIO& io = ImGui::GetIO();
    const bool isNavigating = (cameraController_ && cameraController_->IsNavigating()) ||
                              ImGui::IsMouseDown(ImGuiMouseButton_Right) ||
                              ImGui::IsMouseDown(ImGuiMouseButton_Middle);

    // 2. 3D 地面レイキャスト (カメラ操作中以外で判定)
    if (isViewportHovered_ && !isNavigating && cameraController_) {
        const Vector2 mouseLocal = { io.MousePos.x - viewportScreenPos_.x, io.MousePos.y - viewportScreenPos_.y };
        isHoveredValid_ = cameraController_->PerformGroundRaycastLocal(
            mapGrid_, mouseLocal, viewportSize_, hoveredLocalPos_, hoveredGridX_, hoveredGridZ_);
    } else {
        isHoveredValid_ = false;
    }

    const StudioTool activeTool = gimmickEditor_ ? gimmickEditor_->GetActiveTool() : StudioTool::BuildingPlace;
    const bool isBuildingTool = MapStudioGimmickEditor::IsBuildingTool(activeTool);

    // 3. 左クリック／ドラッグによる編集操作（ビルツール／ギミックツール分岐）
    if (isBuildingTool) {
        gimmickHoverPreview_ = StudioGimmickHoverPreview{};
        if (isViewportHovered_ && !isNavigating && ImGui::IsMouseDown(ImGuiMouseButton_Left) && isHoveredValid_) {
            if (hoveredGridX_ != lastEditedGridX_ || hoveredGridZ_ != lastEditedGridZ_) {
                if (activeTool == StudioTool::BuildingPlace) {
                    PlaceBuilding(hoveredGridX_, hoveredGridZ_);
                } else {
                    RemoveBuilding(hoveredGridX_, hoveredGridZ_);
                }
                lastEditedGridX_ = hoveredGridX_;
                lastEditedGridZ_ = hoveredGridZ_;
            }
        } else if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            CommitPendingBuildingBatch();
        }
    } else {
        CommitPendingBuildingBatch();

        if (gimmickEditor_) {
            StudioGimmickEditResult editResult{};
            gimmickEditor_->HandleViewportInteraction(
                mapGrid_,
                selectedGimmick_,
                gimmickHoverPreview_,
                gimmickDisplayOptions_,
                isViewportHovered_,
                isNavigating,
                isHoveredValid_,
                hoveredLocalPos_,
                editResult);
            ApplyGimmickEditResult(editResult);
        }
    }

    // 4. 画面内オーバーレイUI (ギミック2Dラベル・操作ガイド・座標表示)
    DrawViewportOverlays(vpWidth, vpHeight);
}

void MapStudioWindow::DrawViewportOverlays(float vpWidth, float vpHeight) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (!drawList || vpWidth <= kZero || vpHeight <= kZero) {
        return;
    }

    if (gimmickRenderer_ && cameraController_ && cameraController_->GetCamera()) {
        gimmickRenderer_->DrawViewportLabels(
            drawList,
            cameraController_->GetCamera(),
            viewportScreenPos_,
            viewportSize_,
            mapGrid_,
            gimmickDisplayOptions_,
            selectedGimmick_);
    }

    constexpr ImU32 kBannerBg         = IM_COL32(16, 20, 28, 200);
    constexpr ImU32 kBannerBorder     = IM_COL32(50, 70, 95, 220);
    constexpr ImU32 kTextColor        = IM_COL32(230, 235, 245, 240);
    constexpr ImU32 kSubTextColor     = IM_COL32(160, 190, 220, 230);
    constexpr ImU32 kHighlightColor   = IM_COL32(80, 200, 255, 255);
    constexpr ImU32 kOutOfRangeBg     = IM_COL32(35, 18, 20, 220);
    constexpr ImU32 kOutOfRangeBorder = IM_COL32(220, 80, 80, 255);
    constexpr ImU32 kOutOfRangeText   = IM_COL32(255, 120, 120, 255);

    constexpr float kBannerMargin    = 10.0f;
    constexpr float kBannerPadX      = 16.0f;
    constexpr float kBannerTextPadX  = 8.0f;
    constexpr float kBannerTextPadY  = 4.0f;
    constexpr float kBannerRounding  = 4.0f;
    constexpr float kBanner1Height   = 24.0f;
    constexpr float kBanner2TopY     = 38.0f;
    constexpr float kBanner2Height   = 22.0f;
    constexpr float kBanner2TextPadY = 3.0f;
    constexpr float kCoordRightPad   = 24.0f;

    const StudioTool activeTool = gimmickEditor_ ? gimmickEditor_->GetActiveTool() : StudioTool::BuildingPlace;
    const bool isBuildingTool = MapStudioGimmickEditor::IsBuildingTool(activeTool);

    // (A) 操作ガイドバナー
    std::string guideText = "中ドラッグ: Orbit | Shift+中: Pan | ホイール: Zoom | 右+WASD: 移動 | 左: ";
    guideText += MapStudioGimmickEditor::GetToolGuideName(activeTool);
    if (!isBuildingTool && gimmickEditor_) {
        guideText += " [";
        guideText += MapStudioGimmickEditor::GetSnapModeLabel(gimmickEditor_->GetSnapMode());
        guideText += "]";
    }
    const ImVec2 guideSize = ImGui::CalcTextSize(guideText.c_str());
    const ImVec2 banner1Min = ImVec2(viewportScreenPos_.x + kBannerMargin, viewportScreenPos_.y + kBannerMargin);
    const ImVec2 banner1Max = ImVec2(banner1Min.x + guideSize.x + kBannerPadX, banner1Min.y + kBanner1Height);
    drawList->AddRectFilled(banner1Min, banner1Max, kBannerBg, kBannerRounding);
    drawList->AddRect(banner1Min, banner1Max, kBannerBorder, kBannerRounding);
    drawList->AddText(ImVec2(banner1Min.x + kBannerTextPadX, banner1Min.y + kBannerTextPadY), kTextColor, guideText.c_str());

    // (B) ステージ範囲バナー
    const float totalW = static_cast<float>(mapGrid_.width)  * mapGrid_.tileSize;
    const float totalH = static_cast<float>(mapGrid_.height) * mapGrid_.tileSize;
    char stageInfoBuf[kOverlayBufSize];
    std::snprintf(stageInfoBuf, sizeof(stageInfoBuf),
        "ステージ範囲: 幅%.0fm (%dマス) x 奥行%.0fm (%dマス) | 手前(緑):START -> 奥(黄):GOAL",
        totalW, mapGrid_.width, totalH, mapGrid_.height);
    const ImVec2 stageInfoSize = ImGui::CalcTextSize(stageInfoBuf);
    const ImVec2 banner2Min = ImVec2(viewportScreenPos_.x + kBannerMargin, viewportScreenPos_.y + kBanner2TopY);
    const ImVec2 banner2Max = ImVec2(banner2Min.x + stageInfoSize.x + kBannerPadX, banner2Min.y + kBanner2Height);
    drawList->AddRectFilled(banner2Min, banner2Max, kBannerBg, kBannerRounding);
    drawList->AddRect(banner2Min, banner2Max, kBannerBorder, kBannerRounding);
    drawList->AddText(ImVec2(banner2Min.x + kBannerTextPadX, banner2Min.y + kBanner2TextPadY), kSubTextColor, stageInfoBuf);

    // (C) ホバー中3D座標表示
    if (isHoveredValid_) {
        char coordBuf[kOverlayBufSize];
        bool isBlockedHighlight = false;
        if (isBuildingTool) {
            const float startX = -totalW * kHalf;
            const float startZ = -totalH * kHalf;
            const float worldX = startX + (static_cast<float>(hoveredGridX_) + kHalf) * mapGrid_.tileSize;
            const float worldZ = startZ + (static_cast<float>(hoveredGridZ_) + kHalf) * mapGrid_.tileSize;
            std::snprintf(coordBuf, sizeof(coordBuf), "3Dグリッド: [%d, %d] (X: %.1fm, Z: %.1fm) [枠内]",
                hoveredGridX_, hoveredGridZ_, worldX, worldZ);
        } else if (gimmickEditor_) {
            const Vector3 snappedPos = gimmickEditor_->SnapAndClampGroundPos(mapGrid_, hoveredLocalPos_);
            isBlockedHighlight = gimmickEditor_->IsBlockedByBuilding(mapGrid_, snappedPos);
            std::snprintf(coordBuf, sizeof(coordBuf), "ギミック座標: (X: %.2fm, Z: %.2fm) [%s]",
                snappedPos.x, snappedPos.z, isBlockedHighlight ? "ビル干渉/配置不可" : "配置可");
        } else {
            std::snprintf(coordBuf, sizeof(coordBuf), "ローカル座標: (X: %.2fm, Z: %.2fm)",
                hoveredLocalPos_.x, hoveredLocalPos_.z);
        }

        const ImVec2 coordSize = ImGui::CalcTextSize(coordBuf);
        const ImVec2 cMin = ImVec2(viewportScreenPos_.x + vpWidth - coordSize.x - kCoordRightPad, viewportScreenPos_.y + kBannerMargin);
        const ImVec2 cMax = ImVec2(viewportScreenPos_.x + vpWidth - kBannerMargin, viewportScreenPos_.y + kBannerMargin + kBanner1Height);
        drawList->AddRectFilled(cMin, cMax, isBlockedHighlight ? kOutOfRangeBg : kBannerBg, kBannerRounding);
        drawList->AddRect(cMin, cMax, isBlockedHighlight ? kOutOfRangeBorder : kHighlightColor, kBannerRounding);
        drawList->AddText(ImVec2(cMin.x + kBannerTextPadX, cMin.y + kBannerTextPadY),
            isBlockedHighlight ? kOutOfRangeText : kHighlightColor, coordBuf);
    } else if (isViewportHovered_ && !ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        const char* outText = "枠外 (配置不可エリア)";
        const ImVec2 outSize = ImGui::CalcTextSize(outText);
        const ImVec2 cMin = ImVec2(viewportScreenPos_.x + vpWidth - outSize.x - kCoordRightPad, viewportScreenPos_.y + kBannerMargin);
        const ImVec2 cMax = ImVec2(viewportScreenPos_.x + vpWidth - kBannerMargin, viewportScreenPos_.y + kBannerMargin + kBanner1Height);
        drawList->AddRectFilled(cMin, cMax, kOutOfRangeBg, kBannerRounding);
        drawList->AddRect(cMin, cMax, kOutOfRangeBorder, kBannerRounding);
        drawList->AddText(ImVec2(cMin.x + kBannerTextPadX, cMin.y + kBannerTextPadY), kOutOfRangeText, outText);
    }
}

void MapStudioWindow::DrawControlBar() {
    constexpr float kBuildBtnWidth = 96.0f;
    constexpr float kEraseBtnWidth = 104.0f;
    constexpr float kRow1BtnHeight = 24.0f;
    constexpr float kBgComboWidth  = 128.0f;
    constexpr ImVec4 kBuildActiveColor = { 0.20f, 0.65f, 0.30f, 1.0f };
    constexpr ImVec4 kEraseActiveColor = { 0.75f, 0.25f, 0.25f, 1.0f };

    ImGui::Spacing();

    const StudioTool activeTool = gimmickEditor_ ? gimmickEditor_->GetActiveTool() : StudioTool::BuildingPlace;

    // 1段目: ビル編集ツール ＆ ビュー操作
    const bool isBuilding = (activeTool == StudioTool::BuildingPlace);
    if (isBuilding) {
        ImGui::PushStyleColor(ImGuiCol_Button, kBuildActiveColor);
    }
    if (ImGui::Button("■ ビル配置", ImVec2(kBuildBtnWidth, kRow1BtnHeight))) {
        if (gimmickEditor_) {
            gimmickEditor_->SetActiveTool(StudioTool::BuildingPlace);
        }
    }
    if (isBuilding) {
        ImGui::PopStyleColor();
    }

    ImGui::SameLine();

    const bool isEmpty = (activeTool == StudioTool::BuildingErase);
    if (isEmpty) {
        ImGui::PushStyleColor(ImGuiCol_Button, kEraseActiveColor);
    }
    if (ImGui::Button("□ 空白(消去)", ImVec2(kEraseBtnWidth, kRow1BtnHeight))) {
        if (gimmickEditor_) {
            gimmickEditor_->SetActiveTool(StudioTool::BuildingErase);
        }
    }
    if (isEmpty) {
        ImGui::PopStyleColor();
    }

    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    int bgPresetCount = 0;
    const char* const* bgPresetNames = MapStudioPreviewRenderer::GetBgColorPresetNames(bgPresetCount);
    ImGui::SetNextItemWidth(kBgComboWidth);
    ImGui::Combo("##BgColor", &selectedBgColorIndex_, bgPresetNames, bgPresetCount);

    ImGui::SameLine();
    if (ImGui::Button("見下ろし視点", ImVec2(kZero, kRow1BtnHeight)) && cameraController_) {
        cameraController_->SetTopDownView(mapGrid_);
    }
    ImGui::SameLine();
    if (ImGui::Button("カメラリセット", ImVec2(kZero, kRow1BtnHeight)) && cameraController_) {
        cameraController_->ResetCamera(mapGrid_);
    }

    // 2段目: ステージギミック配置・編集ツール ＆ スナップ切替
    if (gimmickInspector_ && gimmickEditor_) {
        gimmickInspector_->DrawGimmickToolBar(*gimmickEditor_);
    }
}

void MapStudioWindow::DrawStudioInspector() {
    ImGui::TextColored(kInspectorHeaderColor, "スタジオ・インスペクター");
    ImGui::Separator();

    // ▼ 1. マップ基本設定
    if (ImGui::CollapsingHeader("1. マップ基本設定 (Map Grid)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent(kInspectorIndent);
        int w = mapGrid_.width;
        int h = mapGrid_.height;
        float ts = mapGrid_.tileSize;

        if (ImGui::SliderInt("幅 (Xマス)##GridW", &w, kMinGridWidth, kMaxGridWidth)) {
            mapGrid_.ResetTiles(w, h);
            if (previewRenderer_) {
                previewRenderer_->MarkBuildingMeshDirty();
                previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
            }
        }
        if (ImGui::SliderInt("奥行き (Zマス)##GridH", &h, kMinGridHeight, kMaxGridHeight)) {
            mapGrid_.ResetTiles(w, h);
            if (previewRenderer_) {
                previewRenderer_->MarkBuildingMeshDirty();
                previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
            }
        }
        if (ImGui::SliderFloat("マスサイズ (m)##GridTileSize", &ts, kMinTileSize, kMaxTileSize, "%.1f m")) {
            mapGrid_.tileSize = ts;
            if (previewRenderer_) {
                previewRenderer_->MarkBuildingMeshDirty();
                previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
            }
        }

        ImGui::TextDisabled("総ワールドサイズ: %.0f m x %.0f m",
            static_cast<float>(mapGrid_.width) * mapGrid_.tileSize,
            static_cast<float>(mapGrid_.height) * mapGrid_.tileSize);
        ImGui::Unindent(kInspectorIndent);
    }

    // ▼ 2. ビル設定
    if (ImGui::CollapsingHeader("2. ビル設定 (Building Settings)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent(kInspectorIndent);
        if (ImGui::SliderFloat("ビルの高さ (m)##BldgH", &mapGrid_.buildingHeight, kMinBuildingHeight, kMaxBuildingHeight, "%.1f m")) {
            if (previewRenderer_) {
                previewRenderer_->MarkBuildingMeshDirty();
            }
        }
        float col[4] = { mapGrid_.buildingColor.x, mapGrid_.buildingColor.y, mapGrid_.buildingColor.z, mapGrid_.buildingColor.w };
        if (ImGui::ColorEdit4("ビルの色##BldgCol", col)) {
            mapGrid_.buildingColor = { col[0], col[1], col[2], col[3] };
        }
        ImGui::Unindent(kInspectorIndent);
    }

    // ▼ 2.5 表示レイヤー切替
    if (ImGui::CollapsingHeader("表示レイヤー (Display Layers)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent(kInspectorIndent);
        ImGui::Checkbox("ビル表示##LayerShowBuildings", &showBuildings_);
        ImGui::SameLine();
        ImGui::Checkbox("2Dラベル##LayerShowLabels2D", &gimmickDisplayOptions_.showLabels2D);
        ImGui::Checkbox("敵スポーン円##LayerShowEnemies", &gimmickDisplayOptions_.showEnemySpawns);
        ImGui::SameLine();
        ImGui::Checkbox("拘束トラップ檻##LayerShowTraps", &gimmickDisplayOptions_.showRestraintTraps);
        ImGui::TextDisabled("配置済み: 敵 %zu 箇所 / トラップ %zu 箇所",
            mapGrid_.enemySpawns.size(), mapGrid_.restraintTraps.size());
        ImGui::Unindent(kInspectorIndent);
    }

    // ▼ 2.6 ステージギミック詳細編集・プリセット・一覧
    if (gimmickInspector_ && gimmickEditor_) {
        StudioGimmickEditResult editResult{};
        gimmickInspector_->DrawInspectorSection(*gimmickEditor_, mapGrid_, selectedGimmick_, editResult);
        ApplyGimmickEditResult(editResult);
    }

    // ▼ 3. エリア選択プリセット
    if (ImGui::CollapsingHeader("3. ステージ・エリア切替 (Area)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent(kInspectorIndent);
        ImGui::TextUnformatted("ステージエリアを選択して読込:");
        auto drawAreaBtn = [&](const char* label, const char* mapName) {
            if (ImGui::Button(label)) {
                currentMapName_ = mapName;
                strcpy_s(mapNameBuffer_, sizeof(mapNameBuffer_), currentMapName_.c_str());
                OpenMapAsset(std::string(kMapDirPrefix) + currentMapName_ + kJsonExtension);
            }
        };
        drawAreaBtn("Area 0 (Z: 0~120m)",   "Stage1_Area0");
        ImGui::SameLine();
        drawAreaBtn("Area 1 (Z: 120~240m)", "Stage1_Area1");
        drawAreaBtn("Area 2 (Z: 240~360m)", "Stage1_Area2");
        ImGui::SameLine();
        drawAreaBtn("Area 3 (Z: 360~480m)", "Stage1_Area3");
        ImGui::Unindent(kInspectorIndent);
    }

    // ▼ 4. アセット管理
    if (ImGui::CollapsingHeader("4. アセット管理 (File & Reset)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent(kInspectorIndent);
        if (ImGui::Button("ファイル選択して保存...")) {
            OpenSaveFileDialog();
        }
        ImGui::SameLine();
        if (ImGui::Button("ファイル選択して読込...")) {
            OpenLoadFileDialog();
        }
        ImGui::Spacing();
        if (ImGui::Button("一括消去 (ビル / ギミック)...")) {
            showResetModal_ = true;
        }
        ImGui::Unindent(kInspectorIndent);
    }

    // 全消去確認モーダル
    if (showResetModal_) {
        ImGui::OpenPopup("一括消去確認##StudioResetConfirm");
    }
    if (ImGui::BeginPopupModal("一括消去確認##StudioResetConfirm", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        constexpr float kModalBtnWidth    = 150.0f;
        constexpr float kModalCancelWidth = 96.0f;
        ImGui::TextColored(kWarningTextColor, "【警告】消去する対象を選択してください（Undoで元に戻せます）。");
        ImGui::Separator();

        if (ImGui::Button("すべて消去 (ビル+ギミック)", ImVec2(kModalBtnWidth, kZero))) {
            MapGrid before = mapGrid_;
            mapGrid_.Reset(mapGrid_.width, mapGrid_.height);
            selectedGimmick_.Clear();
            if (gimmickEditor_) {
                gimmickEditor_->ResetInteractionState();
            }
            if (gimmickInspector_) {
                gimmickInspector_->ResetEditState();
            }
            if (previewRenderer_) {
                previewRenderer_->MarkBuildingMeshDirty();
                previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
            }
            PushSnapshotUndo(std::move(before));
            showResetModal_ = false;
            statusMessage_ = "ビルとギミックをすべて消去しました";
            isStatusSuccess_ = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("ビルのみ消去", ImVec2(kModalBtnWidth, kZero))) {
            MapGrid before = mapGrid_;
            mapGrid_.ResetTiles(mapGrid_.width, mapGrid_.height);
            if (previewRenderer_) {
                previewRenderer_->MarkBuildingMeshDirty();
                previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
            }
            PushSnapshotUndo(std::move(before));
            showResetModal_ = false;
            statusMessage_ = "ビルのみ全消去しました（ギミックは保持）";
            isStatusSuccess_ = true;
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::Button("ギミックのみ消去", ImVec2(kModalBtnWidth, kZero))) {
            MapGrid before = mapGrid_;
            mapGrid_.ClearGimmicks();
            selectedGimmick_.Clear();
            if (gimmickEditor_) {
                gimmickEditor_->ResetInteractionState();
            }
            if (gimmickInspector_) {
                gimmickInspector_->ResetEditState();
            }
            PushSnapshotUndo(std::move(before));
            showResetModal_ = false;
            statusMessage_ = "配置済みギミックをすべて消去しました";
            isStatusSuccess_ = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("キャンセル", ImVec2(kModalCancelWidth, kZero))) {
            showResetModal_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // ステータスメッセージ
    if (!statusMessage_.empty()) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(isStatusSuccess_ ? kStatusSuccessColor : kStatusErrorColor, "%s", statusMessage_.c_str());
    }
}

void MapStudioWindow::CommitPendingBuildingBatch() {
    lastEditedGridX_ = -1;
    lastEditedGridZ_ = -1;
    if (currentBatch_.empty()) {
        return;
    }
    UndoStep step;
    step.actions = std::move(currentBatch_);
    undoStack_.push_back(std::move(step));
    if (undoStack_.size() > kMaxUndoHistory) {
        undoStack_.erase(undoStack_.begin());
    }
    currentBatch_.clear();
    redoStack_.clear();
}

void MapStudioWindow::PlaceBuilding(int x, int z) {
    if (x < 0 || x >= mapGrid_.width || z < 0 || z >= mapGrid_.height) return;
    const int prev = mapGrid_.GetTile(x, z);
    if (prev == kTileBuilding) return;

    mapGrid_.SetTile(x, z, kTileBuilding);
    currentBatch_.push_back({ x, z, prev, kTileBuilding });
    if (previewRenderer_) {
        previewRenderer_->MarkBuildingMeshDirty();
    }
}

void MapStudioWindow::RemoveBuilding(int x, int z) {
    if (x < 0 || x >= mapGrid_.width || z < 0 || z >= mapGrid_.height) return;
    const int prev = mapGrid_.GetTile(x, z);
    if (prev == kTileEmpty) return;

    mapGrid_.SetTile(x, z, kTileEmpty);
    currentBatch_.push_back({ x, z, prev, kTileEmpty });
    if (previewRenderer_) {
        previewRenderer_->MarkBuildingMeshDirty();
    }
}

void MapStudioWindow::PushSnapshotUndo(MapGrid before) {
    UndoStep step;
    step.isSnapshot = true;
    step.snapshotBefore = std::move(before);
    step.snapshotAfter  = mapGrid_;
    undoStack_.push_back(std::move(step));
    if (undoStack_.size() > kMaxUndoHistory) {
        undoStack_.erase(undoStack_.begin());
    }
    redoStack_.clear();
}

void MapStudioWindow::ApplyGimmickEditResult(StudioGimmickEditResult& result) {
    if (result.commitUndo) {
        PushSnapshotUndo(std::move(result.undoBefore));
    }
    if (!result.statusMessage.empty()) {
        statusMessage_ = std::move(result.statusMessage);
        isStatusSuccess_ = result.isStatusSuccess;
    }
    if (result.requestCameraFocus && cameraController_) {
        cameraController_->FocusOnLocalPos(result.cameraFocusPos);
    }
}

void MapStudioWindow::HandleKeyboardShortcuts() {
    if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
        return;
    }
    if (ImGui::GetIO().WantTextInput) {
        return;
    }

    const bool isCtrl  = ImGui::IsKeyDown(ImGuiKey_LeftCtrl)  || ImGui::IsKeyDown(ImGuiKey_RightCtrl);
    const bool isShift = ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift);

    if (isCtrl && ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
        if (isShift) {
            ExecuteRedo();
        } else {
            ExecuteUndo();
        }
        return;
    }
    if (isCtrl && ImGui::IsKeyPressed(ImGuiKey_Y, false)) {
        ExecuteRedo();
        return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) && selectedGimmick_.IsValid() && gimmickEditor_) {
        StudioGimmickEditResult editResult{};
        if (gimmickEditor_->DeleteSelectedGimmick(mapGrid_, selectedGimmick_, editResult)) {
            ApplyGimmickEditResult(editResult);
        }
    }
}

void MapStudioWindow::ExecuteUndo() {
    if (undoStack_.empty()) return;
    UndoStep step = std::move(undoStack_.back());
    undoStack_.pop_back();

    if (step.isSnapshot) {
        mapGrid_ = step.snapshotBefore;
    } else {
        for (auto it = step.actions.rbegin(); it != step.actions.rend(); ++it) {
            mapGrid_.SetTile(it->x, it->z, it->prevTile);
        }
    }

    MapStudioGimmickEditor::ValidateSelection(mapGrid_, selectedGimmick_);
    if (gimmickEditor_) {
        gimmickEditor_->ResetInteractionState();
    }
    if (gimmickInspector_) {
        gimmickInspector_->ResetEditState();
    }

    redoStack_.push_back(std::move(step));
    statusMessage_ = "元に戻しました (Undo)";
    isStatusSuccess_ = true;
    if (previewRenderer_) {
        previewRenderer_->MarkBuildingMeshDirty();
        previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
    }
}

void MapStudioWindow::ExecuteRedo() {
    if (redoStack_.empty()) return;
    UndoStep step = std::move(redoStack_.back());
    redoStack_.pop_back();

    if (step.isSnapshot) {
        mapGrid_ = step.snapshotAfter;
    } else {
        for (const auto& act : step.actions) {
            mapGrid_.SetTile(act.x, act.z, act.nextTile);
        }
    }

    MapStudioGimmickEditor::ValidateSelection(mapGrid_, selectedGimmick_);
    if (gimmickEditor_) {
        gimmickEditor_->ResetInteractionState();
    }
    if (gimmickInspector_) {
        gimmickInspector_->ResetEditState();
    }

    undoStack_.push_back(std::move(step));
    statusMessage_ = "やり直しました (Redo)";
    isStatusSuccess_ = true;
    if (previewRenderer_) {
        previewRenderer_->MarkBuildingMeshDirty();
        previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
    }
}

bool MapStudioWindow::SaveMapAsset(const std::string& filePath) {
    const std::string targetPath = filePath.empty()
        ? (std::string(kMapDirPrefix) + currentMapName_ + kJsonExtension)
        : filePath;
    std::string resolvedPath;
    if (!MapAssetSerializer::SaveToFile(targetPath, mapGrid_, &resolvedPath)) {
        statusMessage_ = "保存失敗: " + targetPath;
        isStatusSuccess_ = false;
        return false;
    }

    const size_t buildingCount = mapGrid_.GetBuildingCount();
    const size_t reloadedAreas = MapRendererScript::ReloadMatchingMapAsset(resolvedPath);

    statusMessage_ = "保存成功: " + resolvedPath
        + " (ビル " + std::to_string(buildingCount) + " 棟 / 敵 "
        + std::to_string(mapGrid_.enemySpawns.size()) + " / トラップ "
        + std::to_string(mapGrid_.restraintTraps.size()) + ")";
    if (reloadedAreas > 0) {
        statusMessage_ += " [ホットリロード反映: " + std::to_string(reloadedAreas) + " エリア]";
        EditorNotification::ShowSuccess("マップ保存＆ホットリロード完了 (" + currentMapName_ + ")");
    }
    isStatusSuccess_ = true;
    return true;
}

bool MapStudioWindow::OpenMapAsset(const std::string& filePath) {
    const std::string targetPath = filePath.empty()
        ? (std::string(kMapDirPrefix) + currentMapName_ + kJsonExtension)
        : filePath;

    MapGrid before = mapGrid_;
    MapGrid loadedGrid;
    std::string resolvedPath;
    if (!MapAssetSerializer::LoadFromFile(targetPath, loadedGrid, resolvedPath)) {
        statusMessage_ = "読込失敗: ファイルがありません (" + targetPath + ")";
        isStatusSuccess_ = false;
        return false;
    }

    mapGrid_ = std::move(loadedGrid);
    selectedGimmick_.Clear();
    if (gimmickEditor_) {
        gimmickEditor_->ResetInteractionState();
    }
    if (gimmickInspector_) {
        gimmickInspector_->ResetEditState();
    }

    const std::string loadedStem = std::filesystem::path(resolvedPath).stem().string();
    if (!loadedStem.empty()) {
        currentMapName_ = loadedStem;
        strcpy_s(mapNameBuffer_, sizeof(mapNameBuffer_), currentMapName_.c_str());
    }

    PushSnapshotUndo(std::move(before));

    const size_t buildingCount = mapGrid_.GetBuildingCount();
    statusMessage_ = "読込成功: " + resolvedPath
        + " (ビル " + std::to_string(buildingCount) + " 棟 / 敵 "
        + std::to_string(mapGrid_.enemySpawns.size()) + " / トラップ "
        + std::to_string(mapGrid_.restraintTraps.size()) + ")";
    isStatusSuccess_ = true;
    if (previewRenderer_) {
        previewRenderer_->MarkBuildingMeshDirty();
        previewRenderer_->RebuildGridAndBorderMeshes(mapGrid_);
    }
    return true;
}

void MapStudioWindow::OpenSaveFileDialog() {
    wchar_t buf[kMaxPathLength] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner   = nullptr;
    ofn.lpstrFilter = L"JSON Files (*.json)\0*.json\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile   = buf;
    ofn.nMaxFile    = static_cast<DWORD>(kMaxPathLength);
    ofn.Flags       = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    ofn.lpstrDefExt = L"json";

    if (GetSaveFileNameW(&ofn) == TRUE) {
        SaveMapAsset(WideToUTF8(buf));
    }
}

void MapStudioWindow::OpenLoadFileDialog() {
    wchar_t buf[kMaxPathLength] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner   = nullptr;
    ofn.lpstrFilter = L"JSON Files (*.json)\0*.json\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile   = buf;
    ofn.nMaxFile    = static_cast<DWORD>(kMaxPathLength);
    ofn.Flags       = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrDefExt = L"json";

    if (GetOpenFileNameW(&ofn) == TRUE) {
        OpenMapAsset(WideToUTF8(buf));
    }
}

#endif // _USEIMGUI
