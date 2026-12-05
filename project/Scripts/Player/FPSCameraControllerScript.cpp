#include "Scripts/Player/FPSCameraControllerScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteCameraScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/Components/CameraComponent.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Input/Input.h"
#include "Engine/Base/BaseResource.h"
#include "Editor/Viewport/GameViewWindow.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(FPSCameraControllerScript)

FPSCameraControllerScript::FPSCameraControllerScript()
    : ScriptComponent("FPSCameraControllerScript") {
}

FPSCameraControllerScript::~FPSCameraControllerScript() {
    UpdateCursorLock(false);
}

void FPSCameraControllerScript::Awake() {
    worldAimYaw_ = 0.0f;
    worldAimPitch_ = 0.0f;
    playStartBaseYaw_ = 0.0f;
    hasInitializedWorldAim_ = false;
    shakeTimer_ = 0;
    deathCinematicProgress_ = 0.0f;
}

void FPSCameraControllerScript::Start() {
}

void FPSCameraControllerScript::OnUpdate() {
    if (!owner_) return;

    // プレイヤーの取得
    if (!targetObject_) {
        auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
        if (scene) {
            for (const auto& obj : scene->GetGameObjects()) {
                if (obj && (obj->GetName() == "Player" || obj->GetComponent<PlayerControllerScript>())) {
                    targetObject_ = obj.get();
                    targetUUID_ = obj->GetUUID();
                    break;
                }
            }
        }
    }

    if (!targetObject_) return;

    // プレイヤーの向きを取得
    Vector3 playerPos = targetObject_->GetPosition();
    Vector3 tangent = { 0.0f, 0.0f, 1.0f };
    if (auto* playerScript = targetObject_->GetComponent<PlayerControllerScript>()) {
        tangent = playerScript->GetDirection();
    }

    UpdateFollow(playerPos, tangent);
}

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr float kDeathCinematicEpsilon = 0.001f;
    constexpr float kRandCenterOffset = 0.5f;      // 乱数の中心化オフセット
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kTwoPi = kPi * 2.0f;
    constexpr float kNormalizedCenterScale = 0.5f; // 画面半分スケール係数
    constexpr float kInspectorHeightDragSpeed = 0.02f;
    constexpr float kInspectorMinHeight = -1.0f;
    constexpr float kInspectorMaxHeight = 3.0f;
    constexpr int kMaxCursorCounterSteps = 32;
    constexpr int kCursorVisibleCount = 0;
    constexpr int kCursorHiddenCount = -1;

    // Win32 の ShowCursor 表示カウンタを常に 0（表示）または -1（非表示）へ正規化
    void NormalizeCursorVisibility(bool visible) {
        const int targetCount = visible ? kCursorVisibleCount : kCursorHiddenCount;
        int currentCount = ShowCursor(visible ? TRUE : FALSE);
        for (int i = 0; i < kMaxCursorCounterSteps && currentCount != targetCount; ++i) {
            if (currentCount < targetCount) {
                currentCount = ShowCursor(TRUE);
            } else {
                currentCount = ShowCursor(FALSE);
            }
        }
    }

    float NormalizeAngleRad(float angle) {
        while (angle > kPi) angle -= kTwoPi;
        while (angle < -kPi) angle += kTwoPi;
        return angle;
    }

    float ComputeHorizontalYaw(const Vector3& dir) {
        const float horizLenSq = dir.x * dir.x + dir.z * dir.z;
        if (horizLenSq <= kEpsilon * kEpsilon) {
            return kZero;
        }
        return NormalizeAngleRad(std::atan2(dir.x, dir.z));
    }

    Vector3 ComputeAimForward(float pitch, float yaw) {
        const float cosPitch = std::cos(pitch);
        return {
            std::sin(yaw) * cosPitch,
            -std::sin(pitch),
            std::cos(yaw) * cosPitch
        };
    }
}

void FPSCameraControllerScript::UpdateAimAngles(const Vector3& tangent, bool isMelting, bool isAutoMoving) {
    if (!isMelting && isAutoMoving) {
        if (!hasInitializedWorldAim_) {
            const float initialYaw = ComputeHorizontalYaw(tangent);
            worldAimYaw_ = initialYaw;
            worldAimPitch_ = kZero;
            playStartBaseYaw_ = initialYaw;
            hasInitializedWorldAim_ = true;
        }

        auto* input = InputResource::GetInput();
        if (!enableMouseTracking_ || !input) return;

        if (useDirectAim_) {
            const float deltaX = input->GetMouseDeltaX();
            const float deltaY = input->GetMouseDeltaY();
            worldAimYaw_ = NormalizeAngleRad(worldAimYaw_ + deltaX * mouseSensitivity_);
            worldAimPitch_ = std::clamp(worldAimPitch_ + deltaY * mouseSensitivity_, -kMaxPitchLimit, kMaxPitchLimit);
            return;
        }

        const Vector2 viewSize = GameViewWindow::GetGameViewSize();
        const Vector2 mousePos = GameViewWindow::GetMousePosition();
        if (viewSize.x <= kZero || viewSize.y <= kZero) return;

        const float halfW = viewSize.x * kNormalizedCenterScale;
        const float halfH = viewSize.y * kNormalizedCenterScale;
        const float nx = std::clamp((mousePos.x - halfW) / halfW, -kOne, kOne);
        const float ny = std::clamp((mousePos.y - halfH) / halfH, -kOne, kOne);

        const float curvedX = ((nx >= kZero) ? kOne : -kOne) * std::pow(std::abs(nx), kAimCurveExponent);
        const float targetYaw = NormalizeAngleRad(playStartBaseYaw_ + curvedX * kCameraYawLimitHalf);
        const float curvedY = ((ny >= kZero) ? kOne : -kOne) * std::pow(std::abs(ny), kAimCurveExponent);
        const float targetPitch = curvedY * kCameraPitchLimit;

        const float yawDiff = NormalizeAngleRad(targetYaw - worldAimYaw_);
        worldAimYaw_ = NormalizeAngleRad(worldAimYaw_ + yawDiff * kMouseTrackSmoothSpeed);
        worldAimPitch_ += (targetPitch - worldAimPitch_) * kMouseTrackSmoothSpeed;
        return;
    }

    if (!isMelting) {
        // カウントダウン・走行開始待機中はスタート進行方向へ整列
        const float startYaw = ComputeHorizontalYaw(tangent);
        worldAimYaw_ = startYaw;
        worldAimPitch_ = kZero;
        playStartBaseYaw_ = startYaw;
        hasInitializedWorldAim_ = false;
    }
}

void FPSCameraControllerScript::ApplyDeathCinematicCamera(
    const Vector3& targetPos,
    const Vector3& tangent,
    const Vector3& normalCamPos,
    const Vector3& normalLookAt,
    Vector3& inOutCamPos,
    Vector3& inOutLookAt) const {
    const float t = deathCinematicProgress_;

    Vector3 rightVec = { tangent.z, kZero, -tangent.x };
    const float rightLen = std::sqrt(rightVec.x * rightVec.x + rightVec.z * rightVec.z);
    if (rightLen > kEpsilon) {
        rightVec.x /= rightLen;
        rightVec.z /= rightLen;
    } else {
        rightVec = { kOne, kZero, kZero };
    }

    const Vector3 frontCamPos = {
        targetPos.x + tangent.x * kDeathCameraFrontDist,
        targetPos.y + kDeathCameraFrontHeight,
        targetPos.z + tangent.z * kDeathCameraFrontDist
    };
    const float sideArc = std::sin(t * kPi) * kDeathCameraSideSwing;

    inOutCamPos = {
        normalCamPos.x + (frontCamPos.x - normalCamPos.x) * t + rightVec.x * sideArc,
        normalCamPos.y + (frontCamPos.y - normalCamPos.y) * t,
        normalCamPos.z + (frontCamPos.z - normalCamPos.z) * t + rightVec.z * sideArc
    };

    const Vector3 deathLookAt = {
        targetPos.x,
        targetPos.y + kDeathTargetCenterHeight,
        targetPos.z
    };
    inOutLookAt = {
        normalLookAt.x + (deathLookAt.x - normalLookAt.x) * t,
        normalLookAt.y + (deathLookAt.y - normalLookAt.y) * t,
        normalLookAt.z + (deathLookAt.z - normalLookAt.z) * t
    };
}

// 独立ワールド空間エイム（マウス相対移動）および死亡シネマティックカメラの追従更新
void FPSCameraControllerScript::UpdateFollow(const Vector3& targetPos, const Vector3& tangent) {
    // 1. プレイヤーの状態確認（死亡溶解中か、走行戦闘中か）
    bool isMelting = false;
    bool isAutoMoving = false;
    if (targetObject_) {
        if (auto* playerHealth = targetObject_->GetComponent<PlayerHealthScript>()) {
            isMelting = playerHealth->IsMelting();
        }
        if (auto* playerScript = targetObject_->GetComponent<PlayerControllerScript>()) {
            isAutoMoving = playerScript->IsAutoMoving();
        }
    }

    if (isMelting) {
        deathCinematicProgress_ += (kOne - deathCinematicProgress_) * kDeathCameraLerpSpeed;
    } else {
        deathCinematicProgress_ = kZero;
    }

    // 2. フェーズに応じた制御切替（DrawRoute / エリアクリア / レベルアップ選択中）
    bool isClearing = false;
    bool isDrawRoute = false;
    bool isCountdown = false;
    bool isLevelUpChoosing = false;
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        isClearing = areaClear->IsClearing();
    }
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        const auto phase = phaseCtrl->GetCurrentPhase();
        isDrawRoute = (phase == GamePhaseControllerScript::Phase::DrawRoute);
        isCountdown = (phase == GamePhaseControllerScript::Phase::Countdown);
        isLevelUpChoosing = phaseCtrl->IsLevelUpChoosing();
    }

    if (isDrawRoute) {
        UpdateCursorLock(false);
        hasInitializedWorldAim_ = false;
        if (auto* drawCam = DrawRouteCameraScript::GetInstance()) {
            owner_->SetPosition(drawCam->GetCameraPosition());
            owner_->SetRotate(drawCam->GetCameraRotation());
        }
        return;
    }

    if (isClearing) {
        UpdateCursorLock(false);
        hasInitializedWorldAim_ = false;
        if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
            owner_->SetPosition(areaClear->GetCameraPosition());
            owner_->SetRotate(areaClear->GetCameraRotation());
        }
        return;
    }

    if (isLevelUpChoosing) {
        UpdateCursorLock(false);
        return;
    }

    UpdateCursorLock(!isMelting && (isAutoMoving || isCountdown) && useDirectAim_);
    UpdateAimAngles(tangent, isMelting, isAutoMoving);

    // 3. 一人称カメラ座標および注視点の算出
    const Vector3 normalCamPos = { targetPos.x, targetPos.y + cameraUpHeight_, targetPos.z };
    const Vector3 aimForward = ComputeAimForward(worldAimPitch_, worldAimYaw_);
    const Vector3 normalLookAt = {
        normalCamPos.x + aimForward.x * kCameraLookAhead,
        normalCamPos.y + aimForward.y * kCameraLookAhead,
        normalCamPos.z + aimForward.z * kCameraLookAhead
    };

    Vector3 camPos = normalCamPos;
    Vector3 lookAtTarget = normalLookAt;
    if (deathCinematicProgress_ > kDeathCinematicEpsilon) {
        ApplyDeathCinematicCamera(targetPos, tangent, normalCamPos, normalLookAt, camPos, lookAtTarget);
    }

    // 4. 被弾シェイク演出
    if (shakeTimer_ > 0) {
        shakeTimer_--;
        const float rx = (static_cast<float>(rand()) / RAND_MAX - kRandCenterOffset) * kShakeIntensity;
        const float ry = (static_cast<float>(rand()) / RAND_MAX - kRandCenterOffset) * kShakeIntensity;
        camPos.x += rx;
        camPos.y += ry;
    }

    owner_->SetPosition(camPos);

    // 5. カメラ回転の確定
    if (deathCinematicProgress_ > kDeathCinematicEpsilon) {
        const Vector3 lookDir = {
            lookAtTarget.x - camPos.x,
            lookAtTarget.y - camPos.y,
            lookAtTarget.z - camPos.z
        };
        const float distXZ = std::sqrt(lookDir.x * lookDir.x + lookDir.z * lookDir.z);
        const float yaw = std::atan2(lookDir.x, lookDir.z);
        const float pitch = -std::atan2(lookDir.y, distXZ > kEpsilon ? distXZ : kEpsilon);
        owner_->SetRotate({ pitch, yaw, kZero });
    } else {
        owner_->SetRotate({ worldAimPitch_, worldAimYaw_, kZero });
    }

    // 6. 同一フレーム内の射撃レイ計算向けにカメラ行列を即時同期
    if (auto* camComp = owner_->GetComponent<CameraComponent>()) {
        camComp->Update();
    }
}

void FPSCameraControllerScript::TriggerShake() {
    shakeTimer_ = kShakeDuration;
}

void FPSCameraControllerScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.3f, 0.8f, 1.0f, 1.0f };
    ImGui::TextColored(kHeaderColor, "【FPSカメラ制御設定】");
    ImGui::Separator();

    ImGui::Checkbox("ダイレクトエイム ##UseDirectAim", &useDirectAim_);
    ImGui::DragFloat(
        "カメラ目線高さ(自機中心から)##CameraUpHeight",
        &cameraUpHeight_, kInspectorHeightDragSpeed, kInspectorMinHeight, kInspectorMaxHeight, "%.2f m");
    ImGui::SliderFloat("マウス感度##MouseSensitivity", &mouseSensitivity_, kMinMouseSensitivity, kMaxMouseSensitivity, "%.4f");
    ImGui::Checkbox("マウス視線連動##EnableMouseTrack", &enableMouseTracking_);
    ImGui::Text("ワールド視線Yaw (ルート非連動): %.3f rad", worldAimYaw_);
    ImGui::Text("ワールド視線Pitch (ルート非連動): %.3f rad", worldAimPitch_);
    if (ImGui::Button("テストシェイク発生##TriggerShake")) {
        TriggerShake();
    }
#endif
}

void FPSCameraControllerScript::UpdateCursorLock(bool shouldLock) {
    if (shouldLock) {
        // カーソル非表示化（Win32 表示カウンタを確実に -1 へ正規化）
        if (!isCursorLocked_) {
            NormalizeCursorVisibility(false);
            isCursorLocked_ = true;
        }

#ifdef _USEIMGUI
        // ImGui によるカーソル再描画を確実に防ぐため、毎フレーム非表示カーソルを指定
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
#endif

        // 自ウィンドウがアクティブな場合のみマウスカーソルを画面中央へ固定
        HWND activeHwnd = GetForegroundWindow();
        HWND appHwnd = nullptr;
        if (auto* engine = Zuizui::GetInstance()) {
            if (auto* win = engine->GetWindow()) {
                appHwnd = win->GetHWND();
            }
        }

        if (activeHwnd && appHwnd && activeHwnd == appHwnd) {
            Vector2 viewPosMin = GameViewWindow::GetGameViewPosMin();
            Vector2 viewSize = GameViewWindow::GetGameViewSize();
            if (viewSize.x > 0.0f && viewSize.y > 0.0f) {
                constexpr float kCenterRatio = 0.5f;
                POINT centerPt{};
#ifdef _USEIMGUI
                centerPt.x = static_cast<LONG>(viewPosMin.x + viewSize.x * kCenterRatio);
                centerPt.y = static_cast<LONG>(viewPosMin.y + viewSize.y * kCenterRatio);
#else
                centerPt.x = static_cast<LONG>(viewSize.x * kCenterRatio);
                centerPt.y = static_cast<LONG>(viewSize.y * kCenterRatio);
                ClientToScreen(appHwnd, &centerPt);
#endif
                SetCursorPos(centerPt.x, centerPt.y);
            }
        }
    } else {
        // カーソル再表示・固定解除（Win32 表示カウンタを 0 へ正規化）
        if (isCursorLocked_) {
            NormalizeCursorVisibility(true);
            isCursorLocked_ = false;
        }
    }
}
