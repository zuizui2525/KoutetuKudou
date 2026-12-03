#pragma once
#include <cstdint>
#include <cassert>
#include <chrono>

#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <dxcapi.h>

#include "imgui_impl_dx12.h"

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "dxcompiler.lib")

/// <summary>
/// DirectX 12 のデバイス・コマンドリスト・スワップチェーン・ディスクリプタヒープ・フェンス・DXC・FPS制御を統括する基盤クラス
/// </summary>
class DxCommon {
public:
    ~DxCommon();

    /// <summary>
    /// DirectX 12 デバイス、スワップチェーン、RTV/DSV/SRV ヒープ、フェンス、DXC コンパイラを初期化します。
    /// </summary>
    void Initialize(HWND hwnd, int32_t width, int32_t height);

    /// <summary>
    /// フレーム開始時のコマンドアロケータ／コマンドリストのリセットを行います。
    /// </summary>
    void BeginFrame();

    /// <summary>
    /// 描画コマンドを実行し、Present・GPU フェンス同期・遅延解放 Flush を行います。
    /// </summary>
    void EndFrame();

    /// <summary>
    /// バックバッファへの描画準備（バリア遷移・RTV/DSV 設定・画面クリア）を実行します。
    /// </summary>
    void PreDraw();

    /// <summary>
    /// バックバッファへ ImGui の描画コマンドを発行します。
    /// </summary>
    void DrawImGui();

    /// <summary>
    /// フレーム時間計測を開始し、前フレームからの経過時間（deltaTime_）を更新します。
    /// </summary>
    void FrameStart();

    /// <summary>
    /// 指定した目標 FPS に合わせてフレーム終端のスリープ待機を行います。
    /// </summary>
    void FrameEnd(int targetFps);

    /// <summary>
    /// スワップチェーンおよび深度バッファを指定解像度へ安全にリサイズします。
    /// </summary>
    void ResizeSwapChain(int32_t width, int32_t height);

    /// <summary>
    /// 投入済みのすべての GPU コマンドが完了するまで CPU 側で待機します。
    /// </summary>
    void FlushGPU();

public:
    /// <summary>D3D12 デバイスを取得します。</summary>
    ID3D12Device* GetDevice() const { return device_.Get(); }

    /// <summary>D3D12 コマンドキューを取得します。</summary>
    ID3D12CommandQueue* GetCommandQueue() const { return commandQueue_.Get(); }

    /// <summary>現在のバックバッファ用コマンドアロケータを取得します。</summary>
    ID3D12CommandAllocator* GetCommandAllocator() const { return commandAllocators_[backBufferIndex_].Get(); }

    /// <summary>D3D12 グラフィックスコマンドリストを取得します。</summary>
    ID3D12GraphicsCommandList* GetCommandList() const { return commandList_.Get(); }

    /// <summary>DXGI スワップチェーンを取得します。</summary>
    IDXGISwapChain4* GetSwapChain() const { return swapChain_.Get(); }

    /// <summary>RTV ディスクリプタヒープを取得します。</summary>
    ID3D12DescriptorHeap* GetRtvHeap() const { return rtvDescriptorHeap_.Get(); }

    /// <summary>SRV/CBV/UAV ディスクリプタヒープを取得します。</summary>
    ID3D12DescriptorHeap* GetSrvHeap() const { return srvDescriptorHeap_.Get(); }

    /// <summary>DSV ディスクリプタヒープを取得します。</summary>
    ID3D12DescriptorHeap* GetDsvHeap() const { return dsvDescriptorHeap_.Get(); }

    /// <summary>指定インデックスの RTV CPU ディスクリプタハンドルを取得します。</summary>
    D3D12_CPU_DESCRIPTOR_HANDLE GetRtvHandle(UINT index) const { return rtvHandles_[index]; }

    /// <summary>指定インデックスのスワップチェーンバックバッファリソースを取得します。</summary>
    ID3D12Resource* GetSwapChainResource(UINT index) const { return swapChainResources_[index].Get(); }

    /// <summary>深度ステンシルバッファリソースを取得します。</summary>
    ID3D12Resource* GetDepthStencilResource() const { return depthStencilResource_.Get(); }

    /// <summary>CPU-GPU 同期用 D3D12 フェンスを取得します。</summary>
    ID3D12Fence* GetFence() const { return fence_.Get(); }

    /// <summary>最新のフェンス値を取得します。</summary>
    uint64_t GetFenceValue() const { return fenceValue_; }

    /// <summary>DXC ユーティリティ（IDxcUtils）を取得します。</summary>
    IDxcUtils* GetDxcUtils() const { return dxcUtils_.Get(); }

    /// <summary>DXC シェーダコンパイラ（IDxcCompiler3）を取得します。</summary>
    IDxcCompiler3* GetDxcCompiler() const { return dxcCompiler_.Get(); }

    /// <summary>DXC インクルードハンドラを取得します。</summary>
    IDxcIncludeHandler* GetIncludeHandler() const { return includeHandler_.Get(); }

    /// <summary>DXGI ファクトリを取得します。</summary>
    IDXGIFactory7* GetFactory() const { return dxgiFactory_.Get(); }

    /// <summary>使用中の DXGI アダプタを取得します。</summary>
    IDXGIAdapter4* GetAdapter() const { return useAdapter_.Get(); }

    /// <summary>現在のバックバッファインデックスを取得します。</summary>
    UINT GetBackBufferIndex() const { return backBufferIndex_; }

    /// <summary>スワップチェーンのバックバッファ枚数を取得します。</summary>
    UINT GetBackBufferCount() const { return backBufferCount_; }

    /// <summary>RTV フォーマット（DXGI_FORMAT）を取得します。</summary>
    DXGI_FORMAT GetRtvFormat() const { return rtvFormat_; }

    /// <summary>前フレームからの経過時間（秒）を取得します。</summary>
    float GetDeltaTime() const { return deltaTime_; }

    /// <summary>現在のビューポート設定を取得します。</summary>
    D3D12_VIEWPORT GetViewport() const { return viewport_; }

    /// <summary>現在のシザー矩形設定を取得します。</summary>
    D3D12_RECT GetScissorRect() const { return scissorRect_; }
private:
    void InitializeViewport(int32_t width, int32_t height);
    void InitializeScissorRect(int32_t width, int32_t height);
    void EnableDebugLayer();
    void CreateAdapter();
    void CreateDevice();
    void CreateCommandObject();
    void CreateSwapChain(HWND hwnd, int32_t width, int32_t height);
    void CreateRenderTargets();
    void CreateDepthStencil(int32_t width, int32_t height);
    void CreateFence();
    void CreateDXC();
private:
    // CreateAdapter();
    Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;
    Microsoft::WRL::ComPtr<IDXGIAdapter4> useAdapter_;
    // CreateDevice();
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<ID3D12InfoQueue> infoQueue_;
    // CreateCommandObject();
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocators_[2];
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
    // CreateSwapChain();
    Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;
    UINT backBufferIndex_;
    UINT backBufferCount_ = 2;
    // CreateRenderTargets();
    static constexpr UINT kMaxRtvCount = 4;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvDescriptorHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[kMaxRtvCount];
    Microsoft::WRL::ComPtr<ID3D12Resource> swapChainResources_[2] = { nullptr };
    DXGI_FORMAT rtvFormat_ = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    // CreateDepthStencil();
    Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;
    // CreateFence();
    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    HANDLE fenceEvent_ = nullptr;
    uint64_t fenceValue_ = 0;
    uint64_t fenceValues_[2] = { 0, 0 };
    bool enableVSync_ = true;
    // CreateDXC();
    Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
    Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
    Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;
    // FPS固定
    std::chrono::steady_clock::time_point frameStartTime_;
    std::chrono::steady_clock::time_point targetTime_;
    bool isFirstFrame_ = true;
    float deltaTime_ = 0.0f;
    // viewport
    D3D12_VIEWPORT viewport_{};
    // scissorRect
    D3D12_RECT scissorRect_{};
    // 同フレーム内リサイズフラグ
    bool isResizedThisFrame_ = false;
};
