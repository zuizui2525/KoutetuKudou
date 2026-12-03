#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3D四角錐（ピラミッド）プリミティブメッシュを生成・描画するオブジェクトクラス
/// </summary>
class PyramidObject : public Object3D {
public:
    PyramidObject() = default;
    ~PyramidObject() override;

    /// <summary>四角錐メッシュおよび定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 2);

    /// <summary>パラメータ変更時のメッシュ再生成とWVP行列の更新を行います。</summary>
    void Update();

    /// <summary>指定テクスチャ・環境マップを用いて四角錐を描画します。</summary>
    void Draw(const std::string& textureKey = "white", const std::string& envMapKey = "");

    /// <summary>四角錐の各軸サイズ（幅・高さ・奥行き）を取得します。</summary>
    Vector3 GetSize() const { return size_; }
    /// <summary>底面の幅（X）を取得します。</summary>
    float GetWidth() const { return size_.x; }
    /// <summary>高さ（Y）を取得します。</summary>
    float GetHeight() const { return size_.y; }
    /// <summary>底面の奥行き（Z）を取得します。</summary>
    float GetDepth() const { return size_.z; }

    /// <summary>四角錐の各軸サイズを設定し、次回更新時にメッシュを再生成します。</summary>
    void SetSize(const Vector3& size) { size_ = size; needsUpdate_ = true; }
    /// <summary>底面の幅（X）を設定します。</summary>
    void SetWidth(float width) { size_.x = width; needsUpdate_ = true; }
    /// <summary>高さ（Y）を設定します。</summary>
    void SetHeight(float height) { size_.y = height; needsUpdate_ = true; }
    /// <summary>底面の奥行き（Z）を設定します。</summary>
    void SetDepth(float depth) { size_.z = depth; needsUpdate_ = true; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kIndexCount = 18;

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
