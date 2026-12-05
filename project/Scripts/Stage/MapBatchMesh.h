#pragma once
#include "Scripts/Stage/MapData.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/RenderStructs.h"
#include <d3d12.h>
#include <wrl/client.h>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class CubeObject;

/// <summary>
/// ビル群グリッド（MapGrid）の全直方体頂点を単一のGPU頂点バッファへ静的バッチ結合し、
/// 1ドローコールで高速描画および遅延安全解放を行う描画リソース管理クラス
/// </summary>
class MapBatchMesh {
public:
    MapBatchMesh();
    ~MapBatchMesh();

    MapBatchMesh(const MapBatchMesh&) = delete;
    MapBatchMesh& operator=(const MapBatchMesh&) = delete;

    /// <summary>
    /// バッチ描画用 CubeObject を初期化します（重複呼び出し安全）。
    /// </summary>
    void EnsureInitialized();

    /// <summary>
    /// MapGrid のビル配置から廃墟ビル4種テンプレートを座標ハッシュで割り当てて結合し、GPU頂点バッファへアップロードします。
    /// </summary>
    void Rebuild(const MapGrid& grid);

    /// <summary>
    /// 結合済みビルメッシュを指定のワールド変換・カラーで1ドローコール描画します。
    /// </summary>
    void Draw(const Vector3& position, const Vector3& rotate, const Vector3& scale, const Vector4& color);

    /// <summary>
    /// GPU頂点バッファおよび描画オブジェクトを遅延解放キューで安全に破棄します。
    /// </summary>
    void Release();

    /// <summary>
    /// 静的バッチ結合済みの総頂点数を取得します。
    /// </summary>
    uint32_t GetVertexCount() const { return vertexCount_; }

    /// <summary>
    /// MapGrid のビル配置から廃墟ビル 4 種を座標ハッシュでベイクした頂点列を構築します（MapStudio 等と共有）。
    /// </summary>
    static void BuildBuildingVertices(const MapGrid& grid, std::vector<VertexData>& outVertices);

    /// <summary>
    /// 廃墟ビル共通外壁テクスチャのパスを取得します。
    /// </summary>
    static const std::string& GetBuildingTexturePath();

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> vbResource_;
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    uint32_t vertexCount_ = 0;
    std::unique_ptr<CubeObject> batchCubeObject_;
};
