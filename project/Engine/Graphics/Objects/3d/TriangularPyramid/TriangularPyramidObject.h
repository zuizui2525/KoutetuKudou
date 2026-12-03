#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3D三角錐（正四面体状）プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class TriangularPyramidObject : public Object3D {
public:
    TriangularPyramidObject() = default;
    ~TriangularPyramidObject() = default;

    /// <summary>三角錐メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    /// <summary>パラメータ変更時のメッシュ再生成とWVP行列の更新を行います。</summary>
    void Update();

    /// <summary>指定テクスチャ・環境マップを用いて三角錐を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

    /// <summary>底面の外接円半径を取得します。</summary>
    float GetRadius() const { return radius_; }
    /// <summary>三角錐の高さを取得します。</summary>
    float GetHeight() const { return height_; }

    /// <summary>底面の外接円半径を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetRadius(float radius) { radius_ = radius; needsUpdate_ = true; }
    /// <summary>三角錐の高さを設定し、次回更新時にメッシュを再生成します。</summary>
    void SetHeight(float height) { height_ = height; needsUpdate_ = true; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kIndexCount = 12;

    void CreateMesh();

private:
    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    // パラメータ
    float radius_ = 1.0f;       // 底面の半径
    float height_ = 1.0f;       // 高さ
    bool needsUpdate_ = false;  // 再生成フラグ
};
