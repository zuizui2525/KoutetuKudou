#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3D平面板（Square / Plane）プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class SquareObject : public Object3D {
public:
    SquareObject() = default;
    ~SquareObject() = default;

    /// <summary>平面板メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    /// <summary>パラメータ変更時のメッシュ再生成とWVP行列の更新を行います。</summary>
    void Update();

    /// <summary>指定テクスチャ・環境マップ・PSOキーを用いて平面板を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "", const std::string& psoKey = "Object3D");

    /// <summary>平面板の幅・高さを取得します。</summary>
    Vector2 GetSize() const { return size_; }

    /// <summary>平面板の幅・高さを設定し、次回更新時にメッシュを再生成します。</summary>
    void SetSize(const Vector2& size) { size_ = size; needsUpdate_ = true; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kVertexCount = 4;
    static constexpr uint32_t kIndexCount = 6;

    void CreateMesh();

private:
    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    // パラメータ
    Vector2 size_ = { 1.0f, 1.0f };
    bool needsUpdate_ = false; // 再生成フラグ
};
