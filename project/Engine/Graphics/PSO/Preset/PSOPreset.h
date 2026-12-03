#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>

// Builder群のインクルード
#include "Engine/Graphics/PSO/RootSignature/RootSignatureBuilder.h"
#include "Engine/Graphics/PSO/InputLayout/InputLayoutBuilder.h"
#include "Engine/Graphics/PSO/BlendState/BlendStateBuilder.h"
#include "Engine/Graphics/PSO/RasterizerState/RasterizerStateBuilder.h"
#include "Engine/Graphics/PSO/DepthStencilState/DepthStencilStateBuilder.h"
#include "Engine/Graphics/PSO/Shader/ShaderProgram.h"

/// <summary>
/// 各種描画パス（3D / 2D / Skinning / Particle / Skybox / Skydome / Line 等）向けの PSO 構成プリセット定義クラス
/// </summary>
class PSOPreset {
public:
    /// <summary>不透明 3D オブジェクト描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateObject3DPreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>半透明（アルファブレンド・深度書込無効）3D オブジェクト描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateObject3DAlphaPreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>ワイヤーフレーム表示用 3D PSO プリセットを生成します。</summary>
    static PSOPreset CreateObject3DWireframePreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>3D ライン（線分リスト）描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateObject3DLinePreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>GPU スキニング対応 3D モデル描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateObject3DSkinningPreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>インスタンシング CPU パーティクル描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateParticlePreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>キューブマップ Skybox 描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateSkyboxPreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>天球モデル Skydome 描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateSkydomePreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    /// <summary>2D スプライト・UI 描画用 PSO プリセットを生成します。</summary>
    static PSOPreset CreateObject2DPreset(
        ID3D12Device* device,
        IDxcUtils* dxcUtils,
        IDxcCompiler3* dxcCompiler,
        IDxcIncludeHandler* includeHandler);

    // メンバ変数
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature;

    // パイプラインステートの設定構造体
    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc{};
    D3D12_BLEND_DESC blendDesc{};
    D3D12_RASTERIZER_DESC rasterizerDesc{};
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
    D3D12_PRIMITIVE_TOPOLOGY_TYPE primitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

    // シェーダークラス
    ShaderProgram shaderProgram;

    // InputLayout再構築のためにBuilderを持っておく必要がある
    InputLayoutBuilder ilBuilder_;
};
