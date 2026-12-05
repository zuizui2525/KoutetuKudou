#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Graphics/PSO/Manager/PSOManager.h"
#include "Engine/Base/Log/Log.h"

class DebugEditor;

/// <summary>
/// DirectX 12・ウィンドウ・ログ・PSO・ImGui・デバッグエディタを統合管理するエンジン中核クラス（シングルトン）
/// </summary>
class Zuizui {
private:
    struct PrivateTag {};

public:
    explicit Zuizui(PrivateTag);
    ~Zuizui();
    Zuizui(const Zuizui&) = delete;
    Zuizui& operator=(const Zuizui&) = delete;

    /// <summary>
    /// Zuizui エンジンのシングルトンインスタンスを取得します。
    /// </summary>
    static Zuizui* GetInstance();

    /// <summary>
    /// ウィンドウ・DirectX 12・PSO・ImGui・デバッグエディタなどの基盤を初期化します。
    /// </summary>
    void Initialize(
        const wchar_t* title = L"title",
        const int32_t width = WindowApp::kClientWidth,
        const int32_t height = WindowApp::kClientHeight);

    /// <summary>
    /// エンジン基盤・DirectX 12・ウィンドウを安全な順序で終了・解放します。
    /// </summary>
    void Finalize();

    /// <summary>
    /// デバッグエディタおよび関連リソースを先行解放します。
    /// </summary>
    void FinalizeEditor();

    /// <summary>
    /// OS ウィンドウメッセージを処理し、終了要求が来ていれば true を返します。
    /// </summary>
    bool ProcessMessage() { return window->ProcessMessage(); }

    /// <summary>
    /// ImGui の新規フレームを開始します。
    /// </summary>
    void ImGuiBegin();

    /// <summary>
    /// ImGui のフレーム描画コマンドを構築・終了します。
    /// </summary>
    void ImGuiEnd();

    /// <summary>
    /// フレームの描画開始処理（レンダーターゲット設定・クリア等）を実行します。
    /// </summary>
    void BeginFrame();

    /// <summary>
    /// フレームの描画終了処理（Present・GPU 同期等）を実行します。
    /// </summary>
    void EndFrame();

    /// <summary>
    /// DirectX 12 デバイス（ID3D12Device）を取得します。
    /// </summary>
    ID3D12Device* GetDevice() { return dxCommon->GetDevice(); }

    /// <summary>
    /// DirectX 12 基盤管理オブジェクト（DxCommon）を取得します。
    /// </summary>
    DxCommon* GetDxCommon() { return dxCommon.get(); }

    /// <summary>
    /// パイプラインステート管理オブジェクト（PSOManager）を取得します。
    /// </summary>
    PSOManager* GetPSOManager() { return psoManager.get(); }

    /// <summary>
    /// ウィンドウ管理オブジェクト（WindowApp）を取得します。
    /// </summary>
    WindowApp* GetWindow() { return window.get(); }
#ifdef _USEIMGUI
    /// <summary>
    /// エディタ統合ウィンドウ管理オブジェクト（DebugEditor）を取得します。
    /// </summary>
    DebugEditor* GetDebugEditor() { return debugEditor.get(); }
#endif

private:
    static constexpr uint32_t kTargetFps = 60;
    static std::unique_ptr<Zuizui> sInstance_;

    std::unique_ptr<WindowApp> window;
    std::unique_ptr<DxCommon> dxCommon;
    std::unique_ptr<PSOManager> psoManager;

#ifdef _USEIMGUI
    std::unique_ptr<class ImguiManager> imGui;
    std::unique_ptr<class DebugEditor> debugEditor;
#endif
};
