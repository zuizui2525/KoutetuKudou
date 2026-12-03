#pragma once
#include <d3d12.h>

/// <summary>
/// 描画時のカラー合成（アルファブレンド）モード
/// </summary>
enum class BlendMode {
    None,       // ブレンドなし
    Normal,     // 通常αブレンド
    Add,        // 加算
    Subtract,   // 減算
    Multiply,   // 乗算
    Screen,     // スクリーン
    Count,      // カウント用
};

/// <summary>
/// DirectX 12 の D3D12_BLEND_DESC を構築するビルダークラス
/// </summary>
class BlendStateBuilder {
public:
    BlendStateBuilder();
    ~BlendStateBuilder() = default;

    /// <summary>指定したブレンドモードの合成設定を反映します。</summary>
    void SetBlendMode(BlendMode mode);
    /// <summary>構築した D3D12_BLEND_DESC を取得します。</summary>
    const D3D12_BLEND_DESC& Build();

private:
    D3D12_BLEND_DESC blendDesc_{};
};
