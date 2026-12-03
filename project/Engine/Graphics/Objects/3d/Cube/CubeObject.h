#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3D直方体（立方体）プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class CubeObject : public Object3D {
public:
    CubeObject() = default;
    ~CubeObject() override;

    /// <summary>直方体メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    // 更新処理
    void Update() override;

    /// <summary>指定テクスチャ・環境マップを用いて直方体を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

    /// <summary>直方体の各軸サイズ（幅・高さ・奥行き）を取得します。</summary>
    Vector3 GetSize() const { return size_; }

    /// <summary>直方体の各軸サイズを設定し、次回更新時にメッシュを再生成します。</summary>
    void SetSize(const Vector3& size) { size_ = size; needsUpdate_ = true; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kVertexCount = 24;
    static constexpr uint32_t kIndexCount = 36;

    void CreateMesh();

private:
    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    // パラメータ
    Vector3 size_ = { 1.0f, 1.0f, 1.0f };
    bool needsUpdate_ = false; // 再生成フラグ
};
