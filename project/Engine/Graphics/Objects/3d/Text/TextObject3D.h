#pragma once
#include <cmath>
#include <cassert>
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3Dテキスト表示用平面オブジェクト（ビルボード対応）
/// ワールド空間に配置可能で、カメラに対する正対（ビルボード）を制御できます。
/// </summary>
class TextObject3D : public Object3D {
public:
    /// <summary>
    /// 3Dテキスト板ポリゴンのカメラ正対（ビルボード）モード
    /// </summary>
    enum class BillboardMode {
        None,       // ビルボードなし (通常の3Dトランスフォームに従う)
        AllAxis,    // 全軸カメラ正対 (常にカメラを向く: 頭上ネームタグ、浮遊UI等)
        YAxisOnly   // 垂直軸のみカメラ追従 (Y軸回転のみカメラを向く: 立て看板等)
    };

    TextObject3D();
    ~TextObject3D() override;

    /// <summary>定数バッファ・板ポリゴンメッシュおよびライティングモードを初期化します。</summary>
    void Initialize(int lightingMode = 0);
    void Update() override;
    /// <summary>指定されたテキストテクスチャハンドルを用いて3Dテキストを描画します。</summary>
    void Draw(
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle,
        const std::string& envMapKey = "",
        const std::string& psoKey = "Object3D"
    );

    /// <summary>3Dテキスト板ポリゴンの幅・高さ（ワールド単位）を取得します。</summary>
    const Vector2& GetSize() const { return size_; }
    /// <summary>3Dテキスト板ポリゴンの幅・高さ（ワールド単位）を設定します。</summary>
    void SetSize(const Vector2& size);

    /// <summary>現在のビルボード追従モードを取得します。</summary>
    BillboardMode GetBillboardMode() const { return billboardMode_; }
    /// <summary>ビルボード追従モードを設定します。</summary>
    void SetBillboardMode(BillboardMode mode) { billboardMode_ = mode; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kVertexCount = 4;
    static constexpr uint32_t kIndexCount = 6;
    static constexpr float kDefaultWidth = 2.0f;
    static constexpr float kDefaultHeight = 0.5f;

    void CreateMesh();

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    Vector2 size_ = { kDefaultWidth, kDefaultHeight };
    BillboardMode billboardMode_ = BillboardMode::AllAxis;
    bool needsMeshUpdate_ = false;
};
