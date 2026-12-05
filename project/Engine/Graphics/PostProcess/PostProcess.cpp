#include "Engine/Graphics/PostProcess/PostProcess.h"
#include "Engine/Graphics/PostProcess/CopyImagePass.h"
#include "Engine/Graphics/PostProcess/GaussianBlurXPass.h"
#include "Engine/Graphics/PostProcess/GaussianBlurYPass.h"
#include "Engine/Graphics/PostProcess/GrayscalePass.h"
#include "Engine/Graphics/PostProcess/SepiaPass.h"
#include "Engine/Graphics/PostProcess/DepthFogBlurPass.h"
#include "Engine/Graphics/PostProcess/VignettePass.h"
#include "Engine/Graphics/PostProcess/BoxFilterPass.h"
#include "Engine/Graphics/PostProcess/UnderwaterPass.h"
#include "Engine/Graphics/PostProcess/DepthOutlinePass.h"
#include "Engine/Graphics/PostProcess/RadialBlurPass.h"
#include "Engine/Graphics/PostProcess/DissolvePass.h"
#include "Engine/Graphics/PostProcess/TVNoisePass.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Base/Log/Log.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include <cassert>
#include <format>

namespace {
    // クリアカラー定数
    const Vector4 kClearColorBlue = { 0.1f, 0.25f, 0.5f, 1.0f }; // 元々の背景色
    const Vector4 kClearColorRed = { 1.0f, 0.0f, 0.0f, 1.0f };
    const Vector4 kClearColorBlack = { 0.0f, 0.0f, 0.0f, 1.0f };

    // 各パスのインデックス定義
    constexpr size_t kPassIndexCopy = 0;
    constexpr size_t kPassIndexGrayscale = 1;
    constexpr size_t kPassIndexSepia = 2;
    constexpr size_t kPassIndexDepthFogBlur = 3;
    constexpr size_t kPassIndexVignette = 4;
    constexpr size_t kPassIndexBoxFilter = 5;
    constexpr size_t kPassIndexGaussianBlurX = 6;
    constexpr size_t kPassIndexGaussianBlurY = 7;
    constexpr size_t kPassIndexUnderwater = 8;
    constexpr size_t kPassIndexDepthOutline = 9;
    constexpr size_t kPassIndexRadialBlur = 10;
    constexpr size_t kPassIndexDissolve = 11;
    constexpr size_t kPassIndexTVNoise = 12;

    // ビューポート深度定数
    constexpr float kViewportMinDepth = 0.0f;
    constexpr float kViewportMaxDepth = 1.0f;

    // GaussianFilter ImGui 調整範囲
    constexpr int32_t kGaussianRadiusMin = 1;
    constexpr int32_t kGaussianRadiusMax = 20;
    constexpr float kGaussianSigmaDragSpeed = 0.05f;
    constexpr float kGaussianSigmaMin = 0.1f;
    constexpr float kGaussianSigmaMax = 50.0f;

    // パス未取得時のフォールバック既定値
    constexpr int32_t kDefaultKernelRadius = 1;
    constexpr float kDefaultGaussianSigma = 2.0f;
    constexpr float kDefaultDepthOutlineEdgeWidth = 1.0f;
    constexpr float kDefaultDepthOutlineThreshold = 0.1f;
    constexpr float kDefaultDepthOutlineScale = 6.0f;
    constexpr Vector2 kDefaultRadialBlurCenter = { 0.5f, 0.5f };
    constexpr Vector3 kDefaultDissolveEdgeColor = { 1.0f, 0.5f, 0.0f };
    constexpr float kDefaultTVNoiseStrength = 0.5f;
}

void PostProcess::Initialize() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);

    renderTexture_ = std::make_unique<RenderTexture>();
    renderTextureTemp_ = std::make_unique<RenderTexture>();

    // 初期化時のクリアカラー（ゲーム本編・全ホラーシーンの既定に合わせ黒で統一し、起動・遷移時のRT再生成を回避）
    const Vector4 kClearColor = kClearColorBlack;

    // RTVは拡張したヒープのインデックス2および3を使用
    constexpr UINT kRtvIndex = 2;
    constexpr UINT kRtvIndexTemp = 3;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = engine->GetDxCommon()->GetRtvHandle(kRtvIndex);
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandleTemp = engine->GetDxCommon()->GetRtvHandle(kRtvIndexTemp);

    // SRVヒープのシステム予約スロット（インデックス1および2）を静的に割り当て
    ID3D12DescriptorHeap* srvHeap = engine->GetDxCommon()->GetSrvHeap();
    D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU = srvHeap->GetCPUDescriptorHandleForHeapStart();
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU = srvHeap->GetGPUDescriptorHandleForHeapStart();
    D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPUTemp = srvHeap->GetCPUDescriptorHandleForHeapStart();
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPUTemp = srvHeap->GetGPUDescriptorHandleForHeapStart();

    UINT srvDescriptorSize = engine->GetDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    constexpr UINT kReservedSrvIndex = TextureManager::kReservedPostProcessMainIndex;
    constexpr UINT kReservedSrvIndexTemp = TextureManager::kReservedPostProcessTempIndex;
    srvHandleCPU.ptr += kReservedSrvIndex * srvDescriptorSize;
    srvHandleGPU.ptr += kReservedSrvIndex * srvDescriptorSize;
    srvHandleCPUTemp.ptr += kReservedSrvIndexTemp * srvDescriptorSize;
    srvHandleGPUTemp.ptr += kReservedSrvIndexTemp * srvDescriptorSize;

    // メインのレンダーテクスチャ初期化
    renderTexture_->Initialize(
        engine->GetDevice(),
        WindowApp::kClientWidth,
        WindowApp::kClientHeight,
        DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
        kClearColor,
        rtvHandle,
        srvHandleCPU,
        srvHandleGPU,
        L"PostProcessMain"
    );

    // ピンポン用中間テクスチャ初期化
    renderTextureTemp_->Initialize(
        engine->GetDevice(),
        WindowApp::kClientWidth,
        WindowApp::kClientHeight,
        DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
        kClearColor,
        rtvHandleTemp,
        srvHandleCPUTemp,
        srvHandleGPUTemp,
        L"PostProcessTemp"
    );

    // 各個別パスの登録と初期化
    passes_.push_back(std::make_unique<CopyImagePass>());      // 0: Copy
    passes_.push_back(std::make_unique<GrayscalePass>());      // 1: Grayscale
    passes_.push_back(std::make_unique<SepiaPass>());          // 2: Sepia
    passes_.push_back(std::make_unique<DepthFogBlurPass>());   // 3: DepthFogBlur（Vignette の直前で遠景霧・ぼかし）
    passes_.push_back(std::make_unique<VignettePass>());       // 4: Vignette
    passes_.push_back(std::make_unique<BoxFilterPass>());      // 5: BoxFilter
    passes_.push_back(std::make_unique<GaussianBlurXPass>());  // 6: GaussianBlurX
    passes_.push_back(std::make_unique<GaussianBlurYPass>());  // 7: GaussianBlurY
    passes_.push_back(std::make_unique<UnderwaterPass>());     // 8: Underwater
    passes_.push_back(std::make_unique<DepthOutlinePass>());   // 9: DepthOutline
    passes_.push_back(std::make_unique<RadialBlurPass>());     // 10: RadialBlur
    passes_.push_back(std::make_unique<DissolvePass>());       // 11: Dissolve
    passes_.push_back(std::make_unique<TVNoisePass>());        // 12: TVNoise

    // 全パスの初期化
    for (auto& pass : passes_) {
        pass->Initialize(engine->GetDevice());
    }
}

void PostProcess::PreDraw() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);
    assert(renderTexture_ != nullptr);

    ID3D12GraphicsCommandList* commandList = engine->GetDxCommon()->GetCommandList();
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = engine->GetDxCommon()->GetDsvHeap()->GetCPUDescriptorHandleForHeapStart();

    // メインのレンダーテクスチャを描画ターゲットに設定してクリア
    renderTexture_->PreDraw(commandList, dsvHandle);

    // 3D描画用ビューポートおよびシザー矩形の設定（レンダーテクスチャ解像度1280x720に統一）
    D3D12_VIEWPORT vp{};
    vp.Width = static_cast<float>(WindowApp::kClientWidth);
    vp.Height = static_cast<float>(WindowApp::kClientHeight);
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.MinDepth = kViewportMinDepth;
    vp.MaxDepth = kViewportMaxDepth;

    D3D12_RECT sr{};
    sr.left = 0;
    sr.right = static_cast<LONG>(WindowApp::kClientWidth);
    sr.top = 0;
    sr.bottom = static_cast<LONG>(WindowApp::kClientHeight);

    commandList->RSSetViewports(1, &vp);
    commandList->RSSetScissorRects(1, &sr);
}

void PostProcess::PostDraw() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);
    assert(renderTexture_ != nullptr);

    ID3D12GraphicsCommandList* commandList = engine->GetDxCommon()->GetCommandList();
    renderTexture_->PostDraw(commandList);
}

D3D12_GPU_DESCRIPTOR_HANDLE PostProcess::GetFinalSrvGpuHandle() const {
    std::vector<IPostProcessPass*> activePasses;
    for (size_t i = 1; i < passes_.size(); ++i) {
        if (passes_[i]->IsActive()) {
            activePasses.push_back(passes_[i].get());
        }
    }
    if (activePasses.empty()) {
        // エフェクトがない場合はそのままメインのレンダーテクスチャSRVを返す
        return renderTexture_->GetSrvGpuHandle();
    }
    // エフェクトがある場合、最終結果は常に `renderTextureTemp_` に格納されます
    return renderTextureTemp_->GetSrvGpuHandle();
}

ID3D12Resource* PostProcess::GetFinalResource() const {
    std::vector<IPostProcessPass*> activePasses;
    for (size_t i = 1; i < passes_.size(); ++i) {
        if (passes_[i]->IsActive()) {
            activePasses.push_back(passes_[i].get());
        }
    }
    if (activePasses.empty()) {
        return renderTexture_->GetResource();
    }
    return renderTextureTemp_->GetResource();
}

RenderTexture* PostProcess::GetFinalRenderTexture() const {
    std::vector<IPostProcessPass*> activePasses;
    for (size_t i = 1; i < passes_.size(); ++i) {
        if (passes_[i]->IsActive()) {
            activePasses.push_back(passes_[i].get());
        }
    }
    if (activePasses.empty()) {
        return renderTexture_.get();
    }
    return renderTextureTemp_.get();
}

void PostProcess::PreDraw2D() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);
    RenderTexture* finalTarget = GetFinalRenderTexture();
    assert(finalTarget != nullptr);

    ID3D12GraphicsCommandList* commandList = engine->GetDxCommon()->GetCommandList();

    // 既存のポストエフェクト結果を保持したまま描画ターゲットに設定
    finalTarget->PreDrawWithoutClear(commandList);

    // 2D描画用ビューポートおよびシザー矩形の設定（レンダーターゲット解像度1280x720と完全一致）
    D3D12_VIEWPORT vp{};
    vp.Width = static_cast<float>(WindowApp::kClientWidth);
    vp.Height = static_cast<float>(WindowApp::kClientHeight);
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.MinDepth = kViewportMinDepth;
    vp.MaxDepth = kViewportMaxDepth;

    D3D12_RECT sr{};
    sr.left = 0;
    sr.right = static_cast<LONG>(WindowApp::kClientWidth);
    sr.top = 0;
    sr.bottom = static_cast<LONG>(WindowApp::kClientHeight);

    commandList->RSSetViewports(1, &vp);
    commandList->RSSetScissorRects(1, &sr);
}

void PostProcess::PostDraw2D() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);
    RenderTexture* finalTarget = GetFinalRenderTexture();
    assert(finalTarget != nullptr);

    ID3D12GraphicsCommandList* commandList = engine->GetDxCommon()->GetCommandList();
    finalTarget->PostDraw(commandList);
}

void PostProcess::ProcessEffects() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);
    assert(renderTexture_ != nullptr);
    assert(renderTextureTemp_ != nullptr);

    ID3D12GraphicsCommandList* commandList = engine->GetDxCommon()->GetCommandList();

    // ポストプロセスのフルスクリーンパス描画用にプリミティブトポロジーを確実にTRIANGLELISTに設定
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // エフェクト描画用ビューポートおよびシザー矩形の設定（レンダーテクスチャ基準解像度1280x720に完全統一）
    D3D12_VIEWPORT vpEffect{};
    vpEffect.Width = static_cast<float>(WindowApp::kClientWidth);
    vpEffect.Height = static_cast<float>(WindowApp::kClientHeight);
    vpEffect.TopLeftX = 0.0f;
    vpEffect.TopLeftY = 0.0f;
    vpEffect.MinDepth = kViewportMinDepth;
    vpEffect.MaxDepth = kViewportMaxDepth;

    D3D12_RECT srEffect{};
    srEffect.left = 0;
    srEffect.right = static_cast<LONG>(WindowApp::kClientWidth);
    srEffect.top = 0;
    srEffect.bottom = static_cast<LONG>(WindowApp::kClientHeight);

    commandList->RSSetViewports(1, &vpEffect);
    commandList->RSSetScissorRects(1, &srEffect);

    // アクティブなパスを収集（CopyImagePassは除く）
    std::vector<IPostProcessPass*> activePasses;
    for (size_t i = 1; i < passes_.size(); ++i) {
        if (passes_[i]->IsActive()) {
            activePasses.push_back(passes_[i].get());
        }
    }

    if (activePasses.empty()) {
        renderTextureTemp_->PostDraw(commandList);
        return; // エフェクトがないなら何もしない
    }

    // レンダーターゲット遷移用の深度ステンシルハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = engine->GetDxCommon()->GetDsvHeap()->GetCPUDescriptorHandleForHeapStart();

    // ピンポンバッファのポインタ切り替えによるチェイン描画
    RenderTexture* currentInput = renderTexture_.get();
    RenderTexture* currentOutput = renderTextureTemp_.get();

    for (size_t i = 0; i < activePasses.size(); ++i) {
        // すべてテクスチャに出力する（深度バッファのクリアは行わない）
        currentOutput->PreDraw(commandList, dsvHandle, false);
        activePasses[i]->Draw(commandList, currentInput->GetSrvGpuHandle());
        currentOutput->PostDraw(commandList);

        // 次のパスに向けてインプットとアウトプットを反転
        currentInput = currentOutput;
        currentOutput = (currentInput == renderTextureTemp_.get()) ? renderTexture_.get() : renderTextureTemp_.get();
    }

    // もし最終結果が `renderTexture_` に戻ってしまっていた場合、
    // `renderTextureTemp_` にコピーして、常に `renderTextureTemp_` が最終結果のSRVになるように確定させます。
    if (currentInput == renderTexture_.get()) {
        renderTextureTemp_->PreDraw(commandList, dsvHandle);
        passes_[kPassIndexCopy]->Draw(commandList, renderTexture_->GetSrvGpuHandle());
        renderTextureTemp_->PostDraw(commandList);
    }
}

void PostProcess::CopyToSwapChain(D3D12_CPU_DESCRIPTOR_HANDLE targetRtv) {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);

    ID3D12GraphicsCommandList* commandList = engine->GetDxCommon()->GetCommandList();
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    D3D12_GPU_DESCRIPTOR_HANDLE finalSrv = GetFinalSrvGpuHandle();

    // 指定されたレンダーターゲット（スワップチェーン等）にコピー描画する
    commandList->OMSetRenderTargets(1, &targetRtv, FALSE, nullptr);

    // ウィンドウ全体のクライアント矩形サイズを取得
    HWND hwnd = engine->GetWindow()->GetHWND();
    RECT clientRect{};
    GetClientRect(hwnd, &clientRect);

    float windowWidth = static_cast<float>(clientRect.right - clientRect.left);
    float windowHeight = static_cast<float>(clientRect.bottom - clientRect.top);
    if (windowWidth <= 0.0f || windowHeight <= 0.0f) return;

    // 余白（レターボックス）を黒色でクリア
    const float kBlackClearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    commandList->ClearRenderTargetView(targetRtv, kBlackClearColor, 0, nullptr);

    // 16:9 アスペクト比を維持した中央描画矩形（Aspect Fit）を計算
    constexpr float kGameAspectWidth = 16.0f;
    constexpr float kGameAspectHeight = 9.0f;
    constexpr float kGameAspectRatio = kGameAspectWidth / kGameAspectHeight;

    float drawWidth = windowWidth;
    float drawHeight = windowWidth / kGameAspectRatio;

    if (drawHeight > windowHeight) {
        drawHeight = windowHeight;
        drawWidth = windowHeight * kGameAspectRatio;
    }

    float offsetX = (windowWidth - drawWidth) * 0.5f;
    float offsetY = (windowHeight - drawHeight) * 0.5f;

    D3D12_VIEWPORT vp{};
    vp.Width = drawWidth;
    vp.Height = drawHeight;
    vp.TopLeftX = offsetX;
    vp.TopLeftY = offsetY;
    vp.MinDepth = kViewportMinDepth;
    vp.MaxDepth = kViewportMaxDepth;

    D3D12_RECT sr{};
    sr.left = static_cast<LONG>(offsetX);
    sr.right = static_cast<LONG>(offsetX + drawWidth);
    sr.top = static_cast<LONG>(offsetY);
    sr.bottom = static_cast<LONG>(offsetY + drawHeight);

    commandList->RSSetViewports(1, &vp);
    commandList->RSSetScissorRects(1, &sr);

    passes_[kPassIndexCopy]->Draw(commandList, finalSrv);
}

void PostProcess::CopyToSwapChain() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);

    // スワップチェーンの現在のバックバッファRTVを取得して描画
    UINT backBufferIndex = engine->GetDxCommon()->GetBackBufferIndex();
    D3D12_CPU_DESCRIPTOR_HANDLE swapchainRtv = engine->GetDxCommon()->GetRtvHandle(backBufferIndex);
    CopyToSwapChain(swapchainRtv);
}

void PostProcess::Draw(D3D12_CPU_DESCRIPTOR_HANDLE targetRtv) {
    // エフェクトをすべて処理し、レンダーテクスチャに確定させる
    ProcessEffects();

    // 確定したテクスチャを指定レンダーターゲットにコピー描画する
    CopyToSwapChain(targetRtv);
}

void PostProcess::Draw() {
    Zuizui* engine = EngineResource::GetEngine();
    assert(engine != nullptr);

    // スワップチェーンの現在のバックバッファRTVを取得して描画
    UINT backBufferIndex = engine->GetDxCommon()->GetBackBufferIndex();
    D3D12_CPU_DESCRIPTOR_HANDLE swapchainRtv = engine->GetDxCommon()->GetRtvHandle(backBufferIndex);
    Draw(swapchainRtv);
}

void PostProcess::SetClearColorMode(PostClearColorMode mode) {
    if (clearColorMode_ == mode) return;

    Vector4 oldColor = kClearColorBlue;
    switch (clearColorMode_) {
        case PostClearColorMode::Blue:  oldColor = kClearColorBlue; break;
        case PostClearColorMode::Red:   oldColor = kClearColorRed; break;
        case PostClearColorMode::Black: oldColor = kClearColorBlack; break;
    }

    Vector4 newColor = kClearColorBlue;
    switch (mode) {
        case PostClearColorMode::Blue:  newColor = kClearColorBlue; break;
        case PostClearColorMode::Red:   newColor = kClearColorRed; break;
        case PostClearColorMode::Black: newColor = kClearColorBlack; break;
    }

    clearColorMode_ = mode;

    const wchar_t* modeStr = L"Blue (Default)";
    if (mode == PostClearColorMode::Red) {
        modeStr = L"Red (Debug)";
    } else if (mode == PostClearColorMode::Black) {
        modeStr = L"Black (Debug)";
    }
    Log::Write(std::format(L" ├─ 【クリアカラー変更】 背景のクリアカラーモードを「{}」に変更しました。", modeStr));

    if (oldColor.x != newColor.x || oldColor.y != newColor.y || oldColor.z != newColor.z) {
        // 同一 RTV / SRV ディスクリプタスロットを上書きするため、前フレームの GPU 実行完了を待機する
        if (Zuizui* engine = EngineResource::GetEngine()) {
            if (DxCommon* dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
        renderTexture_->Recreate(newColor);
        renderTextureTemp_->Recreate(newColor); // 中間テクスチャも再生成して色を一致させる
    }
}

void PostProcess::ImGuiControl() {
#ifdef _USEIMGUI
    if (!showWindow_) {
        return;
    }

    if (ImGui::Begin("ポストエフェクト###PostEffect", &showWindow_)) {
        if (ImGui::TreeNode("エフェクト選択###Select")) {
            auto drawToggle = [](const char* label, bool current, auto setter) {
                if (ImGui::Checkbox(label, &current)) {
                    setter(current);
                }
            };

            drawToggle("ボックスフィルター (BoxFilter)", IsBoxFilterActive(), [this](bool v) { SetBoxFilterActive(v); });
            drawToggle("グレースケール (Grayscale)", IsGrayscaleActive(), [this](bool v) { SetGrayscaleActive(v); });
            drawToggle("セピア (Sepia)", IsSepiaActive(), [this](bool v) { SetSepiaActive(v); });
            drawToggle("遠景ぼかし＆霧 (DepthFogBlur)", IsDepthFogBlurActive(), [this](bool v) { SetDepthFogBlurActive(v); });
            drawToggle("ビネット (Vignette)", IsVignetteActive(), [this](bool v) { SetVignetteActive(v); });
            drawToggle("ガウスぼかし (GaussianFilter)", IsGaussianBlurActive(), [this](bool v) { SetGaussianBlurActive(v); });
            drawToggle("水中エフェクト (Underwater)", IsUnderwaterActive(), [this](bool v) { SetUnderwaterActive(v); });
            drawToggle("深度輪郭線 (DepthOutline)", IsDepthOutlineActive(), [this](bool v) { SetDepthOutlineActive(v); });
            drawToggle("放射ブラー (RadialBlur)", IsRadialBlurActive(), [this](bool v) { SetRadialBlurActive(v); });
            drawToggle("ディゾルブ (Dissolve)", IsDissolveActive(), [this](bool v) { SetDissolveActive(v); });
            drawToggle("TVノイズ (TV Noise)", IsTVNoiseActive(), [this](bool v) { SetTVNoiseActive(v); });

            ImGui::Separator();
            ImGui::Text("背景クリアカラー:");
            int colorVal = static_cast<int>(GetClearColorMode());
            if (ImGui::RadioButton("青色 (デフォルト)", &colorVal, static_cast<int>(PostClearColorMode::Blue))) {
                SetClearColorMode(PostClearColorMode::Blue);
            }
            if (ImGui::RadioButton("赤色 (デバッグ)", &colorVal, static_cast<int>(PostClearColorMode::Red))) {
                SetClearColorMode(PostClearColorMode::Red);
            }
            if (ImGui::RadioButton("黒色 (デバッグ)", &colorVal, static_cast<int>(PostClearColorMode::Black))) {
                SetClearColorMode(PostClearColorMode::Black);
            }

            ImGui::TreePop();
        }

        // GaussianFilter の個別パラメータ調整コントロール
        if (IsGaussianBlurActive()) {
            if (ImGui::TreeNode("GaussianFilter")) {
                int32_t radius = GetGaussianBlurKernelRadius();
                float sigma = GetGaussianBlurSigma();
                bool isChanged = false;

                // k (半径): 1 = 3x3, 2 = 5x5, ... 20 = 41x41
                if (ImGui::SliderInt("k", &radius, kGaussianRadiusMin, kGaussianRadiusMax)) {
                    isChanged = true;
                }

                // Sigma: 0.1 から 50.0
                if (ImGui::DragFloat("Sigma", &sigma, kGaussianSigmaDragSpeed, kGaussianSigmaMin, kGaussianSigmaMax, "%.3f")) {
                    isChanged = true;
                }

                if (isChanged) {
                    SetGaussianBlurParams(radius, sigma);
                }

                ImGui::TreePop();
            }
        }

        // 各アクティブなパスの固有パラメータのImGuiコントロールを順次呼び出す
        for (auto& pass : passes_) {
            if (pass->IsActive()) {
                pass->ImGuiControl();
            }
        }
    }

    ImGui::End();
#endif
}

// ==========================================
// 各個別パスのアクティブ状態制御アクセサ
// ==========================================

void PostProcess::SetPassActive(size_t index, bool active, const wchar_t* label) {
    if (passes_.size() > index && passes_[index]->IsActive() != active) {
        passes_[index]->SetActive(active);
        Log::Write(std::format(L" ├─ 【ポストエフェクト切替】 {} を {} にしました。", label, active ? L"有効" : L"無効"));
    }
}

bool PostProcess::IsPassActive(size_t index) const {
    return (passes_.size() > index) ? passes_[index]->IsActive() : false;
}

void PostProcess::SetGrayscaleActive(bool active) {
    SetPassActive(kPassIndexGrayscale, active, L"グレースケール");
}

bool PostProcess::IsGrayscaleActive() const {
    return IsPassActive(kPassIndexGrayscale);
}

void PostProcess::SetSepiaActive(bool active) {
    SetPassActive(kPassIndexSepia, active, L"セピア");
}

bool PostProcess::IsSepiaActive() const {
    return IsPassActive(kPassIndexSepia);
}

void PostProcess::SetDepthFogBlurActive(bool active) {
    SetPassActive(kPassIndexDepthFogBlur, active, L"遠景ぼかし＆暗闇霧");
}

bool PostProcess::IsDepthFogBlurActive() const {
    return IsPassActive(kPassIndexDepthFogBlur);
}

void PostProcess::SetDepthFogBlurParams(
    const Vector3& fogColor,
    float fogDensity,
    float fogStart,
    float fogEnd,
    float blurStart,
    float blurEnd,
    float maxBlurRadiusPx,
    float strength) {
    if (auto* depthFogBlur = GetPassAs<DepthFogBlurPass>(kPassIndexDepthFogBlur)) {
        depthFogBlur->SetFogColor(fogColor);
        depthFogBlur->SetFogDensity(fogDensity);
        depthFogBlur->SetFogRange(fogStart, fogEnd);
        depthFogBlur->SetBlurRange(blurStart, blurEnd, maxBlurRadiusPx);
        depthFogBlur->SetStrength(strength);
    }
}

void PostProcess::SetVignetteActive(bool active) {
    SetPassActive(kPassIndexVignette, active, L"ビネット");
}

bool PostProcess::IsVignetteActive() const {
    return IsPassActive(kPassIndexVignette);
}

void PostProcess::SetBoxFilterActive(bool active) {
    SetPassActive(kPassIndexBoxFilter, active, L"ボックスフィルタ（ぼかし）");
}

bool PostProcess::IsBoxFilterActive() const {
    return IsPassActive(kPassIndexBoxFilter);
}

void PostProcess::ClearEffects() {
    bool hasActive = false;
    for (auto& pass : passes_) {
        if (pass && pass->IsActive()) {
            pass->SetActive(false);
            hasActive = true;
        }
    }
    if (hasActive) {
        Log::Write(L" ├─ 【ポストエフェクトクリア】 すべてのポストエフェクトを無効化しました。");
    }
}

// ==========================================
// 各パスのパラメータアクセサ転送
// ==========================================

void PostProcess::SetVignetteScale(float scale) {
    if (auto* vignette = GetPassAs<VignettePass>(kPassIndexVignette)) {
        vignette->SetScale(scale);
    }
}

float PostProcess::GetVignetteScale() const {
    auto* vignette = GetPassAs<VignettePass>(kPassIndexVignette);
    return vignette ? vignette->GetScale() : 0.0f;
}

void PostProcess::SetVignetteExponent(float exponent) {
    if (auto* vignette = GetPassAs<VignettePass>(kPassIndexVignette)) {
        vignette->SetExponent(exponent);
    }
}

float PostProcess::GetVignetteExponent() const {
    auto* vignette = GetPassAs<VignettePass>(kPassIndexVignette);
    return vignette ? vignette->GetExponent() : 0.0f;
}

void PostProcess::SetBoxFilterKernelRadius(int32_t radius) {
    if (auto* boxFilter = GetPassAs<BoxFilterPass>(kPassIndexBoxFilter)) {
        boxFilter->SetKernelRadius(radius);
    }
}

int32_t PostProcess::GetBoxFilterKernelRadius() const {
    auto* boxFilter = GetPassAs<BoxFilterPass>(kPassIndexBoxFilter);
    return boxFilter ? boxFilter->GetKernelRadius() : kDefaultKernelRadius;
}

void PostProcess::SetGaussianBlurActive(bool active) {
    if (passes_.size() > kPassIndexGaussianBlurY) {
        if (passes_[kPassIndexGaussianBlurX]->IsActive() != active) {
            passes_[kPassIndexGaussianBlurX]->SetActive(active);
            passes_[kPassIndexGaussianBlurY]->SetActive(active);
            Log::Write(std::format(
                L" ├─ 【ポストエフェクト切替】 ガウシアンフィルタ（ぼかし） を {} にしました。",
                active ? L"有効" : L"無効"));
        }
    }
}

bool PostProcess::IsGaussianBlurActive() const {
    return IsPassActive(kPassIndexGaussianBlurX);
}

void PostProcess::SetGaussianBlurParams(int32_t radius, float sigma) {
    auto* blurX = GetPassAs<GaussianBlurXPass>(kPassIndexGaussianBlurX);
    auto* blurY = GetPassAs<GaussianBlurYPass>(kPassIndexGaussianBlurY);
    if (blurX && blurY) {
        blurX->SetParams(radius, sigma);
        blurY->SetParams(radius, sigma);
    }
}

int32_t PostProcess::GetGaussianBlurKernelRadius() const {
    auto* blurX = GetPassAs<GaussianBlurXPass>(kPassIndexGaussianBlurX);
    return blurX ? blurX->GetKernelRadius() : kDefaultKernelRadius;
}

float PostProcess::GetGaussianBlurSigma() const {
    auto* blurX = GetPassAs<GaussianBlurXPass>(kPassIndexGaussianBlurX);
    return blurX ? blurX->GetSigma() : kDefaultGaussianSigma;
}

void PostProcess::Resize(uint32_t width, uint32_t height) {
    // 同一 RTV / SRV ディスクリプタスロットを再作成するため、事前に GPU 完了を保証する
    if (Zuizui* engine = EngineResource::GetEngine()) {
        if (DxCommon* dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }
    if (renderTexture_) {
        renderTexture_->Resize(width, height);
    }
    if (renderTextureTemp_) {
        renderTextureTemp_->Resize(width, height);
    }
}

void PostProcess::SetUnderwaterActive(bool active) {
    SetPassActive(kPassIndexUnderwater, active, L"水中エフェクト");
}

bool PostProcess::IsUnderwaterActive() const {
    return IsPassActive(kPassIndexUnderwater);
}

void PostProcess::SetDepthOutlineActive(bool active) {
    SetPassActive(kPassIndexDepthOutline, active, L"深度アウトライン");
}

bool PostProcess::IsDepthOutlineActive() const {
    return IsPassActive(kPassIndexDepthOutline);
}

void PostProcess::SetDepthOutlineParams(float width, float threshold, float scale, const Vector3& color) {
    if (auto* depthOutline = GetPassAs<DepthOutlinePass>(kPassIndexDepthOutline)) {
        depthOutline->SetEdgeWidth(width);
        depthOutline->SetThreshold(threshold);
        depthOutline->SetScale(scale);
        depthOutline->SetEdgeColor(color);
    }
}

float PostProcess::GetDepthOutlineEdgeWidth() const {
    auto* depthOutline = GetPassAs<DepthOutlinePass>(kPassIndexDepthOutline);
    return depthOutline ? depthOutline->GetEdgeWidth() : kDefaultDepthOutlineEdgeWidth;
}

float PostProcess::GetDepthOutlineThreshold() const {
    auto* depthOutline = GetPassAs<DepthOutlinePass>(kPassIndexDepthOutline);
    return depthOutline ? depthOutline->GetThreshold() : kDefaultDepthOutlineThreshold;
}

float PostProcess::GetDepthOutlineScale() const {
    auto* depthOutline = GetPassAs<DepthOutlinePass>(kPassIndexDepthOutline);
    return depthOutline ? depthOutline->GetScale() : kDefaultDepthOutlineScale;
}

Vector3 PostProcess::GetDepthOutlineEdgeColor() const {
    auto* depthOutline = GetPassAs<DepthOutlinePass>(kPassIndexDepthOutline);
    return depthOutline ? depthOutline->GetEdgeColor() : Vector3{ 0.0f, 0.0f, 0.0f };
}

void PostProcess::SetRadialBlurActive(bool active) {
    SetPassActive(kPassIndexRadialBlur, active, L"ラジアルブラー");
}

bool PostProcess::IsRadialBlurActive() const {
    return IsPassActive(kPassIndexRadialBlur);
}

void PostProcess::SetRadialBlurParams(const Vector2& center, float blurWidth) {
    if (auto* radialBlur = GetPassAs<RadialBlurPass>(kPassIndexRadialBlur)) {
        radialBlur->SetParams(center, blurWidth);
    }
}

Vector2 PostProcess::GetRadialBlurCenter() const {
    auto* radialBlur = GetPassAs<RadialBlurPass>(kPassIndexRadialBlur);
    return radialBlur ? radialBlur->GetCenter() : kDefaultRadialBlurCenter;
}

float PostProcess::GetRadialBlurWidth() const {
    auto* radialBlur = GetPassAs<RadialBlurPass>(kPassIndexRadialBlur);
    return radialBlur ? radialBlur->GetBlurWidth() : 0.0f;
}

void PostProcess::SetDissolveActive(bool active) {
    SetPassActive(kPassIndexDissolve, active, L"ディゾルブ");
}

bool PostProcess::IsDissolveActive() const {
    return IsPassActive(kPassIndexDissolve);
}

void PostProcess::SetDissolveParams(float threshold, float edgeWidth, const Vector3& edgeColor) {
    if (auto* dissolve = GetPassAs<DissolvePass>(kPassIndexDissolve)) {
        dissolve->SetThreshold(threshold);
        dissolve->SetEdgeWidth(edgeWidth);
        dissolve->SetEdgeColor(edgeColor);
    }
}

float PostProcess::GetDissolveThreshold() const {
    auto* dissolve = GetPassAs<DissolvePass>(kPassIndexDissolve);
    return dissolve ? dissolve->GetThreshold() : 0.0f;
}

float PostProcess::GetDissolveEdgeWidth() const {
    auto* dissolve = GetPassAs<DissolvePass>(kPassIndexDissolve);
    return dissolve ? dissolve->GetEdgeWidth() : 0.0f;
}

Vector3 PostProcess::GetDissolveEdgeColor() const {
    auto* dissolve = GetPassAs<DissolvePass>(kPassIndexDissolve);
    return dissolve ? dissolve->GetEdgeColor() : kDefaultDissolveEdgeColor;
}

void PostProcess::SetDissolveActiveNoiseIndex(int32_t index) {
    if (auto* dissolve = GetPassAs<DissolvePass>(kPassIndexDissolve)) {
        dissolve->SetActiveNoiseIndex(index);
    }
}

int32_t PostProcess::GetDissolveActiveNoiseIndex() const {
    auto* dissolve = GetPassAs<DissolvePass>(kPassIndexDissolve);
    return dissolve ? dissolve->GetActiveNoiseIndex() : 0;
}

void PostProcess::SetTVNoiseActive(bool active) {
    SetPassActive(kPassIndexTVNoise, active, L"TVノイズ");
}

bool PostProcess::IsTVNoiseActive() const {
    return IsPassActive(kPassIndexTVNoise);
}

void PostProcess::SetTVNoiseStrength(float strength) {
    if (auto* tvNoise = GetPassAs<TVNoisePass>(kPassIndexTVNoise)) {
        tvNoise->SetNoiseStrength(strength);
    }
}

float PostProcess::GetTVNoiseStrength() const {
    auto* tvNoise = GetPassAs<TVNoisePass>(kPassIndexTVNoise);
    return tvNoise ? tvNoise->GetNoiseStrength() : kDefaultTVNoiseStrength;
}
