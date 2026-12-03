#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <memory>
#include <string>

class BaseCamera;

/// <summary>
/// Unityライクなカメラコンポーネント
/// 所属するGameObjectのTransform（位置・回転）と連動し、ビュー・プロジェクション行列を管理する
/// </summary>
class CameraComponent : public IComponent {
public:
    CameraComponent();
    ~CameraComponent() override;

    void Initialize() override;
    void Update() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "Camera"; }

    /// <summary>垂直視野角 FOV（ラジアン）を取得します。</summary>
    float GetFov() const { return fov_; }
    /// <summary>垂直視野角 FOV（ラジアン）を設定し、射影行列を更新します。</summary>
    void SetFov(float fov);

    /// <summary>ニアクリップ距離を取得します。</summary>
    float GetNearZ() const { return nearZ_; }
    /// <summary>ニアクリップ距離を設定し、射影行列を更新します。</summary>
    void SetNearZ(float nearZ);

    /// <summary>ファークリップ距離を取得します。</summary>
    float GetFarZ() const { return farZ_; }
    /// <summary>ファークリップ距離を設定し、射影行列を更新します。</summary>
    void SetFarZ(float farZ);

    /// <summary>アスペクト比（幅 / 高さ）を取得します。</summary>
    float GetAspectRatio() const { return aspectRatio_; }
    /// <summary>アスペクト比を設定し、射影行列を更新します。</summary>
    void SetAspectRatio(float aspect);

    /// <summary>現在メインカメラとして設定されているかを取得します。</summary>
    bool IsMainCamera() const { return isMainCamera_; }
    /// <summary>メインカメラフラグを設定し、必要に応じてアクティブカメラを切り替えます。</summary>
    void SetMainCamera(bool isMain);

    /// <summary>注視点（LookAt ターゲット）モードが有効であるかを取得します。</summary>
    bool IsUseTarget() const { return useTarget_; }
    /// <summary>注視点（LookAt ターゲット）モードの有効・無効を設定します。</summary>
    void SetUseTarget(bool useTarget) { useTarget_ = useTarget; }
    /// <summary>LookAt 注視点のワールド座標を取得します。</summary>
    const Vector3& GetTarget() const { return target_; }
    /// <summary>LookAt 注視点のワールド座標を設定します。</summary>
    void SetTarget(const Vector3& target) { target_ = target; }

    /// <summary>現在のビュー行列を取得します。</summary>
    const Matrix4x4& GetViewMatrix() const;
    /// <summary>現在のプロジェクション行列を取得します。</summary>
    const Matrix4x4& GetProjectionMatrix() const;

    /// <summary>
    /// スクリーン座標からワールド空間へのレイを生成する（ピッキング用）
    /// </summary>
    void CreateRay(const Vector2& screenPos, float windowWidth, float windowHeight, Vector3& rayStart, Vector3& rayDir) const;

    /// <summary>
    /// 内部で保持している BaseCamera インスタンスへのアクセス
    /// </summary>
    std::shared_ptr<BaseCamera> GetCameraInstance() const { return cameraInstance_; }

    /// <summary>
    /// 実効的な回転角（注視点モードの場合は視線方向から計算したオイラー角）を取得
    /// </summary>
    Vector3 GetCalculatedRotation() const;

private:
    void UpdateProjection();
    void RegisterToCameraManager();
    void UnregisterFromCameraManager();

private:
    std::shared_ptr<BaseCamera> cameraInstance_;

    // カメラ光学パラメータ (デフォルト値)
    float fov_ = 0.45f;
    float aspectRatio_ = 16.0f / 9.0f;
    float nearZ_ = 0.1f;
    float farZ_ = 1000.0f;

    // 注視点モード
    bool useTarget_ = false;
    Vector3 target_ = { 0.0f, 0.0f, 0.0f };

    // メインカメラ判定
    bool isMainCamera_ = true;
    bool isRegistered_ = false;
    std::string registeredName_ = "";
};
