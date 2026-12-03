#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "DirectXTex.h"

/// <summary>
/// 単一のDirectX 12テクスチャリソース・ミップマップ転送・SRVハンドルを管理するクラス
/// </summary>
class Texture {
public:
    Texture();
    ~Texture();

    /// <summary>画像ファイルを読み込み、GPUテクスチャおよびSRVを初期化します（filePath が空なら白テクスチャを使用）。</summary>
    void Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* commandList,
        ID3D12DescriptorHeap* srvHeap, uint32_t descriptorIndex,
        const std::string& filePath);

    /// <summary>更新処理を実行します（将来の動的テクスチャ対応用）。</summary>
    void Update();

    /// <summary>保持しているGPUリソースを明示的に解放します。</summary>
    void Release();

    /// <summary>シェーダバインド用のSRV GPUディスクリプタハンドルを取得します。</summary>
    D3D12_GPU_DESCRIPTOR_HANDLE GetGpuHandle() const;

private:
    DirectX::ScratchImage LoadTextureFile(const std::string& filePath);

    [[nodiscard]]
    static Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(
        ID3D12Device* device, const DirectX::TexMetadata& metadata);

    [[nodiscard]]
    Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(
        ID3D12Resource* texture, const DirectX::ScratchImage& mipImages, ID3D12Device* device, ID3D12GraphicsCommandList* commandList);

    Microsoft::WRL::ComPtr<ID3D12Resource> textureResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource_;
    DirectX::TexMetadata metadata_;

    D3D12_CPU_DESCRIPTOR_HANDLE textureSrvHandleCPU_{};
    D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU_{};

    std::string filePath_;
};
