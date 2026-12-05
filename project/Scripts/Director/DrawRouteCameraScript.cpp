#include "Scripts/Director/DrawRouteCameraScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "Engine/Input/Input.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include <algorithm>
#include <cmath>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(DrawRouteCameraScript)

DrawRouteCameraScript* DrawRouteCameraScript::sInstance_ = nullptr;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
}

DrawRouteCameraScript::DrawRouteCameraScript()
    : ScriptComponent("DrawRouteCameraScript") {
}

DrawRouteCameraScript::~DrawRouteCameraScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
}

void DrawRouteCameraScript::Awake() {
    sInstance_ = this;
    mode_ = Mode::AutoOrbit;
    orbitTimer_ = kZero;
    currentPos_ = { kZero, kDrawCamBaseHeight, kZero };
    currentRot_ = { kZero, kZero, kZero };
}

void DrawRouteCameraScript::Start() {
    ResolveRouteManager();
}

void DrawRouteCameraScript::OnUpdate() {
    if (!routeMgr_) {
        ResolveRouteManager();
    }
}

void DrawRouteCameraScript::ResolveRouteManager() {
    if (routeMgr_) return;

    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene && scene->GetDirector()) {
        routeMgr_ = scene->GetDirector()->GetScript<RouteManagerScript>();
    }
}

void DrawRouteCameraScript::ResetForArea(RouteManagerScript* routeMgr) {
    if (routeMgr) {
        routeMgr_ = routeMgr;
    } else if (!routeMgr_) {
        ResolveRouteManager();
    }

    mode_ = Mode::AutoOrbit;
    orbitTimer_ = kZero;
    UpdateAutoOrbit(true);
}

void DrawRouteCameraScript::ToggleMode() {
    if (mode_ == Mode::AutoOrbit) {
        // 現在の自動見回し位置・回転をそのまま引き継いで自由操作開始
        mode_ = Mode::FreeRoam;
    } else {
        mode_ = Mode::AutoOrbit;
    }
}

void DrawRouteCameraScript::UpdateCamera(bool isMouseInGameView, bool allowDragRotate) {
    if (!routeMgr_) {
        ResolveRouteManager();
    }

    if (mode_ == Mode::AutoOrbit) {
        UpdateAutoOrbit(false);
    } else if (isMouseInGameView) {
        UpdateFreeRoam(allowDragRotate);
    }
}

void DrawRouteCameraScript::UpdateAutoOrbit(bool pauseOrbit) {
    if (!routeMgr_) return;

    if (!pauseOrbit) {
        orbitTimer_ += kDrawCamSwingSpeed;
    }

    float startZ = routeMgr_->GetCurrentAreaStartZ();
    float goalZ = routeMgr_->GetCurrentAreaGoalZ();
    float midZ = (startZ + goalZ) * kHalf;

    // スタート側（-Z）基準で左右 ±42度 の扇状パノラマ軌道（手前=スタート/奥=ゴールの空間認識を維持）
    float swingAngle = std::sin(orbitTimer_) * kDrawCamMaxSwingAngle;
    Vector3 lookTarget = {
        kZero,
        kDrawCamLookY,
        midZ + std::sin(orbitTimer_ * kLookSlideFreqRatio) * kDrawCamLookZSlideAmp
    };

    Vector3 camPos = {
        lookTarget.x + std::sin(swingAngle) * kDrawCamOrbitRadius,
        kDrawCamBaseHeight + std::cos(orbitTimer_ * kHeightWaveFreqRatio) * kDrawCamHeightAmp,
        lookTarget.z - std::cos(swingAngle) * kDrawCamOrbitRadius
    };

    Vector3 toTarget = {
        lookTarget.x - camPos.x,
        lookTarget.y - camPos.y,
        lookTarget.z - camPos.z
    };
    float distXZ = std::sqrt(toTarget.x * toTarget.x + toTarget.z * toTarget.z);
    float yaw = std::atan2(toTarget.x, toTarget.z);
    float pitch = -std::atan2(toTarget.y, (distXZ > kEpsilon) ? distXZ : kEpsilon);

    currentPos_ = camPos;
    currentRot_ = { pitch, yaw, kZero };
    ApplyToActiveCamera();
}

void DrawRouteCameraScript::UpdateFreeRoam(bool allowDragRotate) {
    auto* input = InputResource::GetInput();
    if (!input || !routeMgr_) return;

    // 1. 左ドラッグによる視点の自由旋回（UIパネル外のみ）
    if (allowDragRotate && input->MousePress(kDragRotateMouseButton)) {
        float dx = input->GetMouseDeltaX();
        float dy = input->GetMouseDeltaY();
        currentRot_.y += dx * kFreeCamRotateSensitivity;
        currentRot_.x = std::clamp(
            currentRot_.x + dy * kFreeCamRotateSensitivity,
            kFreeCamMinPitch,
            kFreeCamMaxPitch
        );
    }

    // 2. WASD / 矢印キーによるカメラ水平移動（現在のカメラ向き基準）
    float forwardInput = kZero;
    float rightInput = kZero;
    if (input->Press(DIK_W) || input->Press(DIK_UP)) {
        forwardInput += kOne;
    }
    if (input->Press(DIK_S) || input->Press(DIK_DOWN)) {
        forwardInput -= kOne;
    }
    if (input->Press(DIK_D) || input->Press(DIK_RIGHT)) {
        rightInput += kOne;
    }
    if (input->Press(DIK_A) || input->Press(DIK_LEFT)) {
        rightInput -= kOne;
    }

    float inputLen = std::sqrt(forwardInput * forwardInput + rightInput * rightInput);
    if (inputLen > kEpsilon) {
        forwardInput /= inputLen;
        rightInput /= inputLen;

        float yaw = currentRot_.y;
        float fwdX = std::sin(yaw);
        float fwdZ = std::cos(yaw);
        float rightX = std::cos(yaw);
        float rightZ = -std::sin(yaw);

        currentPos_.x += (fwdX * forwardInput + rightX * rightInput) * kFreeCamMoveSpeed;
        currentPos_.z += (fwdZ * forwardInput + rightZ * rightInput) * kFreeCamMoveSpeed;
    }

    // 3. Q / E キー および マウスホイールによる高度上下・ズーム
    if (input->Press(DIK_E)) {
        currentPos_.y += kFreeCamVerticalSpeed;
    }
    if (input->Press(DIK_Q)) {
        currentPos_.y -= kFreeCamVerticalSpeed;
    }
    if (allowDragRotate) {
        float wheel = input->GetMouseWheel();
        if (std::abs(wheel) > kEpsilon) {
            // ホイール上転（正）で近づく（下降ズームイン）、下転（負）で遠ざかる（上昇ズームアウト）
            currentPos_.y -= wheel * kFreeCamWheelSpeed;
        }
    }

    // 4. マップを見失わないための安全範囲クランプ
    float startZ = routeMgr_->GetCurrentAreaStartZ();
    float goalZ = routeMgr_->GetCurrentAreaGoalZ();
    currentPos_.x = std::clamp(currentPos_.x, -kFreeCamBoundX, kFreeCamBoundX);
    currentPos_.y = std::clamp(currentPos_.y, kFreeCamMinHeight, kFreeCamMaxHeight);
    currentPos_.z = std::clamp(currentPos_.z, startZ - kFreeCamBoundZMargin, goalZ + kFreeCamBoundZMargin);

    ApplyToActiveCamera();
}

void DrawRouteCameraScript::ApplyToActiveCamera() const {
    if (auto* cameraMgr = CameraResource::GetCameraManager()) {
        if (BaseCamera* camera = cameraMgr->GetActiveCamera()) {
            camera->SetPosition(currentPos_);
            camera->SetRotation(currentRot_);
            // 同一フレーム内の 3D 上空タグ投影・ホバー判定が前フレームの古い行列を参照しないよう即時同期する
            camera->Update();
        }
    }
}

void DrawRouteCameraScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.35f, 0.85f, 1.0f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【DrawRoute カメラ制御】");
    ImGui::Separator();

    const char* modeLabel = (mode_ == Mode::AutoOrbit) ? "自動パノラマ見回し (AutoOrbit)" : "自由操作カメラ (FreeRoam)";
    ImGui::Text("モード: %s", modeLabel);
    ImGui::Text("座標: (%.1f, %.1f, %.1f)", currentPos_.x, currentPos_.y, currentPos_.z);
    ImGui::Text("回転: (%.2f, %.2f, %.2f)", currentRot_.x, currentRot_.y, currentRot_.z);

    if (ImGui::Button("カメラモード切替 (C)##ToggleDrawCamMode")) {
        ToggleMode();
    }
    ImGui::SameLine();
    if (ImGui::Button("視点リセット##ResetDrawCam")) {
        ResetForArea();
    }
#endif
}
