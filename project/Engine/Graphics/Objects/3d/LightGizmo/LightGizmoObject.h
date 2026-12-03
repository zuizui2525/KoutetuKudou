#pragma once
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include <d3d12.h>
#include <wrl.h>

/// <summary>
/// エディタのシーンビュー上でライト位置・影響範囲を可視化するためのワイヤーフレームギズモオブジェクトクラス
/// </summary>
class LightGizmoObject : public Object3D {
public:
    LightGizmoObject() = default;
    ~LightGizmoObject() override;

    void Initialize(int lightingMode = 0) override;
    void Update() override;
    /// <summary>ライトギズモのワイヤーフレームを描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

    /// <summary>ギズモ球の半径を設定し、次回更新時にメッシュを再生成します。</summary>
    void SetRadius(float radius);

private:
    void CreateMesh();

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    float radius_ = 0.5f;
    bool needsUpdate_ = false;
};
