#pragma once
#include "BaseParticleObject.h"

/// <summary>
/// 3Dメッシュ（キューブ・平面リング・円柱）をインスタンシング描画する CPU パーティクルクラス
/// </summary>
class MeshParticleObject : public BaseParticleObject {
public:
    /// <summary>メッシュと定数バッファを初期化します（3Dなので既定でライティング有効）。</summary>
    void Initialize(int lightingMode = 2) override;
    /// <summary>設定された形状のメッシュをインスタンシング描画します。</summary>
    void Draw(const std::string& textureKey = "white", bool draw = true) override;

private:
    void CreateCubeMesh();
    void CreateFlatRingMesh();
    void CreateCylinderMesh();

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_VERTEX_BUFFER_VIEW vbv_{};
    D3D12_INDEX_BUFFER_VIEW ibv_{};
    uint32_t indexCount_ = 0;
};
