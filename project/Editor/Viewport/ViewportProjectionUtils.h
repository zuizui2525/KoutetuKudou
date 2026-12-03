#pragma once
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Math/Matrix/Matrix.h"
#include "Engine/Zuizui.h"
#include <algorithm>
#include <windows.h>

/// <summary>
/// SceneViewWindow / GameViewWindow で共通利用する
/// クライアントサイズ・マウス座標・ワールド→ビューポートスクリーン座標変換ユーティリティ。
/// </summary>
namespace ViewportProjectionUtils {

constexpr float kZeroCoord = 0.0f;
constexpr float kOne = 1.0f;
constexpr float kHalfCoord = 0.5f;
constexpr float kNearClipW = 0.001f;

/// <summary>
/// 現在のウィンドウクライアント領域サイズ（ピクセル）を取得します。
/// </summary>
inline Vector2 GetClientWindowSize() {
    HWND hwnd = Zuizui::GetInstance()->GetWindow()->GetHWND();
    RECT clientRect{};
    if (GetClientRect(hwnd, &clientRect)) {
        return Vector2{
            static_cast<float>(clientRect.right - clientRect.left),
            static_cast<float>(clientRect.bottom - clientRect.top)
        };
    }
    return Vector2{
        static_cast<float>(WindowApp::kClientWidth),
        static_cast<float>(WindowApp::kClientHeight)
    };
}

/// <summary>
/// ウィンドウクライアント領域上のローカルマウス座標を取得し、ビューサイズ内にクランプします。
/// </summary>
inline Vector2 GetClampedClientMousePosition(const Vector2& viewSize) {
    HWND hwnd = Zuizui::GetInstance()->GetWindow()->GetHWND();
    POINT point{};
    if (GetCursorPos(&point) && ScreenToClient(hwnd, &point)) {
        Vector2 localPos = Vector2{ static_cast<float>(point.x), static_cast<float>(point.y) };
        if (viewSize.x > kZeroCoord && viewSize.y > kZeroCoord) {
            localPos.x = std::clamp(localPos.x, kZeroCoord, viewSize.x);
            localPos.y = std::clamp(localPos.y, kZeroCoord, viewSize.y);
        }
        return localPos;
    }
    return Vector2{ kZeroCoord, kZeroCoord };
}

/// <summary>
/// 3Dワールド座標を指定ビューポート領域上のスクリーン座標へ投影します。
/// </summary>
inline bool WorldToViewportScreen(
    const Vector3& worldPos,
    const BaseCamera* camera,
    const Vector2& viewPosMin,
    const Vector2& viewSize,
    Vector2& outScreenPos,
    float vpOffsetXRatio = 0.0f,
    float vpWidthRatio = 1.0f
) {
    if (!camera || viewSize.x <= kZeroCoord || viewSize.y <= kZeroCoord) {
        return false;
    }

    const Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    const float w = worldPos.x * viewProj.m[0][3] + worldPos.y * viewProj.m[1][3] +
                    worldPos.z * viewProj.m[2][3] + viewProj.m[3][3];
    if (w <= kNearClipW) {
        return false;
    }

    const float invW = kOne / w;
    const float ndcX = (
        worldPos.x * viewProj.m[0][0] + worldPos.y * viewProj.m[1][0] +
        worldPos.z * viewProj.m[2][0] + viewProj.m[3][0]) * invW;
    const float ndcY = (
        worldPos.x * viewProj.m[0][1] + worldPos.y * viewProj.m[1][1] +
        worldPos.z * viewProj.m[2][1] + viewProj.m[3][1]) * invW;

    const float localScreenX = (vpOffsetXRatio + (ndcX * kHalfCoord + kHalfCoord) * vpWidthRatio) * viewSize.x;
    outScreenPos.x = viewPosMin.x + localScreenX;
    outScreenPos.y = viewPosMin.y + (-ndcY * kHalfCoord + kHalfCoord) * viewSize.y;
    return true;
}

} // namespace ViewportProjectionUtils
