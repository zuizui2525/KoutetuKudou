#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "Engine/Math/MathStructs.h"

static const int kMaxSpotLights = 24;

/// <summary>
/// スポットライトのGPU転送データ構造体
/// </summary>
struct SpotLight {
    Vector4 color;             // ライトの色 (RGBA)
    Vector3 position;          // ライトの位置
    float intensity;           // 輝度
    Vector3 direction;         // ライトの方向
    float distance;            // ライトの届く最大距離
    float decay;               // 減衰率
    float cosAngle;            // スポットライトの余弦 (外角)
    float cosFalloffStart;     // 減衰開始の余弦 (内角)
    float padding;             // 16バイトアライメント用パディング
};

/// <summary>
/// シェーダへ一括転送する複数スポットライトグループ構造体
/// </summary>
struct SpotLightGroup {
    SpotLight lights[kMaxSpotLights];   // スポットライト配列
    int32_t numLights;                  // 実際に使う数
    float padding[3];                   // 16バイトアライメントのための隙間
};

/// <summary>
/// スポットライトパラメータとデバッグ用ImGui操作を提供するライトオブジェクトクラス
/// </summary>
class SpotLightObject {
public:
    /// <summary>スポットライトの初期値を設定します。</summary>
    void Initialize();

    /// <summary>照射方向の正規化および内角・外角コサイン値の計算を更新します。</summary>
    void Update();

    /// <summary>スポットライト調整用のImGuiコントロールを描画します。</summary>
    void ImGuiControl(const std::string& name);

    /// <summary>内部の SpotLight データへの参照を取得します。</summary>
    SpotLight& GetLightData() { return data_; }

    /// <summary>スポットライトの位置座標を取得します。</summary>
    const Vector3& GetPosition() const { return data_.position; }
    /// <summary>スポットライトの照射方向ベクトルを取得します。</summary>
    const Vector3& GetDirection() const { return data_.direction; }
    /// <summary>スポットライトの輝度を取得します。</summary>
    float GetIntensity() const { return data_.intensity; }
    /// <summary>照射外角（度）を取得します。</summary>
    float GetAngle() const { return inputAngle_; }

    /// <summary>スポットライトの位置座標を設定します。</summary>
    void SetPosition(const Vector3& position) { data_.position = position; }
    /// <summary>スポットライトの照射方向ベクトルを設定します。</summary>
    void SetDirection(const Vector3& direction) { data_.direction = direction; }
    /// <summary>スポットライトの輝度を設定します。</summary>
    void SetIntensity(float intensity) { data_.intensity = intensity; }
    /// <summary>スポットライトの最大到達距離を設定します。</summary>
    void SetDistance(float distance) { data_.distance = distance; }

private:
    SpotLight data_;

    float inputAngle_ = 45.0f;
    float inputFalloffStart_ = 30.0f;
    bool isWindowOpen_ = false;
};
