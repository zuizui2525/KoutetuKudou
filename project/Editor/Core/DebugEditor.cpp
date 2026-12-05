#ifdef _USEIMGUI
#include "Editor/Core/DebugEditor.h"
#include "Editor/Core/DebugHierarchyPanel.h"
#include "Editor/Viewport/SceneViewWindow.h"
#include "Editor/Viewport/GameViewWindow.h"
#include "Editor/Windows/PerformanceMonitorWindow.h"
#include "Editor/Windows/ContentBrowserWindow.h"
#include "Editor/ParticleStudio/ParticleStudioWindow.h"
#include "Editor/MapStudio/MapStudioWindow.h"
#include "Editor/Core/EngineHelpData.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Debug/IGameObject.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "Engine/Base/Log/Log.h"
#include <imgui.h>
#include "Engine/Base/BaseResource.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include "Engine/Graphics/PostProcess/PostProcess.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "App/Scene/Core/SceneMemoryCache.h"
#include "App/Scene/Core/SceneSerializer.h"
#include "App/Scene/Core/SceneTransitionManager.h"
#include "Editor/Command/CommandHistory.h"
#include "Editor/Core/EditorNotification.h"
#include "Engine/Base/Utils/StringUtility.h"
#include <filesystem>
#include <format>
#include <vector>
#include <algorithm>
#include <fstream>
#include <numbers>

namespace {
    const std::string kScenesDirectory = "resources/Scenes";
    constexpr const char* kDedicatedSceneGame = "Game";
    constexpr const char* kTransitionsConfigFileName = "Transitions";
    constexpr const char* kDockSpacePrefix = "Zuizui_WS_v2_";
    constexpr const char* kDefaultWorkspaceId = "layout";

    // ウィンドウ解像度プリセット定数
    constexpr int32_t kAspect16_9LowWidth = 1280;
    constexpr int32_t kAspect16_9LowHeight = 720;
    constexpr int32_t kAspect16_9HighWidth = 1920;
    constexpr int32_t kAspect16_9HighHeight = 1080;
    constexpr int32_t kAspect4_3Width = 960;
    constexpr int32_t kAspect4_3Height = 720;
    constexpr int32_t kAspect1_1Size = 720;

    void GetAspectResolution(AspectType aspect, int32_t& outWidth, int32_t& outHeight) {
        switch (aspect) {
        case AspectType::Aspect16_9_Low:
            outWidth = kAspect16_9LowWidth;
            outHeight = kAspect16_9LowHeight;
            break;
        case AspectType::Aspect16_9_High:
            outWidth = kAspect16_9HighWidth;
            outHeight = kAspect16_9HighHeight;
            break;
        case AspectType::Aspect4_3:
            outWidth = kAspect4_3Width;
            outHeight = kAspect4_3Height;
            break;
        case AspectType::Aspect1_1:
            outWidth = kAspect1_1Size;
            outHeight = kAspect1_1Size;
            break;
        }
    }

    // トランジション設定（IN: 入場演出 / OUT: 退場演出）表示用定数
    constexpr ImVec4 kTransitionColorIn   = ImVec4(0.2f, 0.8f, 1.0f, 1.0f); // シアン（IN）
    constexpr ImVec4 kTransitionColorOut  = ImVec4(1.0f, 0.6f, 0.2f, 1.0f); // オレンジ（OUT）
    constexpr float  kTransitionStarSpacingX = 4.0f;                         // 星アイコンの水平余白
    constexpr const char* kTransitionStarSymbol = "*";                       // 星アイコン記号

    // シーン削除モーダルID、フォールバックシーン名、最低シーン保持数
    constexpr const char* kDeleteSceneModalId = "DeleteSceneConfirmModal";
    const std::string kFallbackPrioritySceneName = "Title";
    constexpr size_t kMinSceneCount = 1;

    // Prefab ドラッグ＆ドロップ用定数
    constexpr const char* kPayloadPrefab = "CONTENT_BROWSER_PREFAB";
    constexpr float kMinDropAreaHeight = 32.0f;

    // シーン削除モーダル用ステート変数
    static std::string sSceneNameToDelete = "";
    static bool sTriggerOpenDeleteSceneModal = false;

    // エディタ用アイコン定数
    constexpr const char* kIconEyeOpenKey    = "sys_icon_eye_open";
    constexpr const char* kIconEyeClosedKey  = "sys_icon_eye_closed";
    constexpr const char* kIconLockClosedKey = "sys_icon_lock_closed";
    constexpr const char* kIconLockOpenKey   = "sys_icon_lock_open";

    constexpr const char* kIconEyeOpenPath    = "resources/Textures/Icons/icon_eye_open.png";
    constexpr const char* kIconEyeClosedPath  = "resources/Textures/Icons/icon_eye_closed.png";
    constexpr const char* kIconLockClosedPath = "resources/Textures/Icons/icon_lock_closed.png";
    constexpr const char* kIconLockOpenPath   = "resources/Textures/Icons/icon_lock_open.png";

    static bool sEditorIconsLoaded = false;
    void EnsureEditorIconsLoaded() {
        if (sEditorIconsLoaded) return;
        if (auto texMgr = TextureResource::GetTextureManager()) {
            texMgr->LoadTexture(kIconEyeOpenKey, kIconEyeOpenPath);
            texMgr->LoadTexture(kIconEyeClosedKey, kIconEyeClosedPath);
            texMgr->LoadTexture(kIconLockClosedKey, kIconLockClosedPath);
            texMgr->LoadTexture(kIconLockOpenKey, kIconLockOpenPath);
            sEditorIconsLoaded = true;
        }
    }

    D3D12_GPU_DESCRIPTOR_HANDLE GetEditorIconHandle(const char* key) {
        if (auto texMgr = TextureResource::GetTextureManager()) {
            if (texMgr->HasTexture(key)) {
                return texMgr->GetGpuHandle(key);
            }
        }
        D3D12_GPU_DESCRIPTOR_HANDLE nullHandle{};
        nullHandle.ptr = 0;
        return nullHandle;
    }

    // 南京錠（レイアウト固定）トグルボタンの PNG 画像＆ベクターフォールバック描画ヘルパー
    bool RenderLockToggleButton(bool& isLocked) {
        EnsureEditorIconsLoaded();

        constexpr float kBtnWidth = 26.0f;
        constexpr float kRounding = 3.0f;
        constexpr ImVec4 kLockedBgColor   = { 0.22f, 0.44f, 0.72f, 1.0f }; // ロック時: アクセントブルー
        constexpr ImVec4 kUnlockedBgColor = { 0.16f, 0.17f, 0.19f, 0.85f }; // アンロック時: ダークグレー

        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kRounding);
        ImGui::PushStyleColor(ImGuiCol_Button, isLocked ? kLockedBgColor : kUnlockedBgColor);

        bool clicked = ImGui::Button("##LockLayoutBtn", ImVec2(kBtnWidth, 0.0f));
        if (clicked) {
            isLocked = !isLocked;
        }

        // ボタン領域にアイコンを描画
        ImVec2 rectMin = ImGui::GetItemRectMin();
        ImVec2 rectMax = ImGui::GetItemRectMax();
        ImVec2 center = { (rectMin.x + rectMax.x) * 0.5f, (rectMin.y + rectMax.y) * 0.5f };
        ImDrawList* drawList = ImGui::GetWindowDrawList();

        constexpr float kIconDisplaySize = 14.0f;
        auto handle = GetEditorIconHandle(isLocked ? kIconLockClosedKey : kIconLockOpenKey);
        if (handle.ptr != 0) {
            ImVec2 iconMin = { center.x - kIconDisplaySize * 0.5f, center.y - kIconDisplaySize * 0.5f };
            ImVec2 iconMax = { center.x + kIconDisplaySize * 0.5f, center.y + kIconDisplaySize * 0.5f };
            ImU32 tintColor = isLocked ? IM_COL32(255, 255, 255, 255) : IM_COL32(205, 210, 220, 255);
            drawList->AddImage((ImTextureID)handle.ptr, iconMin, iconMax, ImVec2(0, 0), ImVec2(1, 1), tintColor);
        } else {
            // フォールバックベクター描画
            constexpr float kBodyWidth = 11.5f;
            constexpr float kBodyHeight = 8.0f;
            constexpr float kBodyRounding = 1.5f;
            constexpr float kShackleHalfW = 3.4f;
            constexpr float kShackleRadius = 3.4f;
            constexpr float kShackleThickness = 1.8f;
            constexpr float kPi = std::numbers::pi_v<float>;
            constexpr int kArcSegments = 16;
            constexpr float kKeyHoleRadius = 1.2f;
            constexpr float kKeyHoleSlotW = 1.0f;
            constexpr float kKeyHoleSlotH = 2.0f;

            const ImU32 kIconColor = isLocked ? IM_COL32(255, 255, 255, 255) : IM_COL32(205, 210, 220, 255);
            const ImU32 kHoleColor = isLocked ? IM_COL32(35, 75, 135, 255) : IM_COL32(30, 32, 36, 255);

            ImVec2 bodyMin = { center.x - kBodyWidth * 0.5f, center.y - 0.5f };
            ImVec2 bodyMax = { center.x + kBodyWidth * 0.5f, center.y - 0.5f + kBodyHeight };

            drawList->PathClear();
            if (isLocked) {
                ImVec2 arcCenter = { center.x, center.y - 3.8f };
                drawList->PathLineTo({ center.x - kShackleHalfW, bodyMin.y + 1.2f });
                drawList->PathLineTo({ center.x - kShackleHalfW, arcCenter.y });
                drawList->PathArcTo(arcCenter, kShackleRadius, kPi, 0.0f, kArcSegments);
                drawList->PathLineTo({ center.x + kShackleHalfW, arcCenter.y });
                drawList->PathLineTo({ center.x + kShackleHalfW, bodyMin.y + 1.2f });
                drawList->PathStroke(kIconColor, 0, kShackleThickness);
            } else {
                constexpr float kLiftY = 3.0f;
                ImVec2 arcCenter = { center.x, center.y - 3.8f - kLiftY };
                drawList->PathLineTo({ center.x - kShackleHalfW, bodyMin.y - 0.5f });
                drawList->PathLineTo({ center.x - kShackleHalfW, arcCenter.y });
                drawList->PathArcTo(arcCenter, kShackleRadius, kPi, 0.0f, kArcSegments);
                drawList->PathLineTo({ center.x + kShackleHalfW, arcCenter.y });
                drawList->PathLineTo({ center.x + kShackleHalfW, arcCenter.y + 2.0f });
                drawList->PathStroke(kIconColor, 0, kShackleThickness);
            }

            drawList->AddRectFilled(bodyMin, bodyMax, kIconColor, kBodyRounding);
            ImVec2 holeCenter = { center.x, bodyMin.y + kBodyHeight * 0.42f };
            drawList->AddCircleFilled(holeCenter, kKeyHoleRadius, kHoleColor);
            drawList->AddRectFilled({ holeCenter.x - kKeyHoleSlotW * 0.5f, holeCenter.y },
                                    { holeCenter.x + kKeyHoleSlotW * 0.5f, holeCenter.y + kKeyHoleSlotH },
                                    kHoleColor);
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip(isLocked ? "レイアウト固定中 (境界サイズ変更をロック中 / クリックで解除)" : "レイアウト可動 (クリックで境界サイズを固定)");
        }

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();

        return clicked;
    }

    // 単一フェーズ（INまたはOUT）のGUI描画ヘルパー
    bool RenderSingleTransitionSettingUI(const char* idPrefix, SingleTransitionSetting& setting, bool isOut) {
        bool changed = false;

        // 1. 有効化チェックボックス
        std::string enableLabel = isOut ? "退場演出 (OUT) を有効にする##" : "入場演出 (IN) を有効にする##";
        enableLabel += idPrefix;
        if (ImGui::Checkbox(enableLabel.c_str(), &setting.enabled)) {
            changed = true;
        }

        if (!setting.enabled) {
            ImGui::TextDisabled(isOut ? "※退場演出は無効です（即座に切り替わります）" : "※入場演出は無効です（即座に出現します）");
            return changed;
        }

        // 2. 種類選択 (Combo)
        const char* effectTypes[] = {
            "なし (None)",
            "カラーフェード (Color Fade)",
            "ディゾルブ (Dissolve)",
            "ラジアルブラー (Radial Blur)",
            "ガウスぼかし (Gaussian Blur)",
            "TVノイズ (TV Noise)",
            "モノクロフェード (Grayscale)",
            "左ワイプ (Wipe Left)",
            "右ワイプ (Wipe Right)"
        };
        int currentType = static_cast<int>(setting.effectType);
        std::string comboLabel = "種類##";
        comboLabel += idPrefix;
        if (ImGui::Combo(comboLabel.c_str(), &currentType, effectTypes, IM_ARRAYSIZE(effectTypes))) {
            setting.effectType = static_cast<TransitionEffectType>(currentType);
            changed = true;
        }

        // 3. 所要秒数 (DragFloat)
        constexpr float kDurationDragSpeed = 0.05f;
        std::string durationLabel = "秒数##";
        durationLabel += idPrefix;
        if (ImGui::DragFloat(
                durationLabel.c_str(), &setting.duration, kDurationDragSpeed,
                TransitionConstants::kMinDuration, TransitionConstants::kMaxDuration, "%.2f 秒")) {
            changed = true;
        }

        // 4. 遷移カラー & 最大透明度 (ColorEdit4)
        float col[4] = { setting.color.x, setting.color.y, setting.color.z, setting.color.w };
        std::string colorLabel = "色・透明度##";
        colorLabel += idPrefix;
        if (ImGui::ColorEdit4(colorLabel.c_str(), col, ImGuiColorEditFlags_AlphaBar)) {
            setting.color = { col[0], col[1], col[2], col[3] };
            changed = true;
        }

        // 5. エフェクト個別パラメータ
        if (setting.effectType == TransitionEffectType::Dissolve) {
            float edgeCol[3] = { setting.edgeColor.x, setting.edgeColor.y, setting.edgeColor.z };
            std::string edgeColorLabel = "発光色##";
            edgeColorLabel += idPrefix;
            if (ImGui::ColorEdit3(edgeColorLabel.c_str(), edgeCol)) {
                setting.edgeColor = { edgeCol[0], edgeCol[1], edgeCol[2] };
                changed = true;
            }
            std::string edgeWidthLabel = "境界幅##";
            edgeWidthLabel += idPrefix;
            if (ImGui::DragFloat(edgeWidthLabel.c_str(), &setting.edgeWidth, 0.01f, 0.01f, 0.2f, "%.2f")) {
                changed = true;
            }
        } else if (setting.effectType == TransitionEffectType::RadialBlur ||
                   setting.effectType == TransitionEffectType::GaussianBlur ||
                   setting.effectType == TransitionEffectType::TVNoise) {
            std::string strengthLabel = "エフェクト強度##";
            strengthLabel += idPrefix;
            if (ImGui::DragFloat(strengthLabel.c_str(), &setting.blurStrength, 0.05f, 0.1f, 3.0f, "%.2f 倍")) {
                changed = true;
            }
        }

        ImGui::Spacing();
        // 6. 単体プレビュー再生ボタン
        std::string previewBtnLabel = isOut ? "▶ OUT 単体プレビュー##" : "▶ IN 単体プレビュー##";
        previewBtnLabel += idPrefix;
        if (ImGui::Button(previewBtnLabel.c_str())) {
            if (isOut) {
                SceneTransitionManager::GetInstance()->TriggerPreviewOut(setting);
            } else {
                SceneTransitionManager::GetInstance()->TriggerPreviewIn(setting);
            }
        }

        return changed;
    }

    // 画面切り替え（トランジション）設定ポップアップの描画ヘルパー (右クリック)
    void RenderSceneTransitionContextMenu(const std::string& sceneName) {
        if (ImGui::BeginPopupContextItem("TransitionContextMenu")) {
            ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "画面切り替え設定: %s", sceneName.c_str());
            ImGui::Separator();

            auto transitionMgr = SceneTransitionManager::GetInstance();
            SceneTransitionConfig config = transitionMgr->GetConfig(sceneName);
            bool changed = false;

            // タブバーで OUT（退場）と IN（入場）を明確に分割
            if (ImGui::BeginTabBar("TransitionTabBar")) {
                // OUT タブ（退場演出）: 橙色
                if (ImGui::BeginTabItem("OUT (退場演出)###OutTab")) {
                    ImGui::TextColored(kTransitionColorOut, "【OUT】このシーンから抜ける時の演出");
                    ImGui::Separator();
                    if (RenderSingleTransitionSettingUI("OutSetting", config.outSetting, true)) {
                        changed = true;
                    }
                    ImGui::EndTabItem();
                }

                // IN タブ（入場演出）: 青色/シアン
                if (ImGui::BeginTabItem("IN (入場演出)###InTab")) {
                    ImGui::TextColored(kTransitionColorIn, "【IN】このシーンに入ってくる時の演出");
                    ImGui::Separator();
                    if (RenderSingleTransitionSettingUI("InSetting", config.inSetting, false)) {
                        changed = true;
                    }
                    ImGui::EndTabItem();
                }

                ImGui::EndTabBar();
            }

            if (changed) {
                transitionMgr->SetConfig(sceneName, config);
            }

            ImGui::Separator();

            // 通しプレビューボタン
            if (ImGui::Button("▶ 通しプレビュー (OUT → IN)")) {
                transitionMgr->TriggerPreviewFull(config.outSetting, config.inSetting);
            }
            ImGui::SameLine();
            if (ImGui::Button("閉じる")) {
                ImGui::CloseCurrentPopup();
            }

            ImGui::Separator();
            ImGui::Text("【起動シーン設定】");

            auto sceneMgr = SceneManager::GetInstance();
            std::string debugStartup = sceneMgr->GetDebugStartupSceneName();
            std::string releaseStartup = sceneMgr->GetReleaseStartupSceneName();

            bool isDebugStartup = (sceneName == debugStartup);
            bool isReleaseStartup = (sceneName == releaseStartup);

            std::string debugStartupLabel = isDebugStartup
                ? "★ デバッグ起動シーンに設定中"
                : "☆ デバッグ起動シーンに設定";
            if (ImGui::MenuItem(debugStartupLabel.c_str(), nullptr, isDebugStartup)) {
                sceneMgr->SetDebugStartupSceneName(sceneName);
                EditorNotification::ShowSuccess("デバッグ起動シーンを「" + sceneName + "」に設定しました");
            }

            std::string releaseStartupLabel = isReleaseStartup
                ? "★ 本番(Release)起動シーンに設定中"
                : "☆ 本番(Release)起動シーンに設定";
            if (ImGui::MenuItem(releaseStartupLabel.c_str(), nullptr, isReleaseStartup)) {
                sceneMgr->SetReleaseStartupSceneName(sceneName);
                EditorNotification::ShowSuccess("本番起動シーンを「" + sceneName + "」に設定しました");
            }

            ImGui::EndPopup();
        }
    }
}

DebugEditor::DebugEditor()
    : showSceneView_(true),
      showGameView_(true),
      showParticleStudio_(false),
      showMapStudio_(false),
      showPerfMonitor_(true),
      showHierarchy_(true),
      showInspector_(true),
      showContentBrowser_(true),
      showShortcutsWindow_(false),
      helpWindowTargetTab_(-1),
      helpSearchBuffer_{},
      helpSearchExactMatch_(false),
      isGameViewVisible_(false),
      isFullscreen_(false),
      currentAspect_(AspectType::Aspect16_9_Low),
      isPaused_(true) {
    sInstance_ = this;
    wpPrev_.length = sizeof(wpPrev_);
    ApplyWorkspaceWindowState(0);
}

WorkspaceWindowState DebugEditor::CollectCurrentWindowState() const {
    WorkspaceWindowState s{};
    s.showSceneView      = showSceneView_;
    s.showGameView       = showGameView_;
    s.showHierarchy      = showHierarchy_;
    s.showInspector      = showInspector_;
    s.showParticleStudio = showParticleStudio_;
    s.showMapStudio      = showMapStudio_;
    s.showPerfMonitor    = showPerfMonitor_;
    s.showContentBrowser = showContentBrowser_;

    if (auto* consolePtr = Log::GetShowConsolePtr()) {
        s.showConsole = *consolePtr;
    }
    if (auto* postProcessPtr = PostProcess::GetShowWindowPtr()) {
        s.showPostProcess = *postProcessPtr;
    }
    if (auto* effectListPtr = EffectManager::GetShowListWindowPtr()) {
        s.showEffectList = *effectListPtr;
    }
    return s;
}

void DebugEditor::ApplyWorkspaceWindowState(size_t index) {
    const WorkspaceWindowState* statePtr = workspaceManager_.GetRepairedWindowState(index);
    if (!statePtr) return;

    const auto& s = *statePtr;
    showSceneView_      = s.showSceneView;
    showGameView_       = s.showGameView;
    showHierarchy_      = s.showHierarchy;
    showInspector_      = s.showInspector;
    showParticleStudio_ = s.showParticleStudio;
    showMapStudio_      = s.showMapStudio;
    showPerfMonitor_    = s.showPerfMonitor;
    showContentBrowser_ = s.showContentBrowser;

    if (auto* consolePtr = Log::GetShowConsolePtr()) {
        *consolePtr = s.showConsole;
    }
    if (auto* postProcessPtr = PostProcess::GetShowWindowPtr()) {
        *postProcessPtr = s.showPostProcess;
    }
    if (auto* effectListPtr = EffectManager::GetShowListWindowPtr()) {
        *effectListPtr = s.showEffectList;
    }
}

void DebugEditor::SyncCurrentWorkspaceWindowState() {
    workspaceManager_.UpdateActiveWindowState(CollectCurrentWindowState());
}

void DebugEditor::SwitchToWorkspace(size_t index) {
    if (workspaceManager_.SwitchToWorkspace(index, CollectCurrentWindowState())) {
        ApplyWorkspaceWindowState(index);
    }
}

void DebugEditor::SetWorkspace(EditorWorkspace ws) {
    const size_t idx = workspaceManager_.FindWorkspaceIndex(ws);
    if (idx < workspaceManager_.GetWorkspaces().size()) {
        SwitchToWorkspace(idx);
    }
}

void DebugEditor::AddCustomWorkspace(const std::string& name) {
    if (workspaceManager_.AddCustomWorkspace(name, CollectCurrentWindowState(), isLayoutLocked_)) {
        ApplyWorkspaceWindowState(workspaceManager_.GetActiveWorkspaceIndex());
    }
}

void DebugEditor::RemoveCustomWorkspace(size_t index) {
    if (workspaceManager_.RemoveCustomWorkspace(index, CollectCurrentWindowState(), isLayoutLocked_)) {
        ApplyWorkspaceWindowState(workspaceManager_.GetActiveWorkspaceIndex());
    }
}

void DebugEditor::SaveWorkspaceLayoutIni(const WorkspaceDefinition& ws) {
    workspaceManager_.SaveWorkspaceLayoutIni(ws);
}

void DebugEditor::LoadWorkspaceLayoutIni(WorkspaceDefinition& ws) {
    workspaceManager_.LoadWorkspaceLayoutIni(ws);
}

void DebugEditor::SaveWorkspacesConfig() {
    workspaceManager_.SaveWorkspacesConfig(CollectCurrentWindowState(), isLayoutLocked_);
}

void DebugEditor::LoadWorkspacesConfig() {
    if (workspaceManager_.LoadWorkspacesConfig(isLayoutLocked_)) {
        ApplyWorkspaceWindowState(workspaceManager_.GetActiveWorkspaceIndex());
    }
}

void DebugEditor::ResetWorkspaceLayout(size_t index) {
    if (workspaceManager_.ResetWorkspaceLayout(index, isLayoutLocked_)) {
        ApplyWorkspaceWindowState(index);
    }
}

DebugEditor::~DebugEditor() {
    SaveWorkspacesConfig();
    DebugHierarchyPanel::ClearFallbackObjects();
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
}

const std::string& DebugEditor::GetCurrentWorkspaceId() const {
    return workspaceManager_.GetCurrentWorkspaceId();
}

std::string DebugEditor::FormatWorkspaceWindowName(const char* baseTitle, const char* baseId, const char* wsSuffix) {
    if (!wsSuffix || wsSuffix[0] == '\0') {
        return std::string(baseTitle) + "###" + baseId;
    }
    return std::string(baseTitle) + "###" + baseId + "_" + wsSuffix;
}

void DebugEditor::Initialize() {
    sceneViewWindow_ = std::make_unique<SceneViewWindow>();
    gameViewWindow_ = std::make_unique<GameViewWindow>();
    perfMonitorWindow_ = std::make_unique<PerformanceMonitorWindow>();
    contentBrowserWindow_ = std::make_unique<ContentBrowserWindow>();
    particleStudioWindow_ = std::make_unique<ParticleStudioWindow>();
    mapStudioWindow_ = std::make_unique<MapStudioWindow>();

    // ウィンドウ終了時（×ボタン、Alt+F4、終了メニュー）のセーブ確認ハンドラを登録
    HWND hwnd = Zuizui::GetInstance()->GetWindow()->GetHWND();
    Zuizui::GetInstance()->GetWindow()->SetCloseHandler([hwnd]() {
        return DebugHierarchyPanel::ConfirmExitAndSave(hwnd);
    });

    // 保存されているワークスペース設定をロードして完全復元
    LoadWorkspacesConfig();
}

void DebugEditor::Draw(ID3D12GraphicsCommandList* commandList) {
    // 非表示ワークスペース切替時の残留フラグを防ぐため、毎フレーム冒頭でビュー状態をリセット
    SceneViewWindow::ResetFrameState();
    GameViewWindow::ResetFrameState();
    isGameViewVisible_ = false;

    // 描画開始時に可視性フラグを初期化
    HWND hwnd = Zuizui::GetInstance()->GetWindow()->GetHWND();

    // 右上の最大化（□）ボタンや復元ボタンによるウィンドウサイズ変更の監視
    static bool sInitializedZoomState = false;
    static bool sLastIsZoomed = false;
    bool isCurrentlyZoomed = (IsZoomed(hwnd) != FALSE);
    if (!isFullscreen_) {
        if (!sInitializedZoomState) {
            sLastIsZoomed = isCurrentlyZoomed;
            sInitializedZoomState = true;
        } else if (isCurrentlyZoomed != sLastIsZoomed) {
            sLastIsZoomed = isCurrentlyZoomed;
            if (isCurrentlyZoomed) {
                EditorNotification::ShowInfo("ウィンドウを最大化しました");
            } else {
                EditorNotification::ShowInfo("ウィンドウサイズを復元しました");
            }
        }
    } else {
        sLastIsZoomed = isCurrentlyZoomed;
    }

    // Ctrl+S ショートカットによる即時シーン保存 & ワークスペース設定保存
    ImGuiIO& io = ImGui::GetIO();
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) {
        DebugHierarchyPanel::SaveCurrentSceneAction(SceneManager::GetInstance()->GetCurrentSceneName());
        SaveWorkspacesConfig();
    }

    // Ctrl+Z (Undo) / Ctrl+Y or Ctrl+Shift+Z (Redo) ショートカット (Unity / Blender 準拠)
    if (!io.WantTextInput && io.KeyCtrl) {
        if (ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
            if (io.KeyShift) {
                CommandHistory::GetInstance()->Redo();
            } else {
                CommandHistory::GetInstance()->Undo();
            }
        } else if (ImGui::IsKeyPressed(ImGuiKey_Y, false)) {
            CommandHistory::GetInstance()->Redo();
        }
    }

    // F キーによるオブジェクトフォーカス (Focus on Selection)
    if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F, false)) {
        DebugHierarchyPanel::FocusOnSelectedObject();
    }

    // F1 キーによるショートカット一覧の開閉
    if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F1, false)) {
        showShortcutsWindow_ = !showShortcutsWindow_;
    }

    // F11 キーによるフルスクリーンの切り替え
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false)) {
        ToggleFullscreen(hwnd);
    }

    // メインメニューバーの描画
    DrawMenuBar(hwnd);

    // ワークスペースごとに独立した DockSpace ID を使用（過去の壊れた ini キャッシュと完全分離・キメラ化防止）
    const std::string& wsId = workspaceManager_.GetCurrentWorkspaceId();
    const char* wsSuffix = (wsId.empty() || wsId == kDefaultWorkspaceId) ? nullptr : wsId.c_str();
    std::string dockspaceName = std::string(kDockSpacePrefix) + wsId;
    ImGuiID dockspaceId = ImGui::GetID(dockspaceName.c_str());

    ImGuiDockNodeFlags dockFlags = ImGuiDockNodeFlags_PassthruCentralNode;
    if (isLayoutLocked_) {
        dockFlags |= ImGuiDockNodeFlags_NoResize;
    }
    ImGui::DockSpaceOverViewport(dockspaceId, ImGui::GetMainViewport(), dockFlags);

    // -------------------------------------------------------------
    // 各ウィンドウの描画 (ワークスペース別フラグに基づき排他制御・FPS最適化)
    // -------------------------------------------------------------
    // Particle Studio (GPUパーティクル専用メインスタジオ画面)
    if (showParticleStudio_ && particleStudioWindow_) {
        float deltaTime = Zuizui::GetInstance()->GetDxCommon()->GetDeltaTime();
        particleStudioWindow_->Update(deltaTime);
        particleStudioWindow_->Draw(&showParticleStudio_, commandList);
    }

    // Map Studio (3Dマップスタジオ)
    if (showMapStudio_ && mapStudioWindow_) {
        mapStudioWindow_->Draw(&showMapStudio_, commandList);
    }

    // Scene View (編集画面)
    if (showSceneView_ && sceneViewWindow_) {
        sceneViewWindow_->Draw(&showSceneView_, wsSuffix);
    }

    // Game View (ゲーム画面)
    if (showGameView_ && gameViewWindow_) {
        gameViewWindow_->Draw(&showGameView_, &isGameViewVisible_, wsSuffix);
    } else {
        isGameViewVisible_ = false;
    }

    // Console
    Log::DrawConsoleWindow(-1.0f, wsSuffix);

    // Performance Monitor
    if (showPerfMonitor_ && perfMonitorWindow_) {
        perfMonitorWindow_->Draw(&showPerfMonitor_, wsSuffix);
    }

    // Content Browser
    if (showContentBrowser_ && contentBrowserWindow_) {
        contentBrowserWindow_->Draw(&showContentBrowser_, wsSuffix);
    }

    // エフェクト一覧 & GPUパーティクル設定ウィンドウ
    if (auto* effectMgr = EffectManager::GetInstance()) {
        effectMgr->ImGuiControl("エフェクト一覧");
    }

    // Hierarchy (左側)
    if (showHierarchy_) {
        DebugHierarchyPanel::DrawHierarchyWindow(
            &showHierarchy_, wsSuffix, sceneViewWindow_.get(), isSceneSelected_, showInternalObjects_);
    }

    // Inspector (右側)
    if (showInspector_) {
        DebugHierarchyPanel::DrawInspectorWindow(&showInspector_, wsSuffix, isSceneSelected_);
    }
    // ショートカットキー一覧ダイアログ
    if (showShortcutsWindow_) {
        DrawShortcutsWindow();
    }

    // 各ウィンドウの開閉状態（×ボタンでの閉鎖やメニュー切り替え）を現在の作業ページにリアルタイム同期
    SyncCurrentWorkspaceWindowState();

    // トースト通知の更新・最前面オーバーレイ描画
    EditorNotification::Draw();
}

void DebugEditor::ToggleFullscreen(HWND hwnd) {
    isFullscreen_ = !isFullscreen_;
    if (isFullscreen_) {
        EditorNotification::ShowInfo("フルスクリーン表示に切り替えました (F11で解除)");
    } else {
        EditorNotification::ShowInfo("ウィンドウ表示に戻しました");
    }
    DWORD dwStyle = GetWindowLong(hwnd, GWL_STYLE);

    // 通常時のウィンドウスタイル（サイズ変更ロック仕様・可視状態を維持）
    const DWORD kOriginalStyle = (WS_OVERLAPPEDWINDOW ^ WS_THICKFRAME ^ WS_MAXIMIZEBOX) | WS_VISIBLE;

    if (isFullscreen_) {
        // フルスクリーン化（ボーダーレス全画面化）
        MONITORINFO mi = { sizeof(mi) };
        if (GetWindowPlacement(hwnd, &wpPrev_) &&
            GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(hwnd, GWL_STYLE, (dwStyle & ~WS_OVERLAPPEDWINDOW) | WS_VISIBLE);
            SetWindowPos(hwnd, HWND_TOP,
                         mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        // 元の画面サイズに戻す
        SetWindowLong(hwnd, GWL_STYLE, kOriginalStyle);

        wpPrev_.showCmd = SW_SHOWNORMAL;

        // 直前のアスペクト比設定に応じたクライアント解像度を決定
        int32_t restoreWidth = kAspect16_9LowWidth;
        int32_t restoreHeight = kAspect16_9LowHeight;
        GetAspectResolution(currentAspect_, restoreWidth, restoreHeight);

        RECT wr = { 0, 0, restoreWidth, restoreHeight };
        AdjustWindowRect(&wr, kOriginalStyle, FALSE);

        wpPrev_.rcNormalPosition.right = wpPrev_.rcNormalPosition.left + (wr.right - wr.left);
        wpPrev_.rcNormalPosition.bottom = wpPrev_.rcNormalPosition.top + (wr.bottom - wr.top);

        SetWindowPlacement(hwnd, &wpPrev_);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                     SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        ShowWindow(hwnd, SW_SHOWNORMAL);
    }
}

void DebugEditor::DrawMenuBar(HWND hwnd) {
    if (ImGui::BeginMainMenuBar()) {
        ImGui::Text("ZuizuiEngine");
        ImGui::Separator();

        DrawFileAndEditMenus(hwnd);
        DrawSceneMenu();
        DrawViewMenu();
        DrawWindowMenu(hwnd);
        DrawHelpMenu();
        DrawWorkspaceTabs();
        DrawMenuBarRightControls();

        ImGui::EndMainMenuBar();
    }

    DrawDeleteSceneConfirmModal();
}

void DebugEditor::DrawFileAndEditMenus(HWND hwnd) {
    if (ImGui::BeginMenu("ファイル###File")) {
        if (ImGui::MenuItem("保存", "Ctrl+S")) {
            std::string currentSceneName = SceneManager::GetInstance()->GetCurrentSceneName();
            DebugHierarchyPanel::SaveCurrentSceneAction(currentSceneName);
            SaveWorkspacesConfig();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("終了", "Alt+F4")) {
            SendMessage(hwnd, WM_CLOSE, 0, 0);
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("編集###Edit")) {
        auto* cmdHistory = CommandHistory::GetInstance();
        std::string undoLabel = "元に戻す (Undo)";
        if (cmdHistory->CanUndo()) {
            undoLabel += " - " + cmdHistory->GetUndoName();
        }
        if (ImGui::MenuItem(undoLabel.c_str(), "Ctrl+Z", false, cmdHistory->CanUndo())) {
            cmdHistory->Undo();
        }

        std::string redoLabel = "やり直す (Redo)";
        if (cmdHistory->CanRedo()) {
            redoLabel += " - " + cmdHistory->GetRedoName();
        }
        if (ImGui::MenuItem(redoLabel.c_str(), "Ctrl+Y", false, cmdHistory->CanRedo())) {
            cmdHistory->Redo();
        }
        ImGui::EndMenu();
    }
}

void DebugEditor::DrawSceneMenu() {
    if (!ImGui::BeginMenu("Scene###SceneMenu")) return;

    const std::string currentSceneName = SceneManager::GetInstance()->GetCurrentSceneName();
    if (!std::filesystem::exists(kScenesDirectory)) {
        std::filesystem::create_directories(kScenesDirectory);
    }

    std::vector<std::string> jsonScenes;
    for (const auto& entry : std::filesystem::directory_iterator(kScenesDirectory)) {
        if (entry.is_regular_file() && entry.path().extension() == ".json") {
            const std::string stemName = entry.path().stem().string();
            if (stemName == kTransitionsConfigFileName) continue;
            jsonScenes.push_back(stemName);
        }
    }

    const std::string currentDebugStartup = SceneManager::GetInstance()->GetDebugStartupSceneName();
    const std::string currentReleaseStartup = SceneManager::GetInstance()->GetReleaseStartupSceneName();

    for (const auto& sName : jsonScenes) {
        ImGui::PushID(("json_scene_" + sName).c_str());
        const bool isSelected = (sName == currentSceneName);
        const auto transCfg = SceneTransitionManager::GetInstance()->GetConfig(sName);
        const bool hasOut = transCfg.HasOut();
        const bool hasIn = transCfg.HasIn();
        const bool isDebugStartup = (sName == currentDebugStartup);
        const bool isReleaseStartup = (sName == currentReleaseStartup);

        std::string startupBadge;
        if (isDebugStartup && isReleaseStartup) {
            startupBadge = " [D/R]";
        } else if (isDebugStartup) {
            startupBadge = " [Debug]";
        } else if (isReleaseStartup) {
            startupBadge = " [Release]";
        }

        std::string label = sName + startupBadge;
        if (hasIn && hasOut) {
            label += "    ";
        } else if (hasIn || hasOut) {
            label += "  ";
        }

        if (ImGui::MenuItem(label.c_str(), nullptr, isSelected) && !isSelected) {
            if (isPaused_) {
                DebugHierarchyPanel::CacheCurrentSceneAction(currentSceneName);
            } else {
                isPaused_ = true;
            }
            SceneManager::GetInstance()->ChangeScene(sName, false);
            EditorNotification::ShowInfo("シーンを「" + sName + "」に切り替えました");
        }

        if (hasIn || hasOut) {
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            const ImVec2 itemMin = ImGui::GetItemRectMin();
            const ImVec2 itemMax = ImGui::GetItemRectMax();
            const float textWidth = ImGui::CalcTextSize((sName + startupBadge).c_str()).x;
            const float lineHeight = ImGui::GetTextLineHeight();
            const float posY = itemMin.y + (itemMax.y - itemMin.y - lineHeight) * 0.5f;
            float currentX = itemMin.x + textWidth + kTransitionStarSpacingX;

            if (hasIn) {
                drawList->AddText(ImVec2(currentX, posY), ImColor(kTransitionColorIn), kTransitionStarSymbol);
                currentX += ImGui::CalcTextSize(kTransitionStarSymbol).x + kTransitionStarSpacingX;
            }
            if (hasOut) {
                drawList->AddText(ImVec2(currentX, posY), ImColor(kTransitionColorOut), kTransitionStarSymbol);
            }
        }

        RenderSceneTransitionContextMenu(sName);
        ImGui::PopID();
    }

    ImGui::Separator();
    ImGui::TextDisabled("※各シーン右クリック: 画面切り替え & 起動シーン設定");
    ImGui::TextColored(kTransitionColorIn, " * : 入場演出");
    ImGui::SameLine();
    ImGui::TextColored(kTransitionColorOut, " * : 退場演出");
    ImGui::Separator();

    if (ImGui::BeginMenu("起動シーン設定 (Startup Scene)")) {
        const std::string curDebug = SceneManager::GetInstance()->GetDebugStartupSceneName();
        const std::string curRelease = SceneManager::GetInstance()->GetReleaseStartupSceneName();

        ImGui::Text("【現在の起動設定】");
        ImGui::BulletText("デバッグ起動: %s", curDebug.c_str());
        ImGui::BulletText("本番(Release)起動: %s", curRelease.c_str());
        ImGui::Separator();

        if (!currentSceneName.empty() && currentSceneName != "None") {
            const std::string setCurDebugLabel = "編集中シーン (" + currentSceneName + ") をデバッグ起動に設定";
            if (ImGui::MenuItem(setCurDebugLabel.c_str())) {
                SceneManager::GetInstance()->SetDebugStartupSceneName(currentSceneName);
                EditorNotification::ShowSuccess("デバッグ起動シーンを「" + currentSceneName + "」に設定しました");
            }
            const std::string setCurRelLabel = "編集中シーン (" + currentSceneName + ") を本番起動に設定";
            if (ImGui::MenuItem(setCurRelLabel.c_str())) {
                SceneManager::GetInstance()->SetReleaseStartupSceneName(currentSceneName);
                EditorNotification::ShowSuccess("本番起動シーンを「" + currentSceneName + "」に設定しました");
            }
            ImGui::Separator();
        }

        if (ImGui::BeginMenu("デバッグ起動シーンを変更")) {
            for (const auto& s : jsonScenes) {
                if (ImGui::MenuItem(s.c_str(), nullptr, s == curDebug)) {
                    SceneManager::GetInstance()->SetDebugStartupSceneName(s);
                    EditorNotification::ShowSuccess("デバッグ起動シーンを「" + s + "」に設定しました");
                }
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("本番(Release)起動シーンを変更")) {
            for (const auto& s : jsonScenes) {
                if (ImGui::MenuItem(s.c_str(), nullptr, s == curRelease)) {
                    SceneManager::GetInstance()->SetReleaseStartupSceneName(s);
                    EditorNotification::ShowSuccess("本番起動シーンを「" + s + "」に設定しました");
                }
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();

    // 新規シーン作成
    static char sNewSceneNameBuf[64] = "";
    constexpr float kInputWidth = 110.0f;
    ImGui::SetNextItemWidth(kInputWidth);
    const bool enterPressed = ImGui::InputTextWithHint(
        "##NewSceneInput", "Scene name...", sNewSceneNameBuf,
        sizeof(sNewSceneNameBuf), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const bool newBtnClicked = ImGui::Button("New Scene");

    if ((enterPressed || newBtnClicked) && strlen(sNewSceneNameBuf) > 0) {
        if (isPaused_) {
            DebugHierarchyPanel::CacheCurrentSceneAction(currentSceneName);
        } else {
            isPaused_ = true;
        }

        const std::string newName = sNewSceneNameBuf;
        const std::string newPath = kScenesDirectory + "/" + newName + ".json";
        std::vector<std::unique_ptr<GameObject>> emptyObjects;
        SceneSerializer::SaveScene(newPath, newName, emptyObjects);

        SceneManager::GetInstance()->ChangeScene(newName, false);
        EditorNotification::ShowSuccess("新規シーン「" + newName + "」を作成しました");
        sNewSceneNameBuf[0] = '\0';
        ImGui::CloseCurrentPopup();
    }

    ImGui::Separator();
    if (ImGui::MenuItem("Save Current Scene", "Ctrl+S")) {
        DebugHierarchyPanel::SaveCurrentSceneAction(currentSceneName);
    }

    if (ImGui::BeginMenu("Delete Scene")) {
        if (jsonScenes.size() <= kMinSceneCount) {
            ImGui::TextDisabled("これ以上削除できません（最低1つのシーンが必要です）");
        } else {
            for (const auto& sName : jsonScenes) {
                std::string label = sName;
                if (sName == currentSceneName) {
                    label += " (編集中)";
                }
                if (ImGui::MenuItem(label.c_str())) {
                    sSceneNameToDelete = sName;
                    sTriggerOpenDeleteSceneModal = true;
                }
            }
        }
        ImGui::EndMenu();
    }

    ImGui::EndMenu();
}

void DebugEditor::DrawViewMenu() {
    if (!ImGui::BeginMenu("表示###View")) return;

    auto toggleItem = [this](const char* label, bool& flag) {
        if (ImGui::MenuItem(label, nullptr, flag)) {
            flag = !flag;
            SyncCurrentWorkspaceWindowState();
        }
    };

    toggleItem("シーン (編集)", showSceneView_);
    toggleItem("ゲーム画面", showGameView_);
    toggleItem("ヒエラルキー", showHierarchy_);
    toggleItem("インスペクター", showInspector_);
    if (auto* consolePtr = Log::GetShowConsolePtr()) {
        toggleItem("コンソール", *consolePtr);
    }
    toggleItem("パーティクルスタジオ (GPU)", showParticleStudio_);
    toggleItem("Map Studio (マップエディター)", showMapStudio_);
    if (auto* postProcessPtr = PostProcess::GetShowWindowPtr()) {
        toggleItem("ポストエフェクト", *postProcessPtr);
    }
    if (auto* effectListPtr = EffectManager::GetShowListWindowPtr()) {
        toggleItem("エフェクト一覧", *effectListPtr);
    }
    toggleItem("パフォーマンス監視", showPerfMonitor_);
    toggleItem("コンテンツブラウザ", showContentBrowser_);

    ImGui::EndMenu();
}

void DebugEditor::DrawWindowMenu(HWND hwnd) {
    if (!ImGui::BeginMenu("ウィンドウ###Window")) return;

    if (ImGui::MenuItem("フルスクリーン", "F11", isFullscreen_)) {
        ToggleFullscreen(hwnd);
    }
    if (ImGui::MenuItem("ウィンドウ配置を初期化 (Reset Layout)")) {
        ResetWorkspaceLayout(workspaceManager_.GetActiveWorkspaceIndex());
        EditorNotification::ShowInfo("ウィンドウ配置を初期化しました");
    }
    if (ImGui::MenuItem("レイアウトを固定 (Lock Layout)", nullptr, isLayoutLocked_)) {
        isLayoutLocked_ = !isLayoutLocked_;
        EditorNotification::ShowInfo(isLayoutLocked_ ? "レイアウトを固定しました" : "レイアウト固定を解除しました");
    }

    ImGui::Separator();

    if (!isFullscreen_ && ImGui::BeginMenu("アスペクト比###Aspect Ratio")) {
        const DWORD kOriginalStyle = WS_OVERLAPPEDWINDOW ^ WS_THICKFRAME ^ WS_MAXIMIZEBOX;
        auto applyAspect = [&](AspectType aspect, const char* label) {
            if (ImGui::MenuItem(label, nullptr, currentAspect_ == aspect)) {
                currentAspect_ = aspect;
                int32_t width = kAspect16_9LowWidth;
                int32_t height = kAspect16_9LowHeight;
                GetAspectResolution(aspect, width, height);

                RECT wr = { 0, 0, width, height };
                AdjustWindowRect(&wr, kOriginalStyle, FALSE);
                RECT rect{};
                GetWindowRect(hwnd, &rect);
                SetWindowPos(
                    hwnd, NULL, rect.left, rect.top,
                    wr.right - wr.left, wr.bottom - wr.top,
                    SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
                EditorNotification::ShowInfo(std::string("画面サイズを ") + label + " に変更しました");
            }
        };

        applyAspect(AspectType::Aspect16_9_Low, "16:9 (1280x720)");
        applyAspect(AspectType::Aspect16_9_High, "16:9 (1920x1080)");
        applyAspect(AspectType::Aspect4_3, "4:3 (960x720)");
        applyAspect(AspectType::Aspect1_1, "1:1 (720x720)");
        ImGui::EndMenu();
    }

    ImGui::Separator();
    if (ImGui::MenuItem("最大化")) {
        ShowWindow(hwnd, SW_MAXIMIZE);
    }
    if (ImGui::MenuItem("最小化")) {
        ShowWindow(hwnd, SW_MINIMIZE);
    }
    if (ImGui::MenuItem("元のサイズに戻す")) {
        ShowWindow(hwnd, SW_RESTORE);
    }

    ImGui::EndMenu();
}

void DebugEditor::DrawHelpMenu() {
    if (!ImGui::BeginMenu("ヘルプ###Help")) return;

    if (ImGui::MenuItem("総合ヘルプ＆操作マニュアル (User Guide)", "F1")) {
        showShortcutsWindow_ = true;
        helpWindowTargetTab_ = HelpTabIndex::kShortcuts;
    }
    ImGui::Separator();

    struct HelpMenuEntry {
        const char* label;
        int tabIndex;
    };
    constexpr HelpMenuEntry kEntries[] = {
        { "  ○ ショートカットキー一覧", HelpTabIndex::kShortcuts },
        { "  ○ シーン＆ヒエラルキーの使い方", HelpTabIndex::kScene },
        { "  ○ プレハブ＆アセット管理", HelpTabIndex::kPrefab },
        { "  ○ コンポーネント機能一覧", HelpTabIndex::kComponents },
        { "  ○ スクリプト開発ガイド", HelpTabIndex::kScripting },
        { "  ○ アニメーション＆3D形状ガイド", HelpTabIndex::kAnimation },
        { "  ○ エフェクト＆パーティクルガイド", HelpTabIndex::kParticles },
        { "  ○ エンジン設計＆アーキテクチャ", HelpTabIndex::kArchitecture },
        { "  ○ 全ウィンドウ操作マニュアル", HelpTabIndex::kWindows }
    };
    for (const auto& entry : kEntries) {
        if (ImGui::MenuItem(entry.label)) {
            showShortcutsWindow_ = true;
            helpWindowTargetTab_ = entry.tabIndex;
        }
    }

    ImGui::EndMenu();
}

void DebugEditor::DrawWorkspaceTabs() {
    ImGui::Separator();

    constexpr ImVec4 kWorkspaceActiveBtnColor    = { 0.22f, 0.44f, 0.72f, 1.0f };
    constexpr ImVec4 kWorkspaceActiveTextColor   = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr ImVec4 kWorkspaceInactiveBtnColor  = { 0.16f, 0.17f, 0.19f, 0.85f };
    constexpr ImVec4 kWorkspaceInactiveTextColor = { 0.75f, 0.75f, 0.78f, 1.0f };
    constexpr float kWorkspaceTabRounding        = 3.0f;
    constexpr float kAddBtnWidth                 = 26.0f;
    constexpr float kCloseIconAreaWidth          = 18.0f;
    constexpr float kCloseBtnSize                = 14.0f;
    constexpr float kCloseBtnMarginRight         = 4.0f;
    constexpr float kCloseHoverRounding          = 2.0f;
    constexpr ImU32 kCloseHoverBg                = IM_COL32(255, 255, 255, 50);
    constexpr ImU32 kCloseNormalText             = IM_COL32(200, 200, 200, 180);
    constexpr ImU32 kCloseHoverText              = IM_COL32(255, 255, 255, 255);
    constexpr float kModalInputWidth             = 200.0f;
    constexpr float kModalBtnWidth               = 80.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kWorkspaceTabRounding);

    size_t wsToDelete = (std::numeric_limits<size_t>::max)();
    const auto& workspaces = workspaceManager_.GetWorkspaces();
    const size_t activeWsIdx = workspaceManager_.GetActiveWorkspaceIndex();
    for (size_t i = 0; i < workspaces.size(); ++i) {
        const auto& ws = workspaces[i];
        const bool isActive = (activeWsIdx == i);

        ImGui::PushID(static_cast<int>(i));
        ImGui::PushStyleColor(ImGuiCol_Button, isActive ? kWorkspaceActiveBtnColor : kWorkspaceInactiveBtnColor);
        ImGui::PushStyleColor(ImGuiCol_Text, isActive ? kWorkspaceActiveTextColor : kWorkspaceInactiveTextColor);

        float totalTabWidth = 0.0f;
        if (i > 0) {
            const float textWidth = ImGui::CalcTextSize(ws.name.c_str()).x;
            totalTabWidth = textWidth + ImGui::GetStyle().FramePadding.x * 2.0f + kCloseIconAreaWidth;
        }

        const std::string tabBtnLabel = (i == 0) ? ws.name : ("##ws_tab_" + std::to_string(i));
        const bool isTabClicked = ImGui::Button(tabBtnLabel.c_str(), ImVec2(totalTabWidth, 0.0f));

        bool isCloseHovered = false;
        if (i > 0) {
            const ImVec2 rectMin = ImGui::GetItemRectMin();
            const ImVec2 rectMax = ImGui::GetItemRectMax();
            const float itemHeight = rectMax.y - rectMin.y;
            ImDrawList* drawList = ImGui::GetWindowDrawList();

            const float textOffsetY = (itemHeight - ImGui::GetTextLineHeight()) * 0.5f;
            const ImVec2 textPos = { rectMin.x + ImGui::GetStyle().FramePadding.x, rectMin.y + textOffsetY };
            drawList->AddText(
                textPos,
                ImColor(isActive ? kWorkspaceActiveTextColor : kWorkspaceInactiveTextColor),
                ws.name.c_str());

            const ImVec2 closeMin = {
                rectMax.x - kCloseBtnMarginRight - kCloseBtnSize,
                rectMin.y + (itemHeight - kCloseBtnSize) * 0.5f
            };
            const ImVec2 closeMax = { closeMin.x + kCloseBtnSize, closeMin.y + kCloseBtnSize };

            isCloseHovered = ImGui::IsMouseHoveringRect(closeMin, closeMax);
            if (isCloseHovered) {
                drawList->AddRectFilled(closeMin, closeMax, kCloseHoverBg, kCloseHoverRounding);
                ImGui::SetTooltip("この作業ページを閉じる");
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                    wsToDelete = i;
                }
            }

            const ImVec2 xTextSize = ImGui::CalcTextSize("x");
            const ImVec2 xPos = {
                closeMin.x + (kCloseBtnSize - xTextSize.x) * 0.5f,
                closeMin.y + (kCloseBtnSize - ImGui::GetTextLineHeight()) * 0.5f
            };
            drawList->AddText(xPos, isCloseHovered ? kCloseHoverText : kCloseNormalText, "x");
        }

        if (isTabClicked && !isCloseHovered) {
            SwitchToWorkspace(i);
        }

        if (ws.isCustom && ImGui::BeginPopupContextItem("WorkspaceContextMenu")) {
            if (ImGui::MenuItem("このページを削除")) {
                wsToDelete = i;
            }
            ImGui::EndPopup();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopID();
        ImGui::SameLine();
    }

    if (wsToDelete != (std::numeric_limits<size_t>::max)()) {
        RemoveCustomWorkspace(wsToDelete);
    }

    static bool sOpenNewWsModal = false;
    static char sNewWsNameBuf[64] = "";

    ImGui::PushStyleColor(ImGuiCol_Button, kWorkspaceInactiveBtnColor);
    ImGui::PushStyleColor(ImGuiCol_Text, kWorkspaceInactiveTextColor);
    if (ImGui::Button("+###AddNewWorkspaceBtn", ImVec2(kAddBtnWidth, 0.0f))) {
        sOpenNewWsModal = true;
        sNewWsNameBuf[0] = '\0';
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("新しい作業ページ（ワークスペース）を追加");
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar();

    if (sOpenNewWsModal) {
        ImGui::OpenPopup("新規作業ページの追加##NewWorkspaceModal");
        sOpenNewWsModal = false;
    }

    if (ImGui::BeginPopupModal("新規作業ページの追加##NewWorkspaceModal", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("新しい作業ページの名前を入力してください：");
        ImGui::SetNextItemWidth(kModalInputWidth);
        const bool enterPressed = ImGui::InputTextWithHint(
            "##NewWsNameInput", "例: デバッグ用, UI編集...", sNewWsNameBuf,
            sizeof(sNewWsNameBuf), ImGuiInputTextFlags_EnterReturnsTrue);

        if ((ImGui::Button("作成", ImVec2(kModalBtnWidth, 0.0f)) || enterPressed) && strlen(sNewWsNameBuf) > 0) {
            AddCustomWorkspace(sNewWsNameBuf);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("キャンセル", ImVec2(kModalBtnWidth, 0.0f))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void DebugEditor::DrawMenuBarRightControls() {
    constexpr float kPlayPauseBtnWidth = 90.0f;
    constexpr float kLockBtnWidth = 26.0f;
    constexpr float kBtnSpacing = 6.0f;
    constexpr float kPlayPauseRightMargin = 16.0f;
    const float menuBarWidth = ImGui::GetWindowWidth();
    const float rightAlignedPos = menuBarWidth - kPlayPauseBtnWidth - kLockBtnWidth - kBtnSpacing - kPlayPauseRightMargin;

    if (rightAlignedPos > ImGui::GetCursorPosX()) {
        ImGui::SameLine(rightAlignedPos);
    } else {
        ImGui::SameLine();
    }

    RenderLockToggleButton(isLayoutLocked_);
    ImGui::SameLine();

    if (isPaused_) {
        if (ImGui::Button("再生 ▶", ImVec2(kPlayPauseBtnWidth, 0.0f))) {
            isPaused_ = false;
            if (gameViewWindow_) {
                gameViewWindow_->TriggerPopAnimation(PopAnimation::Type::Play);
            }
        }
    } else {
        if (ImGui::Button("一時停止 ||", ImVec2(kPlayPauseBtnWidth, 0.0f))) {
            isPaused_ = true;
            if (gameViewWindow_) {
                gameViewWindow_->TriggerPopAnimation(PopAnimation::Type::Pause);
            }
        }
    }
}

void DebugEditor::DrawDeleteSceneConfirmModal() {
    if (sTriggerOpenDeleteSceneModal) {
        ImGui::OpenPopup(kDeleteSceneModalId);
        sTriggerOpenDeleteSceneModal = false;
    }

    if (!ImGui::BeginPopupModal(kDeleteSceneModalId, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;

    ImGui::Text("シーン「%s」を削除しますか？", sSceneNameToDelete.c_str());
    constexpr ImVec4 kWarningTextColor = { 1.0f, 0.4f, 0.4f, 1.0f };
    ImGui::TextColored(kWarningTextColor, "※シーンファイル (.json) が完全に削除されます。この操作は取り消せません。");

    const std::string currentScene = SceneManager::GetInstance()->GetCurrentSceneName();
    if (sSceneNameToDelete == currentScene) {
        ImGui::TextDisabled("（編集中シーンのため、削除後は残っているシーンへ自動的に遷移します）");
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    constexpr float kConfirmBtnWidth = 100.0f;
    if (ImGui::Button("削除", ImVec2(kConfirmBtnWidth, 0.0f))) {
        const std::string pathToRemove = kScenesDirectory + "/" + sSceneNameToDelete + ".json";
        std::error_code ec;
        const bool removed = std::filesystem::remove(pathToRemove, ec);
        SceneMemoryCache::GetInstance()->ClearCache(sSceneNameToDelete);

        if (removed) {
            Log::Write(std::format(L"[Scene] シーンファイル「{}」を正常に削除しました。", ConvertString(pathToRemove)));
        } else {
            Log::Write(std::format(L"[Scene] シーンファイル「{}」の削除に失敗しました（理由: {}）。",
                ConvertString(pathToRemove), ConvertString(ec.message())));
        }

        if (sSceneNameToDelete == currentScene) {
            std::string fallbackTarget;
            for (const auto& entry : std::filesystem::directory_iterator(kScenesDirectory)) {
                if (entry.is_regular_file() && entry.path().extension() == ".json") {
                    const std::string stem = entry.path().stem().string();
                    if (stem == kFallbackPrioritySceneName) {
                        fallbackTarget = kFallbackPrioritySceneName;
                        break;
                    } else if (fallbackTarget.empty()) {
                        fallbackTarget = stem;
                    }
                }
            }
            if (fallbackTarget.empty()) {
                fallbackTarget = kDedicatedSceneGame;
            }
            SceneManager::GetInstance()->ChangeScene(fallbackTarget, false);
        }

        sSceneNameToDelete.clear();
        ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();
    if (ImGui::Button("キャンセル", ImVec2(kConfirmBtnWidth, 0.0f))) {
        sSceneNameToDelete.clear();
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void DebugEditor::DrawShortcutsWindow() {
    constexpr float kSearchInputWidth   = 380.0f;
    constexpr float kClearBtnWidth      = 24.0f;
    constexpr float kCloseBtnWidth      = 140.0f;
    constexpr float kCloseBtnMinSpacing = 10.0f;

    const ImGuiViewport* mainViewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(mainViewport->WorkPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(mainViewport->WorkSize, ImGuiCond_Always);

    constexpr ImGuiWindowFlags kHelpWindowFlags =
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse;

    if (ImGui::Begin("ZuizuiEngine 総合ヘルプ＆操作マニュアル###HelpWindow", &showShortcutsWindow_, kHelpWindowFlags)) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            showShortcutsWindow_ = false;
        }

        ImGui::TextDisabled("ZuizuiEngine の基本操作、各種エディタ機能、プレハブシステム、スクリプト開発ガイドの総合マニュアルです。");
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::SetNextItemWidth(kSearchInputWidth);
        ImGui::InputTextWithHint(
            "##HelpSearchInput",
            "ヘルプ内を検索 (例: パーティクル, MapStudio, Fov, Radius, 保存)...",
            helpSearchBuffer_,
            kHelpSearchBufferSize);
        ImGui::SameLine();
        if (helpSearchBuffer_[0] != '\0') {
            if (ImGui::Button("x##ClearHelpSearch", ImVec2(kClearBtnWidth, 0.0f))) {
                helpSearchBuffer_[0] = '\0';
            }
            ImGui::SameLine();
        }
        ImGui::Checkbox("完全一致 (Exact Match)", &helpSearchExactMatch_);

        const float availX = ImGui::GetContentRegionAvail().x;
        if (availX > kCloseBtnWidth + kCloseBtnMinSpacing) {
            ImGui::SameLine(ImGui::GetWindowWidth() - kCloseBtnWidth - ImGui::GetStyle().WindowPadding.x);
            if (ImGui::Button("[x] 閉じる (Close)", ImVec2(kCloseBtnWidth, 0.0f))) {
                showShortcutsWindow_ = false;
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (helpSearchBuffer_[0] != '\0') {
            DrawHelpSearchResults();
        } else {
            DrawHelpTabBar();
        }
    }
    ImGui::End();
}

void DebugEditor::DrawHelpSearchResults() {
    constexpr ImVec4 kAccentKeyColor        = { 0.4f, 0.85f, 1.0f, 1.0f };
    constexpr ImVec4 kAccentTipColor        = { 0.4f, 0.95f, 0.6f, 1.0f };
    constexpr ImVec4 kAccentTitleMatchCol   = { 0.3f, 0.85f, 1.0f, 1.0f };
    constexpr ImVec4 kAccentHeadingMatchCol = { 0.4f, 0.95f, 0.6f, 1.0f };
    constexpr ImVec4 kAccentBodyMatchCol    = { 1.0f, 0.8f, 0.3f, 1.0f };
    constexpr float kIndentWidth            = 20.0f;

    const auto searchResults = EngineHelpDatabase::Search(helpSearchBuffer_, helpSearchExactMatch_);
    ImGui::TextColored(
        kAccentTipColor,
        "【検索結果】 %zu 件の候補が見つかりました（優先順位: タイトル ＞ 見出し ＞ 本文）",
        searchResults.size());
    ImGui::Spacing();

    if (searchResults.empty()) {
        ImGui::TextDisabled("一致するヘルプ項目が見つかりませんでした。別のキーワードでお試しください。");
        if (helpSearchExactMatch_) {
            ImGui::TextDisabled("※ 「完全一致」のチェックを外すと、部分一致でヒットする場合があります。");
        }
        return;
    }

    if (!ImGui::BeginChild("HelpSearchResultsScroll", ImVec2(0.0f, 0.0f), false)) return;

    for (size_t i = 0; i < searchResults.size(); ++i) {
        const auto& res = searchResults[i];
        ImGui::PushID(static_cast<int>(i));

        if (res.matchType == HelpMatchType::Title) {
            ImGui::TextColored(kAccentTitleMatchCol, "[タイトル一致]");
        } else if (res.matchType == HelpMatchType::Heading) {
            ImGui::TextColored(kAccentHeadingMatchCol, "[見出し一致]");
        } else {
            ImGui::TextColored(kAccentBodyMatchCol, "[本文一致]");
        }
        ImGui::SameLine();
        ImGui::TextDisabled("[%s]", res.article->category.c_str());
        ImGui::SameLine();
        ImGui::TextColored(kAccentKeyColor, "%s", res.article->title.c_str());
        ImGui::SameLine();

        if (ImGui::SmallButton("このタブを開く ▶")) {
            helpWindowTargetTab_ = res.article->targetTabIndex;
            helpSearchBuffer_[0] = '\0';
        }

        ImGui::Indent(kIndentWidth);
        if (res.section) {
            ImGui::TextColored(kAccentHeadingMatchCol, "◆ %s", res.section->heading.c_str());
        }
        ImGui::TextWrapped("%s", res.matchedSnippet.c_str());
        ImGui::Unindent(kIndentWidth);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void DebugEditor::DrawHelpTabBar() {
    constexpr ImVec4 kAccentKeyColor = { 0.4f, 0.85f, 1.0f, 1.0f };
    constexpr float kIndentWidth = 20.0f;
    constexpr int kNoTargetTab = -1;

    if (!ImGui::BeginTabBar("HelpTabBar", ImGuiTabBarFlags_None)) return;

    struct HelpTabDef {
        int tabIndex;
        const char* label;
    };
    constexpr HelpTabDef kHelpTabs[] = {
        { HelpTabIndex::kShortcuts,    "○ ショートカット一覧" },
        { HelpTabIndex::kScene,        "○ シーン＆ヒエラルキー" },
        { HelpTabIndex::kPrefab,       "○ プレハブ＆アセット管理" },
        { HelpTabIndex::kComponents,   "○ コンポーネント機能一覧" },
        { HelpTabIndex::kScripting,    "○ スクリプト開発ガイド" },
        { HelpTabIndex::kAnimation,    "○ アニメーション＆3D形状" },
        { HelpTabIndex::kParticles,    "○ エフェクト＆パーティクル" },
        { HelpTabIndex::kArchitecture, "○ エンジン設計＆構造" },
        { HelpTabIndex::kWindows,      "○ 全ウィンドウ操作マニュアル" }
    };

    const auto& allArticles = EngineHelpDatabase::GetAllArticles();
    for (const auto& tab : kHelpTabs) {
        const ImGuiTabItemFlags tabFlags = (helpWindowTargetTab_ == tab.tabIndex) ? ImGuiTabItemFlags_SetSelected : 0;
        if (!ImGui::BeginTabItem(tab.label, nullptr, tabFlags)) continue;

        ImGui::Spacing();
        if (ImGui::BeginChild("HelpTabContentScroll", ImVec2(0.0f, 0.0f), false)) {
            for (const auto& article : allArticles) {
                if (article.targetTabIndex != tab.tabIndex) continue;

                ImGui::PushID(article.id.c_str());
                if (ImGui::CollapsingHeader(article.title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Indent(kIndentWidth);
                    for (const auto& sec : article.sections) {
                        ImGui::TextColored(kAccentKeyColor, "■ %s", sec.heading.c_str());
                        ImGui::TextWrapped("%s", sec.body.c_str());
                        ImGui::Spacing();
                    }
                    ImGui::Unindent(kIndentWidth);
                }
                ImGui::Spacing();
                ImGui::PopID();
            }
            ImGui::EndChild();
        }
        ImGui::EndTabItem();
    }

    ImGui::EndTabBar();
    helpWindowTargetTab_ = kNoTargetTab;
}

void DebugEditor::OpenMapStudio(const std::string& mapAssetPath) {
    showMapStudio_ = true;
    if (mapStudioWindow_ && !mapAssetPath.empty()) {
        mapStudioWindow_->OpenMapAsset(mapAssetPath);
    }
    SyncCurrentWorkspaceWindowState();
}
#endif
