#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <unordered_map>
#include <string>
#include <dxcapi.h>

#include "Engine/Graphics/PSO/Preset/PSOPreset.h"

/// <summary>
/// エンジン全体で使用するパイプラインステート（PSO）およびルートシグネチャを名前キーで一元管理するクラス
/// </summary>
class PSOManager {
public:
    PSOManager(ID3D12Device* device);
    ~PSOManager() = default;

    /// <summary>標準プリセット群のシェーダーコンパイルとPSO生成を一括初期化します。</summary>
    HRESULT Initialize(
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>指定プリセット名のブレンドモードを変更し、PSOを再生成します。</summary>
    HRESULT UpdateBlendMode(const std::string& name, BlendMode mode);

    /// <summary>指定名に対応する ID3D12PipelineState を取得します。</summary>
    ID3D12PipelineState* GetPSO(const std::string& name) const;
    /// <summary>指定名に対応する ID3D12RootSignature を取得します。</summary>
    ID3D12RootSignature* GetRootSignature(const std::string& name) const;

private:
    // 内部用: プリセットを登録してPSO生成
    void RegisterPreset(const std::string& name, const PSOPreset& preset);

    struct PSOData {
        PSOPreset originalPreset;
        Microsoft::WRL::ComPtr<ID3D12PipelineState> pso;
        Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature;
    };

    ID3D12Device* device_;
    std::unordered_map<std::string, PSOData> psoMap_;
};
