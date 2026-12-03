#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include <algorithm>
#include "Engine/Graphics/Objects/3d/Object3D.h"

/// <summary>
/// 3D半球（ドーム形状）プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class HemisphereObject : public Object3D {
public:
    HemisphereObject() = default;
    ~HemisphereObject() = default;

    /// <summary>半球メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    /// <summary>パラメータ変更時のメッシュ再生成とWVP行列の更新を行います。</summary>
    void Update();

    /// <summary>指定テクスチャ・環境マップを用いて半球を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

    /// <summary>半球の半径を取得します。</summary>
    float GetRadius() const { return radius_; }
    /// <summary>球面の分割数を取得します。</summary>
    uint32_t GetSubdivision() const { return subdivision_; }

    /// <summary>半球の半径を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetRadius(float radius) { radius_ = radius; needsUpdate_ = true; }
    /// <summary>球面の分割数を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetSubdivision(uint32_t subdivision) { subdivision_ = subdivision; needsUpdate_ = true; }

private:
    // メッシュ（頂点・インデックスバッファ）の生成
    void CreateMesh();

private:
    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    // パラメータ
    uint32_t subdivision_ = 16;
    float radius_ = 0.5f;
    bool needsUpdate_ = false; // 再生成フラグ

    // 描画インデックス数
    uint32_t indexCount_ = 0;
};
