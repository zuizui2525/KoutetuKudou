#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Math/Matrix/Matrix.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/RenderStructs.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Debug/IGameObject.h"

/// <summary>
/// 2Dテキスト描画用の板ポリゴンオブジェクト
/// TextTextureGenerator で生成されたテキストテクスチャを貼り付けて 2D 描画を行います。
/// </summary>
class TextObject2D : public Base2D, public IGameObject {
public:
    TextObject2D();
    ~TextObject2D() override;

    /// <summary>頂点・インデックス・定数バッファを初期化します。</summary>
    void Initialize();
    void Update() override;
    /// <summary>指定されたテキストテクスチャハンドルを用いて2Dテキストを描画します。</summary>
    void Draw(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle, bool draw = true);
    void DrawInspector() override;

    /// <summary>トランスフォームへの参照を取得します。</summary>
    Transform& GetTransform() { return transform_; }
    /// <summary>トランスフォームのconst参照を取得します。</summary>
    const Transform& GetTransform() const { return transform_; }
    /// <summary>トランスフォームを設定します。</summary>
    void SetTransform(const Transform& transform) { transform_ = transform; }

    /// <summary>座標への参照を取得します。</summary>
    Vector3& GetPosition() { return transform_.translate; }
    /// <summary>座標のconst参照を取得します。</summary>
    const Vector3& GetPosition() const { return transform_.translate; }
    /// <summary>座標を設定します。</summary>
    void SetPosition(const Vector3& pos) { transform_.translate = pos; }

    /// <summary>回転角への参照を取得します。</summary>
    Vector3& GetRotate() { return transform_.rotate; }
    /// <summary>回転角のconst参照を取得します。</summary>
    const Vector3& GetRotate() const { return transform_.rotate; }
    /// <summary>回転角を設定します。</summary>
    void SetRotate(const Vector3& rot) { transform_.rotate = rot; }

    /// <summary>スケールへの参照を取得します。</summary>
    Vector3& GetScale() { return transform_.scale; }
    /// <summary>スケールのconst参照を取得します。</summary>
    const Vector3& GetScale() const { return transform_.scale; }
    /// <summary>スケールを設定します。</summary>
    void SetScale(const Vector3& scale) { transform_.scale = scale; }

    /// <summary>GPUマップ済みマテリアル定数バッファポインタを取得します。</summary>
    Material* GetMaterialData() { return materialData_; }
    /// <summary>テキスト矩形の幅（ピクセル）を取得します。</summary>
    float GetWidth() const { return width_; }
    /// <summary>テキスト矩形の高さ（ピクセル）を取得します。</summary>
    float GetHeight() const { return height_; }
    /// <summary>テキスト矩形の幅・高さ（ピクセル）を設定し、頂点バッファを更新します。</summary>
    void SetSize(float width, float height);
    /// <summary>テキストの乗算カラー（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color);

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kVertexCount = 4;
    static constexpr uint32_t kIndexCount = 6;
    static constexpr float kDefaultWidth = 100.0f;
    static constexpr float kDefaultHeight = 32.0f;
    static constexpr float kDefaultShininess = 30.0f;

    void UpdateVertexData();

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    Material* materialData_ = nullptr;
    TransformationMatrix* wvpData_ = nullptr;
    VertexData* vertexData_ = nullptr;

    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    Transform transform_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    Transform uvTransform_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };

    float width_ = kDefaultWidth;
    float height_ = kDefaultHeight;
};
