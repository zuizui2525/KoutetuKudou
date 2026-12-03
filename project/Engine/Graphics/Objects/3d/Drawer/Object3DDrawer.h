#pragma once
#include <d3d12.h>
#include <string>
#include <cstdint>

class Object3D;

/// <summary>
/// 3Dオブジェクトの描画処理を一括管理する共通描画クラス
/// 各種 Object3D 派生クラスから重複していた DirectX 12 パイプライン設定・CBV/SRV 設定を集約します。
/// </summary>
class Object3DDrawer {
public:
    /// <summary>Object3DDrawer のシングルトンインスタンスを取得します。</summary>
    static Object3DDrawer* GetInstance();

    /// <summary>
    /// 頂点インデックスを使用しない 3D 描画（DrawInstanced）を実行します。
    /// </summary>
    /// <param name="object">描画対象の Object3D</param>
    /// <param name="vbView">頂点バッファビュー</param>
    /// <param name="vertexCount">頂点数</param>
    /// <param name="textureKey">テクスチャキー名 (デフォルト: "white")</param>
    /// <param name="envMapKey">環境マップキー名 (省略時は空文字)</param>
    /// <param name="psoKey">使用するPSO/RootSignatureのキー名 (デフォルト: "Object3D")</param>
    void Draw(
        Object3D* object,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        uint32_t vertexCount,
        const std::string& textureKey = "white",
        const std::string& envMapKey = "",
        const std::string& psoKey = "Object3D"
    );

    /// <summary>
    /// 頂点インデックスを使用する 3D 描画（DrawIndexedInstanced）を実行します。
    /// </summary>
    /// <param name="object">描画対象の Object3D</param>
    /// <param name="vbView">頂点バッファビュー</param>
    /// <param name="ibView">インデックスバッファビュー</param>
    /// <param name="indexCount">インデックス数</param>
    /// <param name="textureKey">テクスチャキー名 (デフォルト: "white")</param>
    /// <param name="envMapKey">環境マップキー名 (省略時は空文字)</param>
    /// <param name="psoKey">使用するPSO/RootSignatureのキー名 (デフォルト: "Object3D")</param>
    void DrawIndexed(
        Object3D* object,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        const D3D12_INDEX_BUFFER_VIEW& ibView,
        uint32_t indexCount,
        const std::string& textureKey = "white",
        const std::string& envMapKey = "",
        const std::string& psoKey = "Object3D"
    );

    /// <summary>GPUディスクリプタハンドル直接指定による頂点インデックス描画を実行します。</summary>
    void DrawIndexedHandle(
        Object3D* object,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        const D3D12_INDEX_BUFFER_VIEW& ibView,
        uint32_t indexCount,
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle,
        const std::string& envMapKey = "",
        const std::string& psoKey = "Object3D"
    );

    /// <summary>GPUスキニングを用いたインデックス描画（DrawIndexedInstanced）を実行します。</summary>
    void DrawSkinning(
        Object3D* object,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        const D3D12_VERTEX_BUFFER_VIEW& influenceVbView,
        const D3D12_INDEX_BUFFER_VIEW& ibView,
        uint32_t indexCount,
        D3D12_GPU_DESCRIPTOR_HANDLE paletteSrvHandleGPU,
        const std::string& textureKey = "white",
        const std::string& envMapKey = ""
    );

    /// <summary>独立オフスクリーン描画用にカメラ・ライト定数バッファのGPUアドレスを一時上書きします（0指定時は通常マネージャを使用）。</summary>
    void SetBufferOverrides(
        D3D12_GPU_VIRTUAL_ADDRESS cameraAddr,
        D3D12_GPU_VIRTUAL_ADDRESS dirLightAddr = 0,
        D3D12_GPU_VIRTUAL_ADDRESS pointLightAddr = 0,
        D3D12_GPU_VIRTUAL_ADDRESS spotLightAddr = 0
    );

    /// <summary>定数バッファGPUアドレスの一時上書きを解除します。</summary>
    void ClearBufferOverrides();

private:
    Object3DDrawer() = default;
    ~Object3DDrawer() = default;
    Object3DDrawer(const Object3DDrawer&) = delete;
    Object3DDrawer& operator=(const Object3DDrawer&) = delete;

    D3D12_GPU_VIRTUAL_ADDRESS overrideCameraAddr_ = 0;
    D3D12_GPU_VIRTUAL_ADDRESS overrideDirLightAddr_ = 0;
    D3D12_GPU_VIRTUAL_ADDRESS overridePointLightAddr_ = 0;
    D3D12_GPU_VIRTUAL_ADDRESS overrideSpotLightAddr_ = 0;

    // 描画共通のパイプラインおよび定数バッファ・テクスチャの設定
    bool PrepareDraw(
        Object3D* object,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        const std::string& textureKey,
        const std::string& envMapKey,
        const std::string& psoKey,
        ID3D12GraphicsCommandList*& outCommandList
    );

    // GPUハンドル直接指定による描画共通設定
    bool PrepareDrawHandle(
        Object3D* object,
        const D3D12_VERTEX_BUFFER_VIEW& vbView,
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle,
        const std::string& envMapKey,
        const std::string& psoKey,
        ID3D12GraphicsCommandList*& outCommandList
    );
};
