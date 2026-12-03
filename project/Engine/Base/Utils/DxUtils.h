#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <cstdint>
#include "Engine/Math/MathStructs.h"

/// <summary>
/// DirectX 12 リソース生成およびディスクリプタハンドル算出の共通ユーティリティ群
/// </summary>
namespace DxUtils {
    /// <summary>
    /// Upload ヒープ上に指定バイト数の汎用バッファリソースを作成します。
    /// </summary>
    [[nodiscard]]
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(ID3D12Device* device, size_t sizeInBytes);

    /// <summary>
    /// 指定タイプ・個数の D3D12 ディスクリプタヒープを作成します。
    /// </summary>
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
        ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

    /// <summary>
    /// 指定解像度の DepthStencil テクスチャリソースを作成します。
    /// </summary>
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(ID3D12Device* device, int32_t width, int32_t height);

    /// <summary>
    /// オフスクリーン描画用の RenderTexture リソースを作成します。
    /// </summary>
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateRenderTextureResource(
        ID3D12Device* device,
        uint32_t width,
        uint32_t height,
        DXGI_FORMAT format,
        const Vector4& clearColor);

    /// <summary>
    /// ディスクリプタヒープ先頭から指定インデックスの CPU ディスクリプタハンドルを取得します。
    /// </summary>
    D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap, uint32_t descriptorSize, uint32_t index);

    /// <summary>
    /// ディスクリプタヒープ先頭から指定インデックスの GPU ディスクリプタハンドルを取得します。
    /// </summary>
    D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(ID3D12DescriptorHeap* descriptorHeap, uint32_t descriptorSize, uint32_t index);

    /// <summary>
    /// Compute Shader 等で使用する UAV 対応の Default ヒープバッファリソースを作成します。
    /// </summary>
    [[nodiscard]]
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateUAVBufferResource(
        ID3D12Device* device,
        size_t sizeInBytes,
        D3D12_RESOURCE_STATES initialState = D3D12_RESOURCE_STATE_COMMON);

    /// <summary>
    /// 構造化バッファ（StructuredBuffer）に対する UAV を指定ハンドルへ作成します。
    /// </summary>
    void CreateBufferUAV(
        ID3D12Device* device,
        ID3D12Resource* resource,
        uint32_t numElements,
        uint32_t structureByteStride,
        D3D12_CPU_DESCRIPTOR_HANDLE destHandle);
}
