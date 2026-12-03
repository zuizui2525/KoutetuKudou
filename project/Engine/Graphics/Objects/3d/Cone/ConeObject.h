#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3D円錐プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class ConeObject : public Object3D {
public:
    ConeObject() = default;
    ~ConeObject() = default;

    /// <summary>円錐メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    /// <summary>パラメータ変更時のメッシュ再生成とWVP行列の更新を行います。</summary>
    void Update();

    /// <summary>指定テクスチャ・環境マップを用いて円錐を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

    /// <summary>底面の半径を取得します。</summary>
    float GetRadius() const { return radius_; }
    /// <summary>円錐の高さを取得します。</summary>
    float GetHeight() const { return height_; }
    /// <summary>円周の分割数を取得します。</summary>
    uint32_t GetSubdivision() const { return subdivision_; }

    /// <summary>底面の半径を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetRadius(float radius) { radius_ = radius; needsUpdate_ = true; }
    /// <summary>円錐の高さを設定し、次回更新時にメッシュを再生成します。</summary>
    void SetHeight(float height) { height_ = height; needsUpdate_ = true; }
    /// <summary>円周の分割数を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetSubdivision(uint32_t subdiv) { subdivision_ = subdiv; needsUpdate_ = true; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kIndicesPerSegment = 6;

    void CreateMesh();

private:
    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    // パラメータ
    float radius_ = 0.5f;           // 底面の半径
    float height_ = 1.0f;           // 高さ
    uint32_t subdivision_ = 16;     // 円周の分割数
    bool needsUpdate_ = false;      // 再生成フラグ
};
