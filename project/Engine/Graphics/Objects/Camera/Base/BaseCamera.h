#pragma once
#include "Engine/Math/Matrix/Matrix.h"
#include "Engine/Debug/IGameObject.h"
#include <string>

/// <summary>
/// 3D空間カメラの基底クラス（位置・回転／注視点・ビュー／射影行列・レイ生成を提供）
/// </summary>
class BaseCamera : public IGameObject {
public:
    virtual ~BaseCamera();

    /// <summary>カメラの初期姿勢・射影行列を初期化します。</summary>
    virtual void Initialize();
    /// <summary>ビュー行列を再計算してカメラ状態を更新します。</summary>
    virtual void Update();
    void DrawInspector() override;

    /// <summary>カメラのワールド座標を設定します。</summary>
    void SetPosition(const Vector3& pos) { transform_.translate = pos; }
    /// <summary>カメラのワールド座標を取得します。</summary>
    const Vector3& GetPosition() const { return transform_.translate; }
    /// <summary>カメラのオイラー回転角（ラジアン）を設定します。</summary>
    void SetRotation(const Vector3& rot) { transform_.rotate = rot; }
    /// <summary>カメラのオイラー回転角（ラジアン）を取得します。</summary>
    const Vector3& GetRotation() const { return transform_.rotate; }

    /// <summary>注視点（LookAtターゲット）を設定し、注視点モードを有効化します。</summary>
    void SetTarget(const Vector3& target) {
        target_ = target;
        useTarget_ = true;
    }
    /// <summary>注視点モードを解除し、オイラー角ベース制御へ戻します。</summary>
    void DisableTarget() { useTarget_ = false; }
    /// <summary>現在の注視点座標を取得します。</summary>
    const Vector3& GetTarget() const { return target_; }
    /// <summary>注視点モードが有効かを返します。</summary>
    bool IsUseTarget() const { return useTarget_; }

    /// <summary>実効的な回転角（注視点モード時は視線方向から算出したオイラー角）を取得します。</summary>
    Vector3 GetCalculatedRotation() const;

    /// <summary>現在のビュー行列を取得します。</summary>
    const Matrix4x4& GetViewMatrix() const { return viewMatrix_; }
    /// <summary>現在の透視投影行列を取得します。</summary>
    const Matrix4x4& GetProjectionMatrix() const { return projectionMatrix_; }
    /// <summary>指定アスペクト比で透視投影行列を再計算します。</summary>
    void UpdateProjection(float aspect);

    /// <summary>ニアクリップ距離を設定します。</summary>
    void SetNearClip(float nearZ) { nearZ_ = nearZ; }
    /// <summary>ファークリップ距離を設定します。</summary>
    void SetFarClip(float farZ) { farZ_ = farZ; }
    /// <summary>垂直視野角（FOV・ラジアン）を設定します。</summary>
    void SetFov(float fov) { fov_ = fov; }
    /// <summary>ニアクリップ距離を取得します。</summary>
    float GetNearClip() const { return nearZ_; }
    /// <summary>ファークリップ距離を取得します。</summary>
    float GetFarClip() const { return farZ_; }
    /// <summary>垂直視野角（FOV・ラジアン）を取得します。</summary>
    float GetFov() const { return fov_; }

    /// <summary>スクリーン座標からワールド空間へのレイ（始点・正規化方向）を生成します。</summary>
    void CreateRay(const Vector2& screenPos, float windowWidth, float windowHeight, Vector3& rayStart, Vector3& rayDir) const;

protected:
    Transform transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    Matrix4x4 viewMatrix_ = Math::MakeIdentity();
    Matrix4x4 projectionMatrix_ = Math::MakeIdentity();

    float fov_ = 0.45f;
    float aspectRatio_ = 16.0f / 9.0f;
    float nearZ_ = 0.1f;
    float farZ_ = 1000.0f;

    Vector3 target_ = { 0.0f, 0.0f, 0.0f };
    bool useTarget_ = false;
};
