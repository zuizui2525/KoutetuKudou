#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 3D空間上の2点間にカメラ正対の太さ付きラインを描画するオブジェクトクラス
/// </summary>
class LineObject : public Object3D {
public:
    LineObject() = default;
    ~LineObject() override;

    /// <summary>頂点・インデックス・定数バッファを初期化します（線描画のためライティング無効 0 を推奨）。</summary>
    void Initialize(int lightingMode = 0);

    /// <summary>カメラ位置に合わせたビルボード頂点およびWVP行列を更新します。</summary>
    void Update();

    /// <summary>指定テクスチャキーを用いて3Dラインを描画します。</summary>
    void Draw(const std::string& textureKey = "white");

    /// <summary>ラインの始点座標を取得します。</summary>
    Vector3 GetStartPoint() const { return startPoint_; }
    /// <summary>ラインの終点座標を取得します。</summary>
    Vector3 GetEndPoint() const { return endPoint_; }
    /// <summary>ラインの太さ（ワールド単位）を取得します。</summary>
    float GetThickness() const { return thickness_; }
    /// <summary>Object3D の Transform 変換を適用するかを返します。</summary>
    bool GetUseTransform() const { return useTransform_; }

    /// <summary>ラインの始点座標を設定します。</summary>
    void SetStartPoint(const Vector3& start) { startPoint_ = start; needsUpdate_ = true; }
    /// <summary>ラインの終点座標を設定します。</summary>
    void SetEndPoint(const Vector3& end) { endPoint_ = end; needsUpdate_ = true; }
    /// <summary>ラインの太さ（ワールド単位）を設定します。</summary>
    void SetThickness(float thickness) { thickness_ = thickness; needsUpdate_ = true; }
    /// <summary>Object3D の Transform 変換を適用するかを設定します。</summary>
    void SetUseTransform(bool useTransform) { useTransform_ = useTransform; }

private:
    // メッシュ定数 (マジックナンバー排除)
    static constexpr uint32_t kVertexCount = 4;
    static constexpr uint32_t kIndexCount = 6;

    void CreateMesh();
    void UpdateVertex(); // カメラ位置に合わせてビルボード四角形を計算する

private:
    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    // パラメータ
    Vector3 startPoint_ = { 0.0f, 0.0f, 0.0f };
    Vector3 endPoint_ = { 0.0f, 1.0f, 0.0f };
    float thickness_ = 0.01f;
    bool needsUpdate_ = false; // 再生成フラグ
    bool useTransform_ = false; // Transformを使うかどうか
};
