#pragma once
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Input/Input.h"
#include "Engine/Base/WindowApp/WindowApp.h"

/// <summary>
/// エディタ SceneView 用のフリー飛行デバッグカメラクラス（WASD/QE移動・右ドラッグ視点回転・ホイールズーム）
/// </summary>
class DebugCamera : public BaseCamera {
public:
    void Initialize() override;

    /// <summary>入力デバイスを受け取り、デバッグカメラの移動・視点回転を更新します。</summary>
    void Update(Input* input);
    void Update() override {}

    /// <summary>マウスカーソルの表示・非表示を強制設定します（カメラ切り替え時用）。</summary>
    void SetCursorVisible(bool isVisible);
    /// <summary>デバッグカメラの操作有効・無効を設定します。</summary>
    void SetActive(bool active);
private:
    float moveSpeed_ = 0.2f;
    const float rotateSpeed_ = 0.002f;
    HWND hwnd_ = nullptr;

    bool isActive_ = false;
    bool isCursorVisible_ = true;

    POINT startCursorPos_{};
    bool isRightClickOperating_ = false;
    bool isFirstOperatingFrame_ = false;
};
