#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <vector>

/// <summary>
/// DirectX 12 のルートシグネチャ（CBV / SRV / UAV / 静的サンプラー構成）を構築するビルダークラス
/// </summary>
class RootSignatureBuilder {
public:
    RootSignatureBuilder();

    /// <summary>ルート CBV パラメータ（SetGraphicsRootConstantBufferView 用）を追加します。</summary>
    void AddCBV(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL);

    /// <summary>SRV を参照する Descriptor Table ルートパラメータを追加します。</summary>
    void AddSRV(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL);

    /// <summary>Compute Shader 等で使用する UAV（Unordered Access View）Descriptor Table ルートパラメータを追加します。</summary>
    void AddUAV(UINT shaderRegister, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL);

    /// <summary>静的サンプラー（Static Sampler）を追加します。</summary>
    void AddSampler(const D3D12_SAMPLER_DESC& samplerDesc, UINT shaderRegister = 0);

    /// <summary>登録したパラメータ構成から ID3D12RootSignature を生成します。</summary>
    Microsoft::WRL::ComPtr<ID3D12RootSignature> Build(
        ID3D12Device* device,
        D3D12_ROOT_SIGNATURE_FLAGS flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

private:
    std::vector<D3D12_ROOT_PARAMETER> rootParams_;
    std::vector<D3D12_STATIC_SAMPLER_DESC> samplers_;

    // メモリ保持用
    std::vector<D3D12_ROOT_DESCRIPTOR> descriptors_;

    // ★追加: Descriptor Table を使うために範囲指定データを保持する必要がある
    std::vector<D3D12_DESCRIPTOR_RANGE> ranges_;
};
