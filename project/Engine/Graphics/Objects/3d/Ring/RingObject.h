#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3Dトーラス（立体リング）プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class RingObject : public Object3D {
public:
    RingObject() = default;
    ~RingObject() = default;

    /// <summary>立体リングメッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    /// <summary>パラメータ変更時のメッシュ再生成とWVP行列の更新を行います。</summary>
    void Update();

    /// <summary>指定テクスチャ・環境マップを用いて立体リングを描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

    /// <summary>リング全体の主半径を取得します。</summary>
    float GetMainRadius() const { return mainRadius_; }
    /// <summary>チューブ断面の半径を取得します。</summary>
    float GetTubeRadius() const { return tubeRadius_; }
    /// <summary>円周方向の分割数を取得します。</summary>
    uint32_t GetMainSubdivision() const { return mainSubdivision_; }
    /// <summary>チューブ断面方向の分割数を取得します。</summary>
    uint32_t GetTubeSubdivision() const { return tubeSubdivision_; }

    /// <summary>リング全体の主半径を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetMainRadius(float radius) { mainRadius_ = radius; needsUpdate_ = true; }
    /// <summary>チューブ断面の半径を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetTubeRadius(float radius) { tubeRadius_ = radius; needsUpdate_ = true; }
    /// <summary>円周方向の分割数を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetMainSubdivision(uint32_t subdiv) { mainSubdivision_ = subdiv; needsUpdate_ = true; }
    /// <summary>チューブ断面方向の分割数を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetTubeSubdivision(uint32_t subdiv) { tubeSubdivision_ = subdiv; needsUpdate_ = true; }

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
    float mainRadius_ = 1.0f;       // リング全体の主半径
    float tubeRadius_ = 0.3f;       // チューブ部分の半径
    uint32_t mainSubdivision_ = 32; // 円周方向の分割数
    uint32_t tubeSubdivision_ = 16; // チューブ断面方向の分割数
    bool needsUpdate_ = false;      // 再生成フラグ
};
