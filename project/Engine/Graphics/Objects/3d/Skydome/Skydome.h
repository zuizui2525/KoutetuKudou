#pragma once
#include <wrl.h>
#include <d3d12.h>
#include <string>
#include "Engine/Math/MathStructs.h"
#include "Engine/Base/BaseResource.h"

/// <summary>
/// 天球（Skydome）描画クラス
/// カメラ位置への自動追従、緩やかな自転、最奥深度でのアンリット描画を提供
/// </summary>
class Skydome : public Base3D {
public:
    /// <summary>
    /// 天球描画用のWVP・ワールド行列・乗算カラー定数バッファ構造体
    /// </summary>
    struct WVPData {
        Matrix4x4 WVP;
        Matrix4x4 World;
        Vector4 color;
    };

    Skydome() = default;
    ~Skydome();

    /// <summary>使用する天球モデルキーと定数バッファを初期化します。</summary>
    void Initialize(const std::string& modelKey = "skydome");
    /// <summary>カメラ位置追従および自転アニメーションによる行列を更新します。</summary>
    void Update();
    /// <summary>指定テクスチャキー（空ならモデル既定）を用いて天球を描画します。</summary>
    void Draw(const std::string& textureKey = "");

    /// <summary>天球のスケールを設定します。</summary>
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    /// <summary>天球のスケールを取得します。</summary>
    const Vector3& GetScale() const { return transform_.scale; }

    /// <summary>天球の回転角（ラジアン）を設定します。</summary>
    void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
    /// <summary>天球の回転角（ラジアン）を取得します。</summary>
    const Vector3& GetRotate() const { return transform_.rotate; }

    /// <summary>天球の乗算カラー（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color);
    /// <summary>天球の乗算カラー（RGBA）を取得します。</summary>
    const Vector4& GetColor() const { return color_; }

    /// <summary>天球の自転速度（ラジアン/フレーム）を設定します。</summary>
    void SetRotationSpeed(float speed) { rotationSpeed_ = speed; }
    /// <summary>天球の自転速度（ラジアン/フレーム）を取得します。</summary>
    float GetRotationSpeed() const { return rotationSpeed_; }

    /// <summary>天球描画の有効・無効を設定します。</summary>
    void SetActive(bool active) { isActive_ = active; }
    /// <summary>天球描画が有効かを返します。</summary>
    bool IsActive() const { return isActive_; }

    /// <summary>天球設定用のImGuiインスペクターUIを描画します。</summary>
    void DrawInspector();

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
    WVPData* wvpData_ = nullptr;

    std::string modelKey_ = "skydome";
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    Transform transform_{ { 500.0f, 500.0f, 500.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    float rotationSpeed_ = 0.002f; // 緩やかな自転速度（ラジアン/フレーム）
    bool isActive_ = true;
};
