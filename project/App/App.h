#pragma once
#include <memory>
#include <vector>
#include "Engine/Zuizui.h"
#include "Engine/Input/Input.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Light/Manager/LightManager.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include "Engine/Graphics/Objects/3d/Model/ModelManager.h"
#include "Engine/Base/BaseResource.h"
#include "App/Scene/Core/AbstractSceneFactory.h"
#include "Engine/Graphics/PostProcess/PostProcess.h"

/// <summary>
/// アプリケーション全体のライフサイクル（エンジン・各種マネージャ・ポストプロセス・シーン統括）を管理するエントリクラス
/// </summary>
class App {
public:
    /// <summary>
    /// エンジン基盤・リソースマネージャ・シーンファクトリ・ポストプロセスを初期化します。
    /// </summary>
    void Initialize();

    /// <summary>
    /// メインゲームループを実行し、終了要求まで更新・描画を継続します。
    /// </summary>
    void Run();

    /// <summary>
    /// 全マネージャ・リソース・エンジン基盤を安全な順序で解放・終了します。
    /// </summary>
    void Finalize();

    /// <summary>
    /// ウィンドウ終了メッセージ等によりメインループを終了すべきかを取得します。
    /// </summary>
    bool IsEnd() const;

private:
    enum class EditorTab {
        GameView,
        SceneView
    };

    void HandleWindowResize();
    float UpdatePerformanceMetrics();
    void UpdateAudioPauseState(bool shouldAudioPause);
    EditorTab UpdateEditorCameraTab(bool isGameViewVisibleNow, bool isSceneViewVisibleNow);
    void HandlePendingSceneChange(EditorTab determinedTab);
    void UpdateWorld(bool hasMainViewport, bool isPaused);
    void RenderFrame(bool shouldDraw, bool isGameViewVisible);

private:
    // エンジン・システム
    Zuizui* engine_ = nullptr;

    // マネージャ・リソース
    std::unique_ptr<Input> input_;
    std::unique_ptr<CameraManager> cameraMgr_;
    std::unique_ptr<LightManager> lightMgr_;
    std::unique_ptr<TextureManager> texMgr_;
    std::unique_ptr<ModelManager> modelMgr_;
    std::unique_ptr<AbstractSceneFactory> sceneFactory_;

    // ポストプロセス管理
    std::unique_ptr<PostProcess> postProcess_;

    // メインループ状態
    int32_t lastClientWidth_ = 0;
    int32_t lastClientHeight_ = 0;
    bool hasRecordedClientSize_ = false;
    float cachedMemoryMb_ = 0.0f;
    float memoryPollTimer_ = 0.0f;
    float spikeWarningCooldown_ = 0.0f;
    bool lastAudioPausedState_ = false;
    bool isFirstAudioCheck_ = true;
    std::string currentGameCamera_;
    EditorTab currentActiveTab_ = EditorTab::GameView;
};
