#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "Engine/Math/MathStructs.h"

static const int kMaxPointLights = 10;

/// <summary>
/// 点光源（ポイントライト）のGPU転送データ構造体
/// </summary>
struct PointLight {
    Vector4 color;     // ライトの色
    Vector3 position;  // ライトの座標
    float intensity;   // 輝度
    float radius;      // ライトの届く最大距離
    float decay;       // 減衰率（値が大きいほど急激に暗くなる）
    float padding[2];  // 16バイトアライメントのためのパディング
};

/// <summary>
/// シェーダへ一括転送する複数点光源グループ構造体
/// </summary>
struct PointLightGroup {
    PointLight lights[kMaxPointLights]; // 10個の配列
    int32_t numLights;                  // 実際に使う数
    float padding[3];                   // 16バイトアライメントのための隙間
};

/// <summary>
/// 点光源パラメータとデバッグ用ImGui操作を提供するライトオブジェクトクラス
/// </summary>
class PointLightObject {
public:
    /// <summary>点光源の初期パラメータを設定します。</summary>
    void Initialize();

    /// <summary>毎フレームの点光源データ更新を行います。</summary>
    void Update();

    /// <summary>点光源パラメータ調整用のImGuiコントロールを描画します。</summary>
    void ImGuiControl(const std::string& name);

    /// <summary>内部の PointLight データへの参照を取得します。</summary>
    PointLight& GetLightData() { return data_; }

    /// <summary>点光源のワールド座標を取得します。</summary>
    const Vector3& GetPosition() const { return data_.position; }
    /// <summary>点光源の色（RGBA）を取得します。</summary>
    const Vector4& GetColor() const { return data_.color; }
    /// <summary>点光源の輝度を取得します。</summary>
    float GetIntensity() const { return data_.intensity; }
    /// <summary>点光源の最大到達半径を取得します。</summary>
    float GetRadius() const { return data_.radius; }

    /// <summary>点光源のワールド座標を設定します。</summary>
    void SetPosition(const Vector3& position) { data_.position = position; }
    /// <summary>点光源の色（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color) { data_.color = color; }
    /// <summary>点光源の輝度を設定します。</summary>
    void SetIntensity(float intensity) { data_.intensity = intensity; }
    /// <summary>点光源の最大到達半径を設定します。</summary>
    void SetRadius(float radius) { data_.radius = radius; }
    /// <summary>点光源の距離減衰率を設定します。</summary>
    void SetDecay(float decay) { data_.decay = decay; }

private:
    PointLight data_;

    bool isWindowOpen_ = false;
};
