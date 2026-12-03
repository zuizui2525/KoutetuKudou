#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Math/MathStructs.h"
#include "Engine/Base/BaseResource.h"

/// <summary>
/// キューブマップテクスチャを用いた無限遠背景（Skybox）を描画するクラス
/// </summary>
class Skybox : public Base3D {
public:
    /// <summary>
    /// Skybox 立方体メッシュの1頂点データ
    /// </summary>
    struct SkyboxVertex {
        Vector4 position;
    };

    Skybox() = default;
    ~Skybox();

    /// <summary>立方体メッシュの頂点・インデックス・WVP定数バッファを初期化します。</summary>
    void Initialize();
    /// <summary>アクティブカメラに追従するWVP行列を更新します。</summary>
    void Update();
    /// <summary>指定キューブマップテクスチャキーを用いてSkyboxを描画します。</summary>
    void Draw(const std::string& textureKey);

    /// <summary>Skybox のスケールを設定します。</summary>
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    /// <summary>Skybox の回転角を設定します。</summary>
    void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
    /// <summary>Skybox の平行移動座標を設定します。</summary>
    void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
    /// <summary>Skybox の乗算カラー（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color) {
        color_ = color;
        if (wvpData_) {
            wvpData_->color = color_;
        }
    }
    /// <summary>Skybox の現在の乗算カラー（RGBA）を取得します。</summary>
    const Vector4& GetColor() const { return color_; }

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;

    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    struct WVPData {
        Matrix4x4 WVP;
        Matrix4x4 World;
        Vector4 color;
    };
    WVPData* wvpData_ = nullptr;

    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 半径を大きくするためにScaleを大きく設定
    Transform transform_{ {5000.0f, 5000.0f, 5000.0f}, {0,0,0}, {0,0,0} };
};
