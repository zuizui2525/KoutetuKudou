#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include <string>

/// <summary>
/// カメラを一定の中心点周りで自動周回（オービット）移動させるコンポーネント
/// タイトルシーンのダイナミックかつ重厚な背景演出にアタッチして使用
/// </summary>
class CameraOrbitComponent : public IComponent {
public:
    CameraOrbitComponent() = default;
    ~CameraOrbitComponent() override = default;

    void Initialize() override;
    void Update() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "CameraOrbit"; }

    /// <summary>周回および注視の中心ワールド座標を取得します。</summary>
    const Vector3& GetTargetCenter() const { return targetCenter_; }
    /// <summary>周回および注視の中心ワールド座標を設定します。</summary>
    void SetTargetCenter(const Vector3& center) { targetCenter_ = center; }

    /// <summary>中心からの水平周回半径を取得します。</summary>
    float GetRadius() const { return radius_; }
    /// <summary>中心からの水平周回半径を設定します。</summary>
    void SetRadius(float radius) { radius_ = radius; }

    /// <summary>中心からの高さオフセット（Y）を取得します。</summary>
    float GetHeight() const { return height_; }
    /// <summary>中心からの高さオフセット（Y）を設定します。</summary>
    void SetHeight(float height) { height_ = height; }

    /// <summary>周回角速度（rad/s）を取得します。</summary>
    float GetOrbitSpeed() const { return orbitSpeed_; }
    /// <summary>周回角速度（rad/s）を設定します。</summary>
    void SetOrbitSpeed(float speed) { orbitSpeed_ = speed; }

    /// <summary>現在の周回角度（rad）を取得します。</summary>
    float GetCurrentAngle() const { return currentAngle_; }
    /// <summary>現在の周回角度（rad）を設定します。</summary>
    void SetCurrentAngle(float angle) { currentAngle_ = angle; }

private:
    Vector3 targetCenter_ = { 0.0f, 0.0f, 0.0f }; // 注視する中心座標
    float radius_ = 25.0f;                        // 周回半径
    float height_ = 4.0f;                         // カメラの高さ (Y座標オフセット)
    float orbitSpeed_ = 0.15f;                    // 角速度 (rad/s)
    float currentAngle_ = 0.0f;                   // 現在の角度 (rad)
};
