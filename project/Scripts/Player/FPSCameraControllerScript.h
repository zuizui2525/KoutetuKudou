#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <numbers>

/// <summary>
/// 一人称レールシューティングカメラ制御スクリプト
/// 自機追従、APEX風ダイレクト視点旋回（全周360度見渡し）、被弾シェイク演出を管理する
/// </summary>
class FPSCameraControllerScript : public ScriptComponent {
public:
    FPSCameraControllerScript();
    ~FPSCameraControllerScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 被弾時などの画面揺れ（カメラシェイク）演出をトリガーします。
    /// </summary>
    void TriggerShake();

    /// <summary>
    /// 追従対象（自機）の現在座標および進行方向ベクトルに基づき、
    /// ルートカーブに影響されない独立ワールドエイム視点および死亡シネマティックカメラを更新します。
    /// </summary>
    /// <param name="targetPos">自機の3Dワールド座標</param>
    /// <param name="tangent">自機の走行進行方向ベクトル（初期向き・死亡正面演出用）</param>
    void UpdateFollow(const Vector3& targetPos, const Vector3& tangent);

    /// <summary>
    /// 現在のワールド空間エイムYaw角（rad）を取得します。
    /// </summary>
    float GetCameraYawOffset() const { return worldAimYaw_; }

    /// <summary>
    /// 現在のワールド空間エイムPitch角（rad）を取得します。
    /// </summary>
    float GetCameraPitchOffset() const { return worldAimPitch_; }

    /// <summary>
    /// マウス視点操作の現在感度（rad/count）を取得します。
    /// </summary>
    float GetMouseSensitivity() const { return mouseSensitivity_; }

    /// <summary>
    /// マウス視点操作の感度（rad/count）を設定します。
    /// </summary>
    void SetMouseSensitivity(float sens) { mouseSensitivity_ = sens; }

private:
    // カメラ制御定数
    static constexpr float kCameraUpHeight = 0.72f;              // 目の高さオフセット（自機中心からの高さ。モデル上面 1.44m と一致）
    static constexpr float kCameraLookAhead = 8.0f;             // 注視点前方距離
    static constexpr float kCameraYawLimitHalf = std::numbers::pi_v<float>; // 全周360度視点旋回制限（左右最大各180度 = π rad）
    static constexpr float kMaxPitchLimit = 1.30f;              // 上下最大見上げ・見下ろし角 (約75度 = 1.30 rad)
    static constexpr float kDefaultMouseSensitivity = 0.0022f;  // APEX風マウス操作時の標準感度 (rad/count)
    static constexpr float kMinMouseSensitivity = 0.0005f;      // 最小マウス感度
    static constexpr float kMaxMouseSensitivity = 0.0100f;      // 最大マウス感度
    static constexpr float kCameraPitchLimit = 0.2617994f;      // 画面端追従時の上下首振り制限
    static constexpr float kMouseTrackSmoothSpeed = 0.12f;      // 画面端追従時のスムージング補間速度
    static constexpr float kAimCurveExponent = 2.0f;           // 中央付近のエイム安定化指数カーブ
    static constexpr int kShakeDuration = 15;                   // シェイク持続フレーム数
    static constexpr float kShakeIntensity = 0.2f;              // シェイク強度

    // 死亡シネマティック演出用の定数（自機スケール0.72mに合わせた最適カメラワーク）
    static constexpr float kDeathCameraFrontDist = 3.2f;      // 正面カメラの前方距離
    static constexpr float kDeathCameraFrontHeight = 1.2f;    // 正面カメラの高さ
    static constexpr float kDeathCameraSideSwing = 1.0f;      // 正面へ回り込む横膨らみ量
    static constexpr float kDeathCameraLerpSpeed = 0.08f;     // 正面回り込みのスムーズ補間係数
    static constexpr float kDeathTargetCenterHeight = 0.72f;  // 注視対象の自機中心高さ (接地時0.72m)

    // メンバ変数
    float cameraUpHeight_ = kCameraUpHeight;
    float worldAimYaw_ = 0.0f;       // ルート接線から独立したワールド空間Yaw (rad)
    float worldAimPitch_ = 0.0f;     // ルート接線から独立したワールド空間Pitch (rad)
    float playStartBaseYaw_ = 0.0f;  // 走行開始時の基準Yaw（画面端追従モード用）
    bool hasInitializedWorldAim_ = false;
    float mouseSensitivity_ = kDefaultMouseSensitivity;
    bool useDirectAim_ = true; // APEXスタイル: マウス移動量によるダイレクトエイム
    int shakeTimer_ = 0;
    bool enableLean_ = false;
    bool enableMouseTracking_ = true;

    // 死亡シネマティック正面カメラワーク進行度 (0.0f: 通常一人称 -> 1.0f: 正面到達)
    float deathCinematicProgress_ = 0.0f;

    // ゲーム中カーソル中央固定・非表示管理
    bool isCursorLocked_ = false;
    void UpdateCursorLock(bool shouldLock);
    void UpdateAimAngles(const Vector3& tangent, bool isMelting, bool isAutoMoving);
    void ApplyDeathCinematicCamera(
        const Vector3& targetPos,
        const Vector3& tangent,
        const Vector3& normalCamPos,
        const Vector3& normalLookAt,
        Vector3& inOutCamPos,
        Vector3& inOutLookAt) const;
};
