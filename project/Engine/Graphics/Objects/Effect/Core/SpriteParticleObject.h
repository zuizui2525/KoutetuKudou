#pragma once
#include "BaseParticleObject.h"

/// <summary>
/// 板ポリゴン（スプライト）ベースのビルボード CPU パーティクルクラス
/// </summary>
class SpriteParticleObject : public BaseParticleObject {
public:
    /// <summary>板ポリゴン頂点バッファと定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 0) override;
    /// <summary>スプライトパーティクルをインスタンシング描画します。</summary>
    void Draw(const std::string& textureKey = "white", bool draw = true) override;

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vbv_{};
    std::vector<VertexData> vertices_;
};
