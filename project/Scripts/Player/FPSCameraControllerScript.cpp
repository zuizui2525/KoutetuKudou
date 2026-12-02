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
#include "Engine/Debug/GameViewWindow.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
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
    constexpr float kPi = 3.1415926535f;
    constexpr float kTwoPi = 6.283185307f;
    constexpr float kNormalizedCenterScale = 0.5f; // 画面半分スケール係数
    constexpr float kInspectorHeightDragSpeed = 0.02f;
    constexpr float kInspectorMinHeight = -1.0f;
    constexpr float kInspectorMaxHeight = 3.0f;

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

/// <summary>
/// 自機の位置に追従しつつ、ルートカーブに影響されない独立ワールド空間エイムでカメラを更新します。
/// 【APEXスタイル】マウスの相対移動量 (Delta) のみで360度ダイレクト旋回し、
/// 走行ルートの曲がりによる照準ズレを完全に排除します。
/// </summary>
void FPSCameraControllerScript::UpdateFollow(const Vector3& targetPos, const Vector3& tangent) {
    auto* input = InputResource::GetInput();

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
    bool isLevelUpChoosing = false;
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        isClearing = areaClear->IsClearing();
    }
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        isDrawRoute = (phaseCtrl->GetCurrentPhase() == GamePhaseControllerScript::Phase::DrawRoute);
        isLevelUpChoosing = phaseCtrl->IsLevelUpChoosing();
    }

    if (isDrawRoute) {
        UpdateCursorLock(false);
        hasInitializedWorldAim_ = false;
        // ルート手書きフェーズ中は DrawRouteCameraScript が算出した展望／自由カメラ座標・回転を owner_ へ同期
        if (auto* drawCam = DrawRouteCameraScript::GetInstance()) {
            owner_->SetPosition(drawCam->GetCameraPosition());
            owner_->SetRotate(drawCam->GetCameraRotation());
        }
        return;
    }

    if (isClearing) {
        UpdateCursorLock(false);
        hasInitializedWorldAim_ = false;
        // エリアクリア演出中は AreaClearCinematicScript が算出したシネマティックカメラ座標・回転を owner_ へ確実に反映
        if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
            owner_->SetPosition(areaClear->GetCameraPosition());
            owner_->SetRotate(areaClear->GetCameraRotation());
        }
        return;
    }

    if (isLevelUpChoosing) {
        // レベルアップ3択カード選択中はカーソルロックのみ解除し、現在のワールド視線角を保持
        UpdateCursorLock(false);
        return;
    }

    const bool isPlaying = (!isMelting && isAutoMoving && useDirectAim_);
    UpdateCursorLock(isPlaying);

    // 3. ワールド基準エイム角の初期化＆マウス入力反映（ルート接線の変化は一切加算しない）
    if (!isMelting && isAutoMoving) {
        if (!hasInitializedWorldAim_) {
            const float initialYaw = ComputeHorizontalYaw(tangent);
            worldAimYaw_ = initialYaw;
            worldAimPitch_ = kZero;
            playStartBaseYaw_ = initialYaw;
            hasInitializedWorldAim_ = true;
        }

        if (enableMouseTracking_ && input) {
            if (useDirectAim_) {
                // マウス移動デルタのみで独立ワールド空間の Yaw / Pitch を更新
                const float deltaX = input->GetMouseDeltaX();
                const float deltaY = input->GetMouseDeltaY();

                worldAimYaw_ = NormalizeAngleRad(worldAimYaw_ + deltaX * mouseSensitivity_);
                worldAimPitch_ = std::clamp(worldAimPitch_ + deltaY * mouseSensitivity_, -kMaxPitchLimit, kMaxPitchLimit);
            } else {
                // 画面端カーソル追従モード（走行開始時の基準向きに対して操作）
                Vector2 viewSize = GameViewWindow::GetGameViewSize();
                Vector2 mousePos = GameViewWindow::GetMousePosition();

                if (viewSize.x > kZero && viewSize.y > kZero) {
                    const float halfW = viewSize.x * kNormalizedCenterScale;
                    const float halfH = viewSize.y * kNormalizedCenterScale;
                    const float nx = std::clamp((mousePos.x - halfW) / halfW, -kOne, kOne);
                    const float ny = std::clamp((mousePos.y - halfH) / halfH, -kOne, kOne);

                    const float signX = (nx >= kZero) ? kOne : -kOne;
                    const float curvedX = signX * std::pow(std::abs(nx), kAimCurveExponent);
                    const float targetYaw = NormalizeAngleRad(playStartBaseYaw_ + curvedX * kCameraYawLimitHalf);

                    const float signY = (ny >= kZero) ? kOne : -kOne;
                    const float curvedY = signY * std::pow(std::abs(ny), kAimCurveExponent);
                    const float targetPitch = curvedY * kCameraPitchLimit;

                    const float yawDiff = NormalizeAngleRad(targetYaw - worldAimYaw_);
                    worldAimYaw_ = NormalizeAngleRad(worldAimYaw_ + yawDiff * kMouseTrackSmoothSpeed);
                    worldAimPitch_ += (targetPitch - worldAimPitch_) * kMouseTrackSmoothSpeed;
                }
            }
        }
    } else if (!isMelting) {
        // カウントダウン・走行開始待機中はスタート進行方向へ整列させておき、走行開始と同時にそのままエイム開始
        const float startYaw = ComputeHorizontalYaw(tangent);
        worldAimYaw_ = startYaw;
        worldAimPitch_ = kZero;
        playStartBaseYaw_ = startYaw;
        hasInitializedWorldAim_ = false;
    }

    // 4. 通常時の一人称カメラ座標および現在ワールド視線ベースの注視点
    const Vector3 normalCamPos = { targetPos.x, targetPos.y + cameraUpHeight_, targetPos.z };
    const Vector3 aimForward = ComputeAimForward(worldAimPitch_, worldAimYaw_);
    const Vector3 normalLookAt = {
        normalCamPos.x + aimForward.x * kCameraLookAhead,
        normalCamPos.y + aimForward.y * kCameraLookAhead,
        normalCamPos.z + aimForward.z * kCameraLookAhead
    };

    Vector3 camPos = normalCamPos;
    Vector3 lookAtTarget = normalLookAt;

    // 5. 死亡シネマティックカメラの算出（円弧状に回り込んで正面から自機を注視）
    if (deathCinematicProgress_ > kDeathCinematicEpsilon) {
        const float t = deathCinematicProgress_;

        // 進行方向の右方向ベクトル (XZ平面)
        Vector3 rightVec = { tangent.z, kZero, -tangent.x };
        const float rightLen = std::sqrt(rightVec.x * rightVec.x + rightVec.z * rightVec.z);
        if (rightLen > kEpsilon) {
            rightVec.x /= rightLen;
            rightVec.z /= rightLen;
        } else {
            rightVec = { kOne, kZero, kZero };
        }

        // 正面カメラの目標座標 (自機前方 + 目線の高さ)
        const Vector3 frontCamPos = {
            targetPos.x + tangent.x * kDeathCameraFrontDist,
            targetPos.y + kDeathCameraFrontHeight,
            targetPos.z + tangent.z * kDeathCameraFrontDist
        };

        // 自機の側方を円弧状に回り込むアーク膨らみ
        const float sideArc = std::sin(t * kPi) * kDeathCameraSideSwing;

        camPos = {
            normalCamPos.x + (frontCamPos.x - normalCamPos.x) * t + rightVec.x * sideArc,
            normalCamPos.y + (frontCamPos.y - normalCamPos.y) * t,
            normalCamPos.z + (frontCamPos.z - normalCamPos.z) * t + rightVec.z * sideArc
        };

        // 死亡シネマティック時の注視目標点（自機中心）
        const Vector3 deathLookAt = {
            targetPos.x,
            targetPos.y + kDeathTargetCenterHeight,
            targetPos.z
        };

        lookAtTarget = {
            normalLookAt.x + (deathLookAt.x - normalLookAt.x) * t,
            normalLookAt.y + (deathLookAt.y - normalLookAt.y) * t,
            normalLookAt.z + (deathLookAt.z - normalLookAt.z) * t
        };
    }

    // 6. 被弾シェイク演出
    if (shakeTimer_ > 0) {
        shakeTimer_--;
        const float rx = (static_cast<float>(rand()) / RAND_MAX - kRandCenterOffset) * kShakeIntensity;
        const float ry = (static_cast<float>(rand()) / RAND_MAX - kRandCenterOffset) * kShakeIntensity;
        camPos.x += rx;
        camPos.y += ry;
    }

    owner_->SetPosition(camPos);

    // 7. カメラ回転の確定（通常時は独立ワールドエイム角を直接適用、死亡演出中のみ補間注視方向から算出）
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

    // 8. 同一フレーム内の射撃レイ計算が1フレーム古いビュー行列を参照しないよう、カメラ行列を即時同期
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
    ImGui::DragFloat("カメラ目線高さ(自機中心から)##CameraUpHeight", &cameraUpHeight_, kInspectorHeightDragSpeed, kInspectorMinHeight, kInspectorMaxHeight, "%.2f m");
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
        // カーソル非表示化（重複呼び出し防止）
        if (!isCursorLocked_) {
            ShowCursor(FALSE);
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
        // カーソル再表示・固定解除
        if (isCursorLocked_) {
            ShowCursor(TRUE);
            isCursorLocked_ = false;
        }
    }
}
