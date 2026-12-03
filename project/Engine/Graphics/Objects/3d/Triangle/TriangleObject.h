#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include "Engine/Graphics/Objects/3d/Object3D.h"

/// <summary>
/// 3D三角形プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class TriangleObject: public Object3D {
public:
    TriangleObject() = default;
    ~TriangleObject() = default;

    /// <summary>三角形メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    /// <summary>WVP行列の更新を行います。</summary>
    void Update();

    /// <summary>指定テクスチャ・環境マップを用いて三角形を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

private:
    // 頂点数定数 (マジックナンバー排除)
    static constexpr uint32_t kVertexCount = 3;

    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
};
