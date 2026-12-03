#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/Objects/Light/Directional/DirectionalLight.h"
#include "Engine/Graphics/Objects/Light/Point/PointLight.h"
#include "Engine/Graphics/Objects/Light/Spot/SpotLight.h"
#include <string>

/// <summary>
/// Unityライクなライトコンポーネント
/// 平行光源(Directional)、点光源(Point)、スポットライト(Spot)を切り替え・管理する
/// 所属するGameObjectのTransform（位置・回転）と連動する
/// </summary>
class LightComponent : public IComponent {
public:
    /// <summary>
    /// 光源の種別（平行光源／点光源／スポットライト）
    /// </summary>
    enum class LightType {
        Directional,
        Point,
        Spot
    };

    LightComponent();
    ~LightComponent() override;

    void Initialize() override;
    void Update() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "Light"; }

    /// <summary>現在の光源種別を取得します。</summary>
    LightType GetLightType() const { return lightType_; }
    /// <summary>光源種別を設定します。</summary>
    void SetLightType(LightType type) { lightType_ = type; }

    /// <summary>光源カラー（RGBA）を取得します。</summary>
    const Vector4& GetColor() const { return color_; }
    /// <summary>光源カラー（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color) { color_ = color; }

    /// <summary>光源の輝度（Intensity）を取得します。</summary>
    float GetIntensity() const { return intensity_; }
    /// <summary>光源の輝度（Intensity）を設定します。</summary>
    void SetIntensity(float intensity) { intensity_ = intensity; }

    /// <summary>Point / Spot ライトの有効到達距離を取得します。</summary>
    float GetRange() const { return range_; }
    /// <summary>Point / Spot ライトの有効到達距離を設定します。</summary>
    void SetRange(float range) { range_ = range; }

    /// <summary>Point / Spot ライトの距離減衰率を取得します。</summary>
    float GetDecay() const { return decay_; }
    /// <summary>Point / Spot ライトの距離減衰率を設定します。</summary>
    void SetDecay(float decay) { decay_ = decay; }

    /// <summary>スポットライトの照射角（度）を取得します。</summary>
    float GetSpotAngle() const { return spotAngle_; }
    /// <summary>スポットライトの照射角（度）を設定します。</summary>
    void SetSpotAngle(float angle) { spotAngle_ = angle; }

    /// <summary>スポットライトのフォールオフ開始角（度）を取得します。</summary>
    float GetSpotFalloffStart() const { return spotFalloffStart_; }
    /// <summary>スポットライトのフォールオフ開始角（度）を設定します。</summary>
    void SetSpotFalloffStart(float falloff) { spotFalloffStart_ = falloff; }

    /// <summary>平行光源の GPU 転送用定数バッファデータを構築して取得します。</summary>
    DirectionalLight GetDirectionalLightData() const;
    /// <summary>点光源の GPU 転送用定数バッファデータを構築して取得します。</summary>
    PointLight GetPointLightData() const;
    /// <summary>スポットライトの GPU 転送用定数バッファデータを構築して取得します。</summary>
    SpotLight GetSpotLightData() const;

    /// <summary>
    /// 計算された照射方向ベクトルを取得
    /// </summary>
    Vector3 GetDirection() const;

private:
    void RegisterToLightManager();
    void UnregisterFromLightManager();

private:
    LightType lightType_ = LightType::Directional;

    // 共通設定
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    float intensity_ = 1.0f;

    // Point / Spot 共通 (届く最大距離・減衰)
    float range_ = 10.0f;   // Point: radius, Spot: distance
    float decay_ = 1.0f;

    // Spot 専用 (度数法)
    float spotAngle_ = 45.0f;
    float spotFalloffStart_ = 30.0f;

    bool isRegistered_ = false;
};
