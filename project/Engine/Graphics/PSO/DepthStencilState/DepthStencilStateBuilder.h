#pragma once
#include <d3d12.h>

/// <summary>
/// DirectX 12 の深度・ステンシル設定（D3D12_DEPTH_STENCIL_DESC）を構築するビルダークラス
/// </summary>
class DepthStencilStateBuilder {
public:
    DepthStencilStateBuilder();

    /// <summary>深度テストの有効・無効を設定します。</summary>
    void SetDepthEnable(bool enable);
    /// <summary>深度バッファへの書き込みマスクを設定します。</summary>
    void SetDepthWriteMask(D3D12_DEPTH_WRITE_MASK mask);
    /// <summary>深度比較関数を設定します。</summary>
    void SetDepthFunc(D3D12_COMPARISON_FUNC func);

    /// <summary>ステンシルテストの有効・無効を設定します。</summary>
    void SetStencilEnable(bool enable);
    /// <summary>ステンシル読み込みマスクを設定します。</summary>
    void SetStencilReadMask(UINT8 mask);
    /// <summary>ステンシル書き込みマスクを設定します。</summary>
    void SetStencilWriteMask(UINT8 mask);

    /// <summary>構築した D3D12_DEPTH_STENCIL_DESC を取得します。</summary>
    const D3D12_DEPTH_STENCIL_DESC& GetDesc() const { return desc_; }

private:
    D3D12_DEPTH_STENCIL_DESC desc_;
};
