#ifdef _USEIMGUI
#include "Editor/MapStudio/MapStudioCameraController.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Input/Input.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;
    constexpr float kFovYDeg = 45.0f;
    constexpr float kFovY = kFovYDeg * kDegToRad;
    constexpr float kNearZ = 1.0f;
    constexpr float kFarZ = 600.0f;

    constexpr float kResetMinDistance = 50.0f;
    constexpr float kResetDistanceRatio = 0.85f;
    constexpr float kResetPitchRad = 0.62f;

    constexpr float kTopDownMinDistance = 60.0f;
    constexpr float kTopDownDistanceRatio = 1.05f;
    constexpr float kTopDownPitchRad = 1.54f;

    constexpr float kFocusMaxDistance = 55.0f;
    constexpr float kCtrlZoomMultiplier = 0.05f;
    constexpr float kWheelDeadzone = 0.01f;
    constexpr float kRaycastEpsilon = 1e-5f;

    constexpr Vector3 kLocalForward = { 0.0f, 0.0f, 1.0f };
    constexpr Vector3 kLocalRight   = { 1.0f, 0.0f, 0.0f };
    constexpr Vector3 kLocalUp      = { 0.0f, 1.0f, 0.0f };
    constexpr Vector3 kZeroVec3     = { 0.0f, 0.0f, 0.0f };
}

MapStudioCameraController::MapStudioCameraController() {
    studioCamera_ = std::make_unique<BaseCamera>();
    studioCamera_->Initialize();
    studioCamera_->SetNearClip(kNearZ);
    studioCamera_->SetFarClip(kFarZ);
    studioCamera_->SetFov(kFovY);
    SyncCameraTransform();
}

MapStudioCameraController::~MapStudioCameraController() = default;

void MapStudioCameraController::SyncCameraTransform() {
    Matrix4x4 rot = Math::MakeRotateMatrix(cameraPitch_, cameraYaw_, kZero);
    Vector3 forward = Math::TransformNormal(kLocalForward, rot);
    cameraPosition_ = cameraTarget_ - forward * cameraDistance_;
    cameraRotation_ = { cameraPitch_, cameraYaw_, kZero };

    if (studioCamera_) {
        studioCamera_->SetPosition(cameraPosition_);
        studioCamera_->SetRotation(cameraRotation_);
        studioCamera_->Update();
    }
}

void MapStudioCameraController::ResetCamera(const MapGrid& mapGrid) {
    const float totalH = static_cast<float>(mapGrid.height) * mapGrid.tileSize;
    cameraTarget_ = kZeroVec3;
    cameraDistance_ = (std::max)(kResetMinDistance, totalH * kResetDistanceRatio);
    cameraPitch_ = kResetPitchRad;
    cameraYaw_ = kZero;
    SyncCameraTransform();
}

void MapStudioCameraController::SetTopDownView(const MapGrid& mapGrid) {
    const float totalH = static_cast<float>(mapGrid.height) * mapGrid.tileSize;
    cameraTarget_ = kZeroVec3;
    cameraDistance_ = (std::max)(kTopDownMinDistance, totalH * kTopDownDistanceRatio);
    cameraPitch_ = kTopDownPitchRad;
    cameraYaw_ = kZero;
    SyncCameraTransform();
}

void MapStudioCameraController::FocusOnLocalPos(const Vector3& localPos) {
    cameraTarget_ = { localPos.x, kZero, localPos.z };
    cameraDistance_ = (std::min)(cameraDistance_, kFocusMaxDistance);
    cameraDistance_ = std::clamp(cameraDistance_, kMinCameraDistance, kMaxCameraDistance);
    SyncCameraTransform();
}

void MapStudioCameraController::UpdateInput(bool isViewportHovered, const Vector2& viewportSize) {
    if (!studioCamera_) return;

    ImGuiIO& io = ImGui::GetIO();
    const bool isShift = ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift);
    const bool isCtrl  = ImGui::IsKeyDown(ImGuiKey_LeftCtrl)  || ImGui::IsKeyDown(ImGuiKey_RightCtrl);

    // ビューポート内で開始したドラッグは枠外へ出てもボタンを離すまで継続
    if (!isFlyNavigating_ && isViewportHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
        isOrbitNavigating_ = true;
    }
    if (isOrbitNavigating_ && !ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
        isOrbitNavigating_ = false;
    }

    if (!isOrbitNavigating_ && isViewportHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        isFlyNavigating_ = true;
    }
    if (isFlyNavigating_ && !ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        isFlyNavigating_ = false;
    }

    isCameraNavigating_ = isOrbitNavigating_ || isFlyNavigating_;

    Matrix4x4 rotateMatrix = Math::MakeRotateMatrix(cameraPitch_, cameraYaw_, kZero);
    Vector3 forward = Math::TransformNormal(kLocalForward, rotateMatrix);
    Vector3 right   = Math::TransformNormal(kLocalRight, rotateMatrix);
    Vector3 up      = Math::TransformNormal(kLocalUp, rotateMatrix);

    // 1. Blender風 MMB操作（オービット回転 / Shiftパン / Ctrlドリーズーム）
    if (isOrbitNavigating_) {
        if (isShift) {
            const float panFactor = cameraDistance_ * kPanSpeedFactor;
            Vector3 deltaMove = (-right * io.MouseDelta.x + up * io.MouseDelta.y) * panFactor;
            cameraTarget_ = cameraTarget_ + deltaMove;
        } else if (isCtrl) {
            cameraDistance_ += io.MouseDelta.y * (cameraDistance_ * kZoomWheelFactor * kCtrlZoomMultiplier);
            cameraDistance_ = std::clamp(cameraDistance_, kMinCameraDistance, kMaxCameraDistance);
        } else {
            cameraYaw_ += io.MouseDelta.x * kOrbitRotateSpeed;
            cameraPitch_ += io.MouseDelta.y * kOrbitRotateSpeed;
            cameraPitch_ = std::clamp(cameraPitch_, -kMaxCameraPitch, kMaxCameraPitch);
        }

        rotateMatrix = Math::MakeRotateMatrix(cameraPitch_, cameraYaw_, kZero);
        forward = Math::TransformNormal(kLocalForward, rotateMatrix);
        cameraPosition_ = cameraTarget_ - forward * cameraDistance_;
        cameraRotation_ = { cameraPitch_, cameraYaw_, kZero };
    }
    // 2. 右ドラッグ + WASD（フライスルー移動モード）
    else if (isFlyNavigating_) {
        cameraYaw_ += io.MouseDelta.x * kCameraRotateSpeed;
        cameraPitch_ += io.MouseDelta.y * kCameraRotateSpeed;
        cameraPitch_ = std::clamp(cameraPitch_, -kMaxCameraPitch, kMaxCameraPitch);

        rotateMatrix = Math::MakeRotateMatrix(cameraPitch_, cameraYaw_, kZero);
        forward = Math::TransformNormal(kLocalForward, rotateMatrix);
        right   = Math::TransformNormal(kLocalRight, rotateMatrix);

        auto input = InputResource::GetInput();
        Vector3 move = kZeroVec3;
        if (ImGui::IsKeyDown(ImGuiKey_W) || (input && input->Press(DIK_W))) {
            move = move + forward;
        }
        if (ImGui::IsKeyDown(ImGuiKey_S) || (input && input->Press(DIK_S))) {
            move = move - forward;
        }
        if (ImGui::IsKeyDown(ImGuiKey_D) || (input && input->Press(DIK_D))) {
            move = move + right;
        }
        if (ImGui::IsKeyDown(ImGuiKey_A) || (input && input->Press(DIK_A))) {
            move = move - right;
        }
        if (ImGui::IsKeyDown(ImGuiKey_Space) || ImGui::IsKeyDown(ImGuiKey_E) ||
            (input && (input->Press(DIK_SPACE) || input->Press(DIK_E)))) {
            move = move + kLocalUp;
        }
        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl) || ImGui::IsKeyDown(ImGuiKey_Q) ||
            (input && (input->Press(DIK_LCONTROL) || input->Press(DIK_Q)))) {
            move = move - kLocalUp;
        }

        if (Math::Length(move) > kZero) {
            float speed = kCameraMoveSpeed;
            if (isShift || (input && (input->Press(DIK_LSHIFT) || input->Press(DIK_RSHIFT)))) {
                speed *= kCameraFastMultiplier;
            }
            move = Math::Normalize(move) * speed;
            cameraPosition_ = cameraPosition_ + move;
            cameraTarget_ = cameraTarget_ + move;
        }
        cameraRotation_ = { cameraPitch_, cameraYaw_, kZero };
    }
    // 3. ホイールによるドリーズーム
    else if (isViewportHovered && std::abs(io.MouseWheel) > kWheelDeadzone) {
        cameraDistance_ -= io.MouseWheel * (cameraDistance_ * kZoomWheelFactor);
        cameraDistance_ = std::clamp(cameraDistance_, kMinCameraDistance, kMaxCameraDistance);

        rotateMatrix = Math::MakeRotateMatrix(cameraPitch_, cameraYaw_, kZero);
        forward = Math::TransformNormal(kLocalForward, rotateMatrix);
        cameraPosition_ = cameraTarget_ - forward * cameraDistance_;
    }

    studioCamera_->SetPosition(cameraPosition_);
    studioCamera_->SetRotation(cameraRotation_);
    if (viewportSize.x > kZero && viewportSize.y > kZero) {
        studioCamera_->UpdateProjection(viewportSize.x / viewportSize.y);
    }
    studioCamera_->Update();
}

bool MapStudioCameraController::PerformGroundRaycastLocal(
    const MapGrid& mapGrid,
    const Vector2& mouseLocalPos,
    const Vector2& viewportSize,
    Vector3& outLocalPos,
    int& outGx,
    int& outGz) const {
    if (!studioCamera_ || viewportSize.x <= kZero || viewportSize.y <= kZero) {
        return false;
    }

    Vector3 rayStart{}, rayDir{};
    studioCamera_->CreateRay(mouseLocalPos, viewportSize.x, viewportSize.y, rayStart, rayDir);

    if (std::abs(rayDir.y) < kRaycastEpsilon) {
        return false;
    }

    const float t = -rayStart.y / rayDir.y;
    if (t <= kZero) {
        return false;
    }

    const Vector3 hitPos = {
        rayStart.x + t * rayDir.x,
        kZero,
        rayStart.z + t * rayDir.z
    };

    const float tileSize = mapGrid.tileSize;
    if (tileSize <= kZero) {
        return false;
    }
    const float totalWidth  = static_cast<float>(mapGrid.width)  * tileSize;
    const float totalHeight = static_cast<float>(mapGrid.height) * tileSize;
    const float startX = -totalWidth  * kHalf;
    const float startZ = -totalHeight * kHalf;

    const int gx = static_cast<int>(std::floor((hitPos.x - startX) / tileSize));
    const int gz = static_cast<int>(std::floor((hitPos.z - startZ) / tileSize));

    if (gx >= 0 && gx < mapGrid.width && gz >= 0 && gz < mapGrid.height) {
        outLocalPos = hitPos;
        outGx = gx;
        outGz = gz;
        return true;
    }
    return false;
}

#endif // _USEIMGUI
