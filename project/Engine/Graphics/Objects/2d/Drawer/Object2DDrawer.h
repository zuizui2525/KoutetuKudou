#pragma once
#include <d3d12.h>
#include <string>
#include <cstdint>

/// <summary>
/// 2Dオブジェクトの描画処理を一括管理する共通描画クラス
/// SpriteObject など 2D オブジェクトの DirectX 12 パイプライン設定・CBV/SRV 設定を集約します。
/// </summary>
class Object2DDrawer {
public:
    /// <summary>Object2DDrawer のシングルトンインスタンスを取得します。</summary>
    static Object2DDrawer* GetInstance();

    /// <summary>
    /// テクスチャキー指定で頂点インデックス付き 2D 描画（DrawIndexedInstanced）を実行します。
    /// </summary>
    /// <param name="wvpResource">WVP定数バッファ</param>
    /// <param name="materialResource">マテリアル定数バッファ</param>
    /// <param name="vbView">頂点バッファビュー</param>
    /// <param name="ibView">インデックスバッファビュー</param>
    /// <param name="indexCount">インデックス数</param>
    /// <param name="textureKey">テクスチャキー名</param>
    /// <param name="isVisible">表示フラグ</param>
    /// <param name="psoKey">使用するPSO/RootSignatureのキー名 (デフォルト: "Object2D")</param>
    void DrawIndexed(
        ID3D12Resource* wvpResource,
        ID3D12Resource* materialResource,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        const D3D12_INDEX_BUFFER_VIEW& ibView,
        uint32_t indexCount,
        const std::string& textureKey,
        bool isVisible = true,
        const std::string& psoKey = "Object2D"
    );

    /// <summary>GPUディスクリプタハンドル直接指定による 2D 描画を実行します。</summary>
    void DrawIndexedHandle(
        ID3D12Resource* wvpResource,
        ID3D12Resource* materialResource,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        const D3D12_INDEX_BUFFER_VIEW& ibView,
        uint32_t indexCount,
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle,
        bool isVisible = true,
        const std::string& psoKey = "Object2D"
    );

private:
    Object2DDrawer() = default;
    ~Object2DDrawer() = default;
    Object2DDrawer(const Object2DDrawer&) = delete;
    Object2DDrawer& operator=(const Object2DDrawer&) = delete;
};
