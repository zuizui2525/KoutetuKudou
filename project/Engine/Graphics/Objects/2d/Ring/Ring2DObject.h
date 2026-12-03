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
/// 2Dスクリーン空間にリング形状（外半径・内半径付き円環）を描画するオブジェクトクラス
/// </summary>
class Ring2DObject : Base2D, public IGameObject {
public:
    Ring2DObject() = default;
    ~Ring2DObject();

    /// <summary>頂点・インデックス・定数バッファを初期化します。</summary>
    void Initialize(int lightingMode = 0);

    // 更新処理
    void Update() override;

    /// <summary>指定テクスチャキーを用いて2Dリングを描画します。</summary>
    void Draw(const std::string& textureKey = "white", bool draw = true);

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
    /// <summary>リングの外半径（ピクセル）を取得します。</summary>
    float GetOuterRadius() const { return outerRadius_; }
    /// <summary>リングの内半径（ピクセル）を取得します。</summary>
    float GetInnerRadius() const { return innerRadius_; }

    /// <summary>トランスフォームを設定します。</summary>
    void SetTransform(const Transform& transform) { transform_ = transform; }
    /// <summary>スケールを設定します。</summary>
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    /// <summary>回転角を設定します。</summary>
    void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
    /// <summary>座標を設定します。</summary>
    void SetPosition(const Vector3& position) { transform_.translate = position; }
    /// <summary>外半径・内半径（ピクセル）を設定し、頂点バッファを更新します。</summary>
    void SetRadii(float outerRadius, float innerRadius);

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kSubdivision = 32;
    static constexpr uint32_t kVertexCount = kSubdivision * 2;
    static constexpr uint32_t kIndexCount = kSubdivision * 6;
    static constexpr float kDefaultOuterRadius = 50.0f;
    static constexpr float kDefaultInnerRadius = 35.0f;
    static constexpr float kNormalZ = -1.0f;

    // 頂点座標を更新する内部関数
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

    float outerRadius_ = kDefaultOuterRadius;
    float innerRadius_ = kDefaultInnerRadius;
};
