#pragma once
#include "Engine/Graphics/Objects/3d/Object3D.h"

/// <summary>
/// XY平面上のリング（中央がくり抜かれた平面円環）エフェクト用3Dプリミティブオブジェクトクラス
/// </summary>
class FlatRingObject : public Object3D {
public:
    // 分割数、外径、内径を指定して初期化
    FlatRingObject(uint32_t divide = 32, float outerRadius = 1.0f, float innerRadius = 0.2f);
    ~FlatRingObject() = default;

    /// <summary>平面リングメッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode);
    /// <summary>パラメータ変更時のメッシュ再生成とWVP行列の更新を行います。</summary>
    void Update();
    /// <summary>指定テクスチャ・環境マップ・PSOキーを用いて平面リングを描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "", const std::string& psoKey = "Object3D");

    /// <summary>円周の分割数を設定します。</summary>
    void SetDivide(uint32_t divide) { divide_ = divide; needsUpdate_ = true; }
    /// <summary>リングの外半径を設定します。</summary>
    void SetOuterRadius(float radius) { outerRadius_ = radius; needsUpdate_ = true; }
    /// <summary>リングの内半径を設定します。</summary>
    void SetInnerRadius(float radius) { innerRadius_ = radius; needsUpdate_ = true; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kIndicesPerQuad = 6;

    void CreateMesh();

    uint32_t divide_;
    float outerRadius_;
    float innerRadius_;
    bool needsUpdate_ = false;

    // Vertex buffer & Index buffer
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};
};
