#pragma once
#ifdef _USEIMGUI

#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapData.h"
#include <memory>

class BaseCamera;

/// <summary>
/// MapStudio の独立プレビューカメラ制御（Blender風オービット／パン／ズーム、WASDフライ移動、
/// 視点プリセット切替、および地面Y=0平面レイキャスト）を担当する専用コントローラー。
/// グローバルの CameraManager には依存せず、スタジオ内で完全に自己完結します。
/// </summary>
class MapStudioCameraController {
public:
    static constexpr float kCameraMoveSpeed      = 0.40f;   // フライ移動速度 (m/frame)
    static constexpr float kCameraFastMultiplier = 2.50f;   // Shiftダッシュ倍率
    static constexpr float kCameraRotateSpeed    = 0.003f;  // フライマウス回転感度
    static constexpr float kMaxCameraPitch       = 1.55f;   // 上下首振り上限 (約89度)
    static constexpr float kOrbitRotateSpeed     = 0.004f;  // MMBオービット回転感度
    static constexpr float kPanSpeedFactor       = 0.0016f; // Shift+MMBパン移動感度 (距離比例)
    static constexpr float kZoomWheelFactor      = 0.10f;   // ホイールズーム倍率
    static constexpr float kMinCameraDistance    = 2.0f;    // 最小ズーム距離 (m)
    static constexpr float kMaxCameraDistance    = 500.0f;  // 最大ズーム距離 (m)

    MapStudioCameraController();
    ~MapStudioCameraController();

    /// <summary>
    /// 現在のマップサイズに合わせた標準俯瞰視点へカメラをリセットします。
    /// </summary>
    void ResetCamera(const MapGrid& mapGrid);

    /// <summary>
    /// ほぼ真上見下ろし（Top-down）視点へ切り替えます。
    /// </summary>
    void SetTopDownView(const MapGrid& mapGrid);

    /// <summary>
    /// 指定されたマップローカル座標へカメラ注視点をフォーカスします。
    /// </summary>
    void FocusOnLocalPos(const Vector3& localPos);

    /// <summary>
    /// マウス・キーボード入力を読み取り、カメラ姿勢と投影行列を最新フレームへ更新します。
    /// </summary>
    void UpdateInput(bool isViewportHovered, const Vector2& viewportSize);

    /// <summary>
    /// ビューポート上のローカルマウス座標から地面 Y=0 平面との交点とグリッド座標を算出します。
    /// </summary>
    bool PerformGroundRaycastLocal(
        const MapGrid& mapGrid,
        const Vector2& mouseLocalPos,
        const Vector2& viewportSize,
        Vector3& outLocalPos,
        int& outGx,
        int& outGz) const;

    /// <summary>スタジオ専用カメラ（const）を取得します。</summary>
    const BaseCamera* GetCamera() const { return studioCamera_.get(); }
    /// <summary>スタジオ専用カメラを取得します。</summary>
    BaseCamera* GetCamera() { return studioCamera_.get(); }
    /// <summary>現在のカメラワールド座標を取得します。</summary>
    const Vector3& GetPosition() const { return cameraPosition_; }
    /// <summary>現在オービットまたはフライ操作によるカメラ移動中かを返します。</summary>
    bool IsNavigating() const { return isCameraNavigating_; }

private:
    void SyncCameraTransform();

private:
    std::unique_ptr<BaseCamera> studioCamera_;
    Vector3 cameraPosition_ = { 0.0f, 35.0f, -40.0f };
    Vector3 cameraRotation_ = { 0.62f, 0.0f, 0.0f };
    Vector3 cameraTarget_   = { 0.0f, 0.0f, 0.0f };
    float cameraDistance_   = 65.0f;
    float cameraPitch_      = 0.62f;
    float cameraYaw_        = 0.0f;
    bool isCameraNavigating_ = false;
    bool isOrbitNavigating_  = false;
    bool isFlyNavigating_    = false;
};

#endif // _USEIMGUI
