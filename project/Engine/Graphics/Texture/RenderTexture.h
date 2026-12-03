#pragma once
#include <cstdint>
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "Engine/Math/MathStructs.h"

/// <summary>
/// オフスクリーン描画先およびシェーダ入力テクスチャとして機能するレンダーテクスチャ管理クラス
/// </summary>
class RenderTexture {
public:
    RenderTexture() = default;
    ~RenderTexture() = default;

    /// <summary>レンダーテクスチャリソースおよび RTV / SRV を初期化します。</summary>
    void Initialize(
        ID3D12Device* device,
        uint32_t width,
        uint32_t height,
        DXGI_FORMAT format,
        const Vector4& clearColor,
        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle,
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU,
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU,
        const std::wstring& name);

    /// <summary>描画前処理を実行します（RENDER_TARGET へ遷移し、RTV/DSV 設定とクリアを実行）。</summary>
    void PreDraw(ID3D12GraphicsCommandList* commandList, D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle, bool clearDepth = true);

    /// <summary>クリアを行わずに RENDER_TARGET へ遷移・設定し、2D スプライト等のオーバーレイ描画を可能にします。</summary>
    void PreDrawWithoutClear(ID3D12GraphicsCommandList* commandList);

    /// <summary>描画後処理を実行します（PIXEL_SHADER_RESOURCE へ遷移してシェーダから参照可能にする）。</summary>
    void PostDraw(ID3D12GraphicsCommandList* commandList);

    /// <summary>指定された新しいクリアカラーでレンダーテクスチャリソースを再作成します。</summary>
    void Recreate(const Vector4& newClearColor);
    /// <summary>指定サイズでレンダーテクスチャリソースを再作成します。</summary>
    void Resize(uint32_t width, uint32_t height);

    /// <summary>内部の ID3D12Resource ポインタを取得します。</summary>
    ID3D12Resource* GetResource() const { return resource_.Get(); }
    /// <summary>SRV の GPU ディスクリプタハンドルを取得します。</summary>
    D3D12_GPU_DESCRIPTOR_HANDLE GetSrvGpuHandle() const { return srvHandleGPU_; }
    /// <summary>RTV の CPU ディスクリプタハンドルを取得します。</summary>
    D3D12_CPU_DESCRIPTOR_HANDLE GetRtvCpuHandle() const { return rtvHandleCPU_; }

private:
    ID3D12Device* device_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandleCPU_{};
    D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU_{};
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_{};

    uint32_t width_ = 0;
    uint32_t height_ = 0;
    DXGI_FORMAT format_ = DXGI_FORMAT_UNKNOWN;
    Vector4 clearColor_{ 0.0f, 0.0f, 0.0f, 1.0f };
    std::wstring name_;

    D3D12_RESOURCE_STATES currentState_ = D3D12_RESOURCE_STATE_RENDER_TARGET;
};
