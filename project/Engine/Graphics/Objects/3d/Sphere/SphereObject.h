#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"

/// <summary>
/// 3D球体プリミティブメッシュを生成・描画（ソリッド／ワイヤーフレーム）するオブジェクトクラス
/// </summary>
class SphereObject : public Object3D {
public:
    SphereObject() = default;
    ~SphereObject() override;

    /// <summary>球体メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    // 更新処理
    void Update() override;

    /// <summary>指定テクスチャ・環境マップを用いて球体を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");
    /// <summary>ワイヤーフレームPSOを用いて球体を描画します（コライダー可視化等）。</summary>
    void DrawWireframe(const std::string& textureKey = "white");

    /// <summary>球体の半径を取得します。</summary>
    float GetRadius() const { return radius_; }
    /// <summary>球面の分割数を取得します。</summary>
    uint32_t GetSubdivision() const { return subdivision_; }

    /// <summary>球体の半径を設定し、次回更新時にメッシュを再生成します。</summary>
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
};
