#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include "Engine/Math/Matrix/Matrix.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/RenderStructs.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Debug/IGameObject.h"

/// <summary>
/// 2Dスクリーン空間に矩形スプライト（テクスチャ付き板ポリゴン）を描画するオブジェクトクラス
/// </summary>
class SpriteObject : Base2D, public IGameObject {
public:
    SpriteObject() = default;
    ~SpriteObject();

    /// <summary>頂点・インデックス・定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 0);

    // 更新処理
    void Update() override;

    /// <summary>指定テクスチャキーを用いて2Dスプライトを描画します。</summary>
    void Draw(const std::string& textureKey, bool draw = true);

    void DrawInspector() override;

    /// <summary>トランスフォームへの参照を取得します。</summary>
    Transform& GetTransform() { return transform_; }
    /// <summary>スケールへの参照を取得します。</summary>
    Vector3& GetScale() { return transform_.scale; }
    /// <summary>回転角への参照を取得します。</summary>
    Vector3& GetRotate() { return transform_.rotate; }
    /// <summary>座標への参照を取得します。</summary>
    Vector3& GetPosition() { return transform_.translate; }
    /// <summary>UV変換トランスフォームへの参照を取得します。</summary>
    Transform& GetUVTransform() { return uvTransform_; }
    /// <summary>GPUマップ済みマテリアル定数バッファポインタを取得します。</summary>
    Material* GetMaterialData() { return materialData_; }
    /// <summary>スプライトの幅（ピクセル）を取得します。</summary>
    float GetWidth() const { return width_; }
    /// <summary>スプライトの高さ（ピクセル）を取得します。</summary>
    float GetHeight() const { return height_; }

    /// <summary>トランスフォームを設定します。</summary>
    void SetTransform(const Transform& transform) { transform_ = transform; }
    /// <summary>スケールを設定します。</summary>
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    /// <summary>回転角を設定します。</summary>
    void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
    /// <summary>座標を設定します。</summary>
    void SetPosition(const Vector3& position) { transform_.translate = position; }

    /// <summary>スプライトの幅・高さ（ピクセル）を設定し、頂点バッファを更新します。</summary>
    void SetSize(float width, float height);

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kVertexCount = 4;
    static constexpr uint32_t kIndexCount = 6;

    // 頂点座標を更新する内部関数
    void UpdateVertexData();

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    Material* materialData_ = nullptr;
    TransformationMatrix* wvpData_ = nullptr;
    VertexData* vertexData_ = nullptr; // 頂点データへのポインタを保持

    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    Transform transform_{ {1,1,1}, {0,0,0}, {0,0,0} };
    Transform uvTransform_{ {1,1,1}, {0,0,0}, {0,0,0} };

    float width_ = 100.0f;  // デフォルト幅
    float height_ = 100.0f; // デフォルト高さ
};
