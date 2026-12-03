#pragma once
#include <d3d12.h>

/// <summary>
/// ラスタライザの背面カリングモード
/// </summary>
enum class CullMode {
    None,
    Front,
    Back
};

/// <summary>
/// DirectX 12 のラスタライザ設定（D3D12_RASTERIZER_DESC）を構築するビルダークラス
/// </summary>
class RasterizerStateBuilder {
public:
    RasterizerStateBuilder();
    ~RasterizerStateBuilder() = default;

    /// <summary>ワイヤーフレーム描画モードの有効・無効を設定します。</summary>
    void SetWireframe(bool enabled);
    /// <summary>ポリゴンのカリングモードを設定します。</summary>
    void SetCullMode(CullMode mode);
    /// <summary>深度バイアス値を設定します。</summary>
    void SetDepthBias(int bias);

    /// <summary>構築した D3D12_RASTERIZER_DESC を取得します。</summary>
    const D3D12_RASTERIZER_DESC& Build();

private:
    D3D12_RASTERIZER_DESC desc_;
};
