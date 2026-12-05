#include "App/App.h"
#include "Editor/Core/DebugEditor.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/SceneTransitionManager.h"
#include "App/Scene/Core/SceneFactory.h"
#include "App/Load/ResourceLoader.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/Camera/Debug/DebugCamera.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectFactory.h"
#include "Engine/Component/Components/GPUParticleComponent.h"
#include "Engine/Graphics/Objects/Effect/GPU/GPUParticleObject.h"
#include "Engine/Base/Log/Log.h"
#include "App/Scene/Core/SceneSerializer.h"
#include "Engine/Base/DeferredRelease/DeferredReleaseManager.h"
#include "Editor/Command/CommandHistory.h"
#include "Editor/Viewport/SceneViewWindow.h"
#include "Editor/Viewport/GameViewWindow.h"
#include "Engine/Audio/Audio.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include <chrono>
#include <format>
#include <psapi.h>

#pragma comment(lib, "psapi.lib")

namespace {
    constexpr float kGameAspectWidth = 16.0f;
    constexpr float kGameAspectHeight = 9.0f;
    constexpr float kGameAspectRatio = kGameAspectWidth / kGameAspectHeight;
    constexpr float kSplitRightRatio = 0.7f;
    constexpr float kOrthoNearZ = 0.0f;
    constexpr float kOrthoFarZ = 100.0f;
    constexpr float kMinDeltaTimeSec = 0.0001f;
    constexpr float kMaxDeltaTimeSec = 1.0f;
    constexpr float kBytesPerMegabyte = 1024.0f * 1024.0f;
    constexpr float kMemoryPollIntervalSec = 0.5f;
    constexpr float kSpikeFpsThreshold = 30.0f;
    constexpr float kSpikeWarningCooldownMax = 5.0f;
}

void App::Initialize() {
    // システム
    engine_ = Zuizui::GetInstance();
    EngineResource::SetEngine(engine_);
#ifdef _USEIMGUI
    engine_->Initialize(L"ZuizuiEngine");
#else
    engine_->Initialize(L"LE3C_06_イトウ_カズイ_鋼鉄駆動");
#endif

    input_ = std::make_unique<Input>();
    input_->Initialize();
    InputResource::SetInput(input_.get());

    cameraMgr_ = std::make_unique<CameraManager>();
    cameraMgr_->Initialize();
    CameraResource::SetCameraManager(cameraMgr_.get());

    lightMgr_ = std::make_unique<LightManager>();
    lightMgr_->Initialize();
    LightResource::SetLightManager(lightMgr_.get());

    texMgr_ = std::make_unique<TextureManager>();
    texMgr_->Initialize();
    TextureResource::SetTextureManager(texMgr_.get());

    modelMgr_ = std::make_unique<ModelManager>();
    modelMgr_->Initialize();
    ModelResource::SetModelManager(modelMgr_.get());

    // リソースの一括ロード
    ResourceLoader::LoadAll();

    // エフェクトマネージャの初期化と全エフェクト登録
    EffectManager::GetInstance()->Initialize();
    EffectFactory::GetInstance()->RegisterAllEffects();

    sceneFactory_ = std::make_unique<SceneFactory>();
    SceneManager::GetInstance()->SetSceneFactory(sceneFactory_.get());
    SceneManager::GetInstance()->Initialize();

#ifdef _USEIMGUI
    const std::string startupScene = SceneManager::GetInstance()->GetDebugStartupSceneName();
#else
    const std::string startupScene = SceneManager::GetInstance()->GetReleaseStartupSceneName();
#endif
    SceneManager::GetInstance()->ChangeSceneImmediate(startupScene);

    // --- PostProcess の初期化 ---
    postProcess_ = std::make_unique<PostProcess>();
    postProcess_->Initialize();

    SceneManager::GetInstance()->SetPostProcess(postProcess_.get());

    // [Task 2-4] シーンシリアライザの動的コンポーネント着脱・保存・復元の単体テスト
    bool selfTestPassed = SceneSerializer::RunSelfTest();
    Log::Write(selfTestPassed
        ? L" ├─ 【単体テスト成功】 SceneSerializer 動的コンポーネント保存・復元テストに合格しました。"
        : L" ├─ 【単体テスト失敗】 SceneSerializer のテストに失敗しました。");
}

void App::HandleWindowResize() {
    HWND hwnd = engine_->GetWindow()->GetHWND();
    RECT clientRect{};
    GetClientRect(hwnd, &clientRect);
    const int32_t currentWidth = clientRect.right - clientRect.left;
    const int32_t currentHeight = clientRect.bottom - clientRect.top;

    if (!hasRecordedClientSize_) {
        lastClientWidth_ = currentWidth;
        lastClientHeight_ = currentHeight;
        hasRecordedClientSize_ = true;
        return;
    }

    if (currentWidth <= 0 || currentHeight <= 0) return;
    if (currentWidth == lastClientWidth_ && currentHeight == lastClientHeight_) return;

    // 1. スワップチェーンのみリサイズ（レンダーテクスチャおよび深度バッファは基準解像度 1280x720 固定）
    engine_->GetDxCommon()->ResizeSwapChain(currentWidth, currentHeight);

    // 2. カメラのプロジェクションアスペクト比はゲーム基準の 16:9 に固定
    cameraMgr_->UpdateAllProjection(kGameAspectRatio);

    // 3. "Zoom" カメラ（右画面 70% 表示）が存在する場合、分割比率を反映したアスペクト比を再設定
    if (auto* zoomCam = cameraMgr_->GetCamera(CameraManager::kZoomCameraName)) {
        zoomCam->UpdateProjection(kGameAspectRatio * kSplitRightRatio);
    }

    // 4. 2D プロジェクション行列も基準解像度 (1280x720) に固定
    cameraMgr_->SetProjectionMatrix2D(Math::MakeOrthographicMatrix(
        0.0f, 0.0f,
        static_cast<float>(WindowApp::kClientWidth),
        static_cast<float>(WindowApp::kClientHeight),
        kOrthoNearZ, kOrthoFarZ
    ));

    lastClientWidth_ = currentWidth;
    lastClientHeight_ = currentHeight;
}

float App::UpdatePerformanceMetrics() {
    static auto sLastTime = std::chrono::steady_clock::now();
    const auto currentTime = std::chrono::steady_clock::now();
    float deltaTime = std::chrono::duration<float>(currentTime - sLastTime).count();
    sLastTime = currentTime;

    if (deltaTime < kMinDeltaTimeSec) {
        deltaTime = kMinDeltaTimeSec;
    }
    if (deltaTime > kMaxDeltaTimeSec) {
        deltaTime = kMaxDeltaTimeSec;
    }
    const float currentFps = 1.0f / deltaTime;

    memoryPollTimer_ -= deltaTime;
    if (memoryPollTimer_ <= 0.0f || cachedMemoryMb_ == 0.0f) {
        PROCESS_MEMORY_COUNTERS pmc{};
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            cachedMemoryMb_ = static_cast<float>(pmc.WorkingSetSize) / kBytesPerMegabyte;
        }
        memoryPollTimer_ = kMemoryPollIntervalSec;
    }

    if (spikeWarningCooldown_ > 0.0f) {
        spikeWarningCooldown_ -= deltaTime;
    }

#ifdef _USEIMGUI
    if (currentFps < kSpikeFpsThreshold && spikeWarningCooldown_ <= 0.0f) {
        Log::Write(std::format(
            "[警告] 高負荷スパイク検知: FPSが一時的に低下しました ({:.1f} FPS)"
            " | 物理メモリ使用量: {:.2f} MB | フレーム時間: {:.4f} 秒",
            currentFps, cachedMemoryMb_, deltaTime));
        spikeWarningCooldown_ = kSpikeWarningCooldownMax;
    }
#endif

    return deltaTime;
}

void App::UpdateAudioPauseState(bool shouldAudioPause) {
    if (!isFirstAudioCheck_ && shouldAudioPause == lastAudioPausedState_) return;

    lastAudioPausedState_ = shouldAudioPause;
    isFirstAudioCheck_ = false;
    if (shouldAudioPause) {
        Audio::GetInstance()->PauseAll();
    } else {
        Audio::GetInstance()->ResumeAll();
    }
}

App::EditorTab App::UpdateEditorCameraTab(bool isGameViewVisibleNow, bool isSceneViewVisibleNow) {
    // 現在アクティブなカメラが Editor 以外なら、ゲーム側の正規カメラとして記録
    const std::string activeCamName = cameraMgr_->GetActiveCameraName();
    if (!activeCamName.empty() && activeCamName != CameraManager::kEditorCameraName) {
        currentGameCamera_ = activeCamName;
    }
    if (currentGameCamera_.empty()) {
        currentGameCamera_ = cameraMgr_->GetDefaultGameCameraName();
    }

#ifdef _USEIMGUI
    EditorTab determinedTab = currentActiveTab_;
    if (isGameViewVisibleNow && !isSceneViewVisibleNow) {
        determinedTab = EditorTab::GameView;
    } else if (isSceneViewVisibleNow && !isGameViewVisibleNow) {
        determinedTab = EditorTab::SceneView;
    } else if (isGameViewVisibleNow && isSceneViewVisibleNow) {
        if (GameViewWindow::IsGameViewFocused() || GameViewWindow::IsMouseOnGameView()) {
            determinedTab = EditorTab::GameView;
        } else if (SceneViewWindow::IsSceneViewFocused() || SceneViewWindow::IsMouseOnSceneView()) {
            determinedTab = EditorTab::SceneView;
        }
    }

    if (determinedTab == EditorTab::SceneView && currentActiveTab_ != EditorTab::SceneView) {
        currentActiveTab_ = EditorTab::SceneView;
        if (cameraMgr_->HasCamera(CameraManager::kEditorCameraName)) {
            BaseCamera* gameCam = cameraMgr_->GetCamera(currentGameCamera_);
            if (auto* dc = dynamic_cast<DebugCamera*>(cameraMgr_->GetCamera(CameraManager::kEditorCameraName))) {
                if (gameCam) {
                    dc->SetPosition(gameCam->GetPosition());
                    dc->SetRotation(gameCam->GetCalculatedRotation());
                }
                dc->SetActive(true);
            }
            if (SceneViewWindow::GetCameraMode() == SceneViewWindow::CameraMode::DebugCamera) {
                cameraMgr_->SetActiveCamera(CameraManager::kEditorCameraName);
            }
        }
    } else if (determinedTab == EditorTab::GameView && currentActiveTab_ != EditorTab::GameView) {
        currentActiveTab_ = EditorTab::GameView;
        if (!currentGameCamera_.empty() && cameraMgr_->HasCamera(currentGameCamera_)) {
            cameraMgr_->SetActiveCamera(currentGameCamera_);
        }
    }

    if (determinedTab == EditorTab::GameView) {
        if (cameraMgr_->GetActiveCameraName() == CameraManager::kEditorCameraName) {
            if (!currentGameCamera_.empty() && cameraMgr_->HasCamera(currentGameCamera_)) {
                cameraMgr_->SetActiveCamera(currentGameCamera_);
            }
        }
    }
    return determinedTab;
#else
    (void)isGameViewVisibleNow;
    (void)isSceneViewVisibleNow;
    return EditorTab::GameView;
#endif
}

void App::HandlePendingSceneChange(EditorTab determinedTab) {
    if (!SceneManager::GetInstance()->ProcessPendingSceneChange()) return;

    // 1. 新シーンが設定したアクティブカメラを優先採用
    const std::string currentActive = cameraMgr_->GetActiveCameraName();
    if (!currentActive.empty() && currentActive != CameraManager::kEditorCameraName) {
        currentGameCamera_ = currentActive;
    } else {
        currentGameCamera_ = cameraMgr_->GetDefaultGameCameraName();
    }

    // 2. デバッグカメラの位置・回転を新シーンのゲームカメラへ同期
    if (!currentGameCamera_.empty()
        && cameraMgr_->HasCamera(currentGameCamera_)
        && cameraMgr_->HasCamera(CameraManager::kEditorCameraName)) {
        BaseCamera* gameCam = cameraMgr_->GetCamera(currentGameCamera_);
        if (auto* dc = dynamic_cast<DebugCamera*>(cameraMgr_->GetCamera(CameraManager::kEditorCameraName))) {
            if (gameCam) {
                dc->SetPosition(gameCam->GetPosition());
                dc->SetRotation(gameCam->GetCalculatedRotation());
            }
        }
    }

    // 3. 表示中のタブに応じてアクティブカメラを確定
    if (determinedTab == EditorTab::SceneView) {
        cameraMgr_->SetActiveCamera(CameraManager::kEditorCameraName);
    } else {
        cameraMgr_->SetActiveCamera(currentGameCamera_);
    }
}

void App::UpdateWorld(bool hasMainViewport, bool isPaused) {
    if (!hasMainViewport) {
        // メインビューポート非表示時（Map Studio / Particle Studio 等）は定数バッファ同期のみ実行
        cameraMgr_->Update();
        lightMgr_->Update();
        return;
    }

    if (!isPaused) {
        EffectManager::GetInstance()->Update();
        SceneManager::GetInstance()->Update();

        // アクティブカメラが DebugCamera の場合は再生中もマウス・キー入力で操作可能にする
        if (auto* dc = dynamic_cast<DebugCamera*>(cameraMgr_->GetActiveCamera())) {
            dc->Update(input_.get());
        }
        cameraMgr_->Update();
        lightMgr_->Update();
        return;
    }

    // ポーズ中であっても DrawRoute フェーズおよびマップ編集モードは入力・操作を継続更新
    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    const bool isDrawRouteMode =
        (phaseCtrl && phaseCtrl->GetCurrentPhase() == GamePhaseControllerScript::Phase::DrawRoute);
    if (isDrawRouteMode
        || cameraMgr_->GetActiveCameraName() == CameraManager::kZoomCameraName
        || currentGameCamera_ == CameraManager::kZoomCameraName) {
        SceneManager::GetInstance()->Update();
    }

    if (auto* dc = dynamic_cast<DebugCamera*>(cameraMgr_->GetActiveCamera())) {
        dc->Update(input_.get());
    }

    cameraMgr_->Update();
    lightMgr_->Update();

    // ポーズ中のプロパティ編集を即座に反映するため、全オブジェクトの行列を再計算
    const auto& objects = SceneHierarchy::GetInstance()->GetObjects();
    for (auto* obj : objects) {
        if (obj) {
            obj->UpdateEditor();
        }
    }

    // エディタ停止中もエフェクトのプレビューを継続更新
    EffectManager::GetInstance()->Update();
    EffectManager::GetInstance()->UpdateMatrices();
}

void App::RenderFrame(bool shouldDraw, bool isGameViewVisible) {
    engine_->BeginFrame();

    if (shouldDraw) {
        // 1. 3D シーン描画パス（RenderTexture への描画）
        postProcess_->PreDraw();
        SceneManager::GetInstance()->Draw();
        postProcess_->PostDraw();

        // 2. ポストエフェクト適用
        postProcess_->ProcessEffects();

        // 3. 2D / UI 描画パス（ポストエフェクト適用後のオーバーレイ描画）
        postProcess_->PreDraw2D();
        SceneManager::GetInstance()->Draw2D();
        SceneTransitionManager::GetInstance()->DrawOverlay2D();
        postProcess_->PostDraw2D();

        // 4. GameView 非表示時はスワップチェーン全体へコピー
        if (!isGameViewVisible) {
            postProcess_->CopyToSwapChain();
        }
    }

    engine_->EndFrame();
}

void App::Run() {
    engine_->GetDxCommon()->FrameStart();

    HandleWindowResize();
    const float deltaTime = UpdatePerformanceMetrics();

    // 入力とログは再生状態・ワークスペースに関わらず毎フレーム更新
    input_->Update();
    Log::Update(deltaTime);

    bool isPaused = false;
    bool isGameViewVisible = false;

#ifdef _USEIMGUI
    engine_->ImGuiBegin();
    SceneManager::GetInstance()->ImGuiControl();
    engine_->ImGuiEnd();
    if (auto* debugEditor = engine_->GetDebugEditor()) {
        isGameViewVisible = debugEditor->IsGameViewVisible();
        isPaused = debugEditor->IsPaused();
    }
    const bool isGameViewVisibleNow = GameViewWindow::IsGameViewVisible();
    const bool isSceneViewVisibleNow = SceneViewWindow::IsSceneViewVisible();
    const bool hasMainViewport = isGameViewVisibleNow || isSceneViewVisibleNow;
#else
    const bool isGameViewVisibleNow = true;
    const bool isSceneViewVisibleNow = false;
    const bool hasMainViewport = true;
#endif

    // メインビューポート非表示時またはポーズ中は音声を自動一時停止
    UpdateAudioPauseState(isPaused || !hasMainViewport);

    const EditorTab determinedTab = UpdateEditorCameraTab(isGameViewVisibleNow, isSceneViewVisibleNow);
    HandlePendingSceneChange(determinedTab);
    UpdateWorld(hasMainViewport, isPaused);

    const bool shouldDraw = hasMainViewport && (!isPaused || isGameViewVisibleNow || isSceneViewVisibleNow);
    RenderFrame(shouldDraw, isGameViewVisible);
}

void App::Finalize() {
    Log::Write(L"========================================= [アプリケーション終了処理開始] =========================================");

    // 1. シーンの破棄（シーン内のすべてのGameObject、コンポーネント、リソース参照を破棄）
    SceneManager::GetInstance()->ClearCurrentScene();

    // 2. コマンド履歴（Undo / Redo スタックに退避された GameObject 等）の明示的破棄
    //    （削除コマンドが GameObject を保持しているため、リソース解放漏れを防ぐためにクリア）
    CommandHistory::GetInstance()->Clear();

    // 3. シーン階層（ヒエラルキー）の選択・登録情報クリア
    SceneHierarchy::GetInstance()->Clear();

    // 4. エフェクトシステム・画面遷移オーバーレイの破棄
    SceneTransitionManager::GetInstance()->Finalize();
    EffectManager::GetInstance()->Finalize();
    GPUParticleComponent::ClearPool();
    GPUParticleObject::DestroyPipelines();

    // 5. GPUパイプラインの完了を同期待機（破棄リソースを参照する描画コマンドの完了を保証）
    if (engine_ && engine_->GetDxCommon()) {
        engine_->GetDxCommon()->FlushGPU();
    }

    // 5.5. デバッグエディタ（MapStudio, ParticleStudio 等）の先行終了処理
    //      （CameraManager や TextureManager が生存している安全な状態でエディタ内リソースを解放）
    if (engine_) {
        engine_->FinalizeEditor();
    }

    // 6. アプリケーションが所有するグラフィックスマネージャ・リソースの明示的破棄
    //    （DxCommon / Device / CoUninitialize の前にすべて安全に解放する）
    postProcess_.reset();
    modelMgr_.reset();
    ModelResource::SetModelManager(nullptr);
    texMgr_.reset();
    TextureResource::SetTextureManager(nullptr);
    lightMgr_.reset();
    LightResource::SetLightManager(nullptr);
    cameraMgr_.reset();
    CameraResource::SetCameraManager(nullptr);
    input_.reset();
    InputResource::SetInput(nullptr);
    sceneFactory_.reset();

    // 7. 遅延解放キューに残ったリソースを完全解放
    DeferredReleaseManager::GetInstance()->ReleaseAll();

    // 8. エンジン基盤の終了処理（PSO、ImGui、DxCommon、Device破棄、CoUninitialize）
    engine_->Finalize();

    Log::Write(L"========================================= [アプリケーション終了処理完了] =========================================");
}

bool App::IsEnd() const {
    return !engine_->ProcessMessage();
}
