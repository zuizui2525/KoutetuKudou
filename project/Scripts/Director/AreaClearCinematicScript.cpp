#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Zuizui.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Debug/SceneHierarchy.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(AreaClearCinematicScript)

AreaClearCinematicScript* AreaClearCinematicScript::sInstance_ = nullptr;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kDeltaTime = 1.0f / 60.0f;
    constexpr float kSmoothStepThree = 3.0f;
    constexpr float kSmoothStepTwo = 2.0f;

    constexpr Vector3 kGoldenFlashRgb = { 1.0f, 0.92f, 0.55f };
    constexpr Vector4 kBannerBgColor = { 10.0f / 255.0f, 15.0f / 255.0f, 25.0f / 255.0f, 0.88f };
    constexpr Vector4 kMainTextGoldColor = { 1.0f, 0.88f, 0.20f, 1.0f };
    constexpr Vector3 kSubTextCyanRgb = { 0.4f, 0.9f, 1.0f };
}

AreaClearCinematicScript::AreaClearCinematicScript()
    : ScriptComponent("AreaClearCinematicScript") {
}

AreaClearCinematicScript::~AreaClearCinematicScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
    blackFadeSprite_.reset();
    subTextGen_.reset();
    subTextObj_.reset();
    mainTextGen_.reset();
    mainTextObj_.reset();
    bannerSprite_.reset();
    flashSprite_.reset();
}

void AreaClearCinematicScript::Awake() {
    sInstance_ = this;
    Reset();
}

void AreaClearCinematicScript::Start() {
    Ensure2DObjects();
}

void AreaClearCinematicScript::OnUpdate() {
}

void AreaClearCinematicScript::Reset() {
    isClearing_ = false;
    timer_ = 0;
    flashAlpha_ = kZero;
    blackFadeAlpha_ = kZero;
}

void AreaClearCinematicScript::Ensure2DObjects() {
    if (is2DInitialized_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    flashSprite_ = std::make_unique<SpriteObject>();
    flashSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(flashSprite_.get());
    flashSprite_->SetSize(kRenderWidth, kRenderHeight);

    bannerSprite_ = std::make_unique<SpriteObject>();
    bannerSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(bannerSprite_.get());
    bannerSprite_->SetSize(kBannerWidth, kBannerHeight);

    mainTextObj_ = std::make_unique<TextObject2D>();
    mainTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(mainTextObj_.get());
    mainTextGen_ = std::make_unique<TextTextureGenerator>();

    subTextObj_ = std::make_unique<TextObject2D>();
    subTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(subTextObj_.get());
    subTextGen_ = std::make_unique<TextTextureGenerator>();

    blackFadeSprite_ = std::make_unique<SpriteObject>();
    blackFadeSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(blackFadeSprite_.get());
    blackFadeSprite_->SetSize(kRenderWidth, kRenderHeight);
    blackFadeSprite_->GetMaterialData()->color = { kZero, kZero, kZero, kZero };

    is2DInitialized_ = true;
}

void AreaClearCinematicScript::StartCinematic(
    PlayerControllerScript* playerScript,
    const Vector3& goalPlayerPos,
    const Vector3& goalPlayerDir,
    int currentArea,
    int maxAreas,
    float fallbackMoveSpeed) {

    playerScript_ = playerScript;
    goalPlayerPos_ = goalPlayerPos;
    goalPlayerDir_ = goalPlayerDir;
    currentArea_ = currentArea;
    maxAreas_ = maxAreas;
    fallbackMoveSpeed_ = fallbackMoveSpeed;

    isClearing_ = true;
    timer_ = 0;
    flashAlpha_ = kInitialFlashAlpha;
    blackFadeAlpha_ = kZero;

    // ゴール到達時のカメラ現在位置を取得（第1幕のスムーズ後退開始座標）
    if (auto* cameraMgr = CameraResource::GetCameraManager()) {
        if (BaseCamera* camera = cameraMgr->GetActiveCamera()) {
            initialCamPos_ = camera->GetPosition();
            currentCamPos_ = camera->GetPosition();
            currentCamRot_ = camera->GetRotation();
        }
    }

    // 自機の右基底ベクトル（横オフセット用）
    Vector3 rightVec = { -goalPlayerDir_.z, kZero, goalPlayerDir_.x };
    float rightLen = std::sqrt(rightVec.x * rightVec.x + rightVec.z * rightVec.z);
    if (rightLen > kEpsilon) {
        rightVec.x /= rightLen;
        rightVec.z /= rightLen;
    }

    // 背後見送りカメラの位置を確定（自機後方 kSendoffCamBackDist、見上げる低さ kSendoffCamHeight）
    sendoffCamPos_ = {
        goalPlayerPos_.x - goalPlayerDir_.x * kSendoffCamBackDist + rightVec.x * kSendoffCamSideOffset,
        kSendoffCamHeight,
        goalPlayerPos_.z - goalPlayerDir_.z * kSendoffCamBackDist + rightVec.z * kSendoffCamSideOffset
    };

    // 祝砲GPUスパークを自機左右上空へ炸裂
    if (auto effectMgr = EffectManager::GetInstance()) {
        Vector3 leftSparkPos = {
            goalPlayerPos_.x - kGoalSparkOffsetX,
            goalPlayerPos_.y + kGoalSparkOffsetY,
            goalPlayerPos_.z + kGoalSparkOffsetZ
        };
        Vector3 rightSparkPos = {
            goalPlayerPos_.x + kGoalSparkOffsetX,
            goalPlayerPos_.y + kGoalSparkOffsetY,
            goalPlayerPos_.z + kGoalSparkOffsetZ
        };
        effectMgr->PlayGPUEffect(leftSparkPos, kGoalSparkCount);
        effectMgr->PlayGPUEffect(rightSparkPos, kGoalSparkCount);
    }
}

bool AreaClearCinematicScript::UpdateCinematic() {
    if (!isClearing_) {
        return false;
    }

    timer_++;

    Vector3 curCamPos = sendoffCamPos_;
    Vector3 currentTargetLookPos = goalPlayerPos_;

    // --- 第1幕: カメラが一人称視点から自機斜め後方へスムーズに後退・回り込み ---
    if (timer_ < kCameraPullBackDuration) {
        float camT = static_cast<float>(timer_) / static_cast<float>(kCameraPullBackDuration);
        float smoothT = camT * camT * (kSmoothStepThree - kSmoothStepTwo * camT);

        curCamPos = {
            initialCamPos_.x + (sendoffCamPos_.x - initialCamPos_.x) * smoothT,
            initialCamPos_.y + (sendoffCamPos_.y - initialCamPos_.y) * smoothT,
            initialCamPos_.z + (sendoffCamPos_.z - initialCamPos_.z) * smoothT
        };

        // 自機は地上でゆっくり微速走行しながら減速
        float moveSpeed = playerScript_ ? playerScript_->GetMoveSpeed() : fallbackMoveSpeed_;
        float slowStep = moveSpeed * kAreaClearSlowSpeedRatio * (kOne - camT * kSlowSpeedEndReduction);
        goalPlayerPos_.x += goalPlayerDir_.x * slowStep;
        goalPlayerPos_.z += goalPlayerDir_.z * slowStep;
        goalPlayerPos_.y = kPlayerGroundYOffset;

        if (playerScript_) {
            if (auto* playerGo = playerScript_->GetOwner()) {
                playerGo->SetPosition(goalPlayerPos_);
                playerGo->SetVisible(true);
            }
            playerScript_->SetDirection(goalPlayerDir_);
        }

        // カメラ注視点: カメラが後退するにつれて前方注視から自機背中中心へ滑らかにシフト
        float forwardBlend = (kOne - smoothT) * kLookForwardInitialOffset;
        currentTargetLookPos = {
            goalPlayerPos_.x + goalPlayerDir_.x * forwardBlend,
            goalPlayerPos_.y + kLookPlayerBackHeight,
            goalPlayerPos_.z + goalPlayerDir_.z * forwardBlend
        };
    }
    // --- 第2幕: 自機のロケット急上昇・見送り ---
    else if (timer_ < (kPlayerRocketStartFrame + kPlayerRocketDuration)) {
        int rocketElapsed = timer_ - kPlayerRocketStartFrame;
        float jumpT = static_cast<float>(rocketElapsed) / static_cast<float>(kPlayerRocketDuration);
        float easeY = jumpT * jumpT;

        Vector3 flyPos = {
            goalPlayerPos_.x + goalPlayerDir_.x * (jumpT * kPlayerFlyForwardDist),
            kPlayerGroundYOffset + easeY * kPlayerFlyMaxHeight,
            goalPlayerPos_.z + goalPlayerDir_.z * (jumpT * kPlayerFlyForwardDist)
        };

        if (playerScript_) {
            if (auto* playerGo = playerScript_->GetOwner()) {
                playerGo->SetPosition(flyPos);
                playerGo->SetVisible(true);
            }
            playerScript_->SetDirection(goalPlayerDir_);
        }

        // 上昇中に自機足元から祝砲ブースタースパークを定期噴射
        if (rocketElapsed % kRocketSparkIntervalFrames == 0) {
            if (auto effectMgr = EffectManager::GetInstance()) {
                effectMgr->PlayGPUEffect({ flyPos.x, flyPos.y - kRocketSparkOffsetY, flyPos.z }, kRocketSparkCount);
            }
        }

        curCamPos = sendoffCamPos_;
        currentTargetLookPos = flyPos;
    }
    // --- 第3幕 & 第4幕: 自機消滅・見上げた天空から文字降下・暗転フェード ---
    else {
        if (playerScript_) {
            if (auto* playerGo = playerScript_->GetOwner()) {
                playerGo->SetVisible(false);
            }
        }
        curCamPos = sendoffCamPos_;
        currentTargetLookPos = {
            goalPlayerPos_.x + goalPlayerDir_.x * kPlayerFlyForwardDist,
            kPlayerGroundYOffset + kPlayerFlyMaxHeight,
            goalPlayerPos_.z + goalPlayerDir_.z * kPlayerFlyForwardDist
        };
    }

    // カメラ位置から注視対象への視線ベクトルと回転角 (Pitch, Yaw) を算出
    Vector3 toTarget = {
        currentTargetLookPos.x - curCamPos.x,
        currentTargetLookPos.y - curCamPos.y,
        currentTargetLookPos.z - curCamPos.z
    };
    float distXZ = std::sqrt(toTarget.x * toTarget.x + toTarget.z * toTarget.z);
    float yaw = std::atan2(toTarget.x, toTarget.z);
    float pitch = -std::atan2(toTarget.y, (distXZ > kEpsilon) ? distXZ : kEpsilon);

    currentCamPos_ = curCamPos;
    currentCamRot_ = { pitch, yaw, kZero };

    if (auto* cameraMgr = CameraResource::GetCameraManager()) {
        if (BaseCamera* camera = cameraMgr->GetActiveCamera()) {
            camera->SetPosition(currentCamPos_);
            camera->SetRotation(currentCamRot_);
        }
    }

    // ゴールドフラッシュのフェードアウト
    flashAlpha_ = (std::max)(kZero, flashAlpha_ - kFlashFadeSpeed * kDeltaTime);

    // 第4幕: 終盤の全画面黒フェードアウト（完全暗転トランジション）
    if (timer_ >= kFadeOutStartFrame) {
        blackFadeAlpha_ = (std::min)(kOne, blackFadeAlpha_ + kBlackFadeSpeed);
    }

    // 演出完了（画面が100%真っ黒になった瞬間）を通知
    if (timer_ >= kAreaClearDuration) {
        isClearing_ = false;
        return true;
    }
    return false;
}

void AreaClearCinematicScript::Draw2D() {
    if (!isClearing_ && flashAlpha_ <= kMinVisibleAlpha && blackFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    Ensure2DObjects();

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    // 1. 全画面ゴールデンフラッシュ（ゴールゲート通過時の祝福光）
    if (flashSprite_ && flashAlpha_ > kMinVisibleAlpha) {
        flashSprite_->SetPosition({ kZero, kZero, kZero });
        flashSprite_->SetSize(kRenderWidth, kRenderHeight);
        flashSprite_->GetMaterialData()->color = {
            kGoldenFlashRgb.x, kGoldenFlashRgb.y, kGoldenFlashRgb.z, flashAlpha_
        };
        flashSprite_->Update();
        flashSprite_->Draw("white", true);
    }

    // 2. 第3幕: 「AREA CLEAR!!」中央バナー背景の上空滑空降下＆バウンド静止アニメーション
    if (isClearing_ && timer_ >= kTextDropStartFrame) {
        int dropElapsed = timer_ - kTextDropStartFrame;
        float dropT = (std::min)(kOne, static_cast<float>(dropElapsed) / static_cast<float>(kTextDropDuration));

        float targetBannerY = (kRenderHeight * kBannerTargetYRatio) - (kBannerHeight * kHalf);
        float currentBannerY = targetBannerY;

        if (dropT < kDropLandThreshold) {
            float normT = dropT / kDropLandThreshold;
            float easeIn = normT * normT;
            currentBannerY = kBannerDropStartY + (targetBannerY - kBannerDropStartY) * easeIn;
        } else {
            float bounceNormT = (dropT - kDropLandThreshold) / kBounceDurationRatio;
            float bounceOffset = std::sin(bounceNormT * kPi) * kBounceAmplitudePx * (kOne - bounceNormT);
            currentBannerY = targetBannerY - bounceOffset;
        }

        float bannerX = (kRenderWidth - kBannerWidth) * kHalf;

        if (bannerSprite_) {
            bannerSprite_->SetPosition({ bannerX, currentBannerY, kZero });
            bannerSprite_->SetSize(kBannerWidth, kBannerHeight);
            bannerSprite_->GetMaterialData()->color = kBannerBgColor;
            bannerSprite_->Update();
            bannerSprite_->Draw("white", true);
        }

        // メインゴールドテキスト
        bool isFinalArea = (currentArea_ + 1 >= maxAreas_);
        std::string mainText = isFinalArea ? "ALL AREAS CLEARED!!" : ("AREA " + std::to_string(currentArea_ + 1) + " CLEAR!!");
        if (mainTextGen_ && mainTextObj_) {
            mainTextGen_->Generate(mainText, "Impact", kMainTextFontSize, kMainTextAlignment, true, false, false);
            float tw = static_cast<float>(mainTextGen_->GetWidth());
            float th = static_cast<float>(mainTextGen_->GetHeight());
            float tx = (kRenderWidth - tw) * kHalf;
            float ty = currentBannerY + kMainTextTopPadding;

            mainTextObj_->SetPosition({ tx, ty, kZero });
            mainTextObj_->SetSize(tw, th);
            mainTextObj_->SetColor(kMainTextGoldColor);
            mainTextObj_->Update();
            mainTextObj_->Draw(mainTextGen_->GetGpuHandle(), true);
        }

        // サブテキスト（着地後に点滅表示）
        if (dropT >= kDropLandThreshold) {
            std::string subText = isFinalArea ? "PREPARING VICTORY CEREMONY..." : "NEXT AREA INITIALIZING...";
            if (subTextGen_ && subTextObj_) {
                subTextGen_->Generate(subText, "Yu Gothic UI", kSubTextFontSize, kSubTextAlignment, true, false, false);
                float stw = static_cast<float>(subTextGen_->GetWidth());
                float sth = static_cast<float>(subTextGen_->GetHeight());
                float stx = (kRenderWidth - stw) * kHalf;
                float sty = currentBannerY + kBannerHeight - sth - kSubTextBottomPadding;

                float progress = static_cast<float>(timer_) / static_cast<float>(kAreaClearDuration);
                float blink = kSubTextBlinkBase + kSubTextBlinkAmp * std::sin(progress * kSubTextBlinkFreq);
                subTextObj_->SetPosition({ stx, sty, kZero });
                subTextObj_->SetSize(stw, sth);
                subTextObj_->SetColor({ kSubTextCyanRgb.x, kSubTextCyanRgb.y, kSubTextCyanRgb.z, blink });
                subTextObj_->Update();
                subTextObj_->Draw(subTextGen_->GetGpuHandle(), true);
            }
        }
    }

    // 3. 第4幕: 全画面暗転フェードアウト（バナーの最前面へ描画）
    if (blackFadeSprite_ && blackFadeAlpha_ > kMinVisibleAlpha) {
        blackFadeSprite_->SetPosition({ kZero, kZero, kZero });
        blackFadeSprite_->SetSize(kRenderWidth, kRenderHeight);
        blackFadeSprite_->GetMaterialData()->color = { kZero, kZero, kZero, blackFadeAlpha_ };
        blackFadeSprite_->Update();
        blackFadeSprite_->Draw("white", true);
    }
}

void AreaClearCinematicScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.85f, 0.25f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【エリアクリア4幕シネマティック演出】");
    ImGui::Separator();

    ImGui::Text("状態: %s | 経過: %d / %d F",
        isClearing_ ? "演出再生中" : "待機", timer_, kAreaClearDuration);
    ImGui::Text("暗転フェード: %.2f | 祝福フラッシュ: %.2f", blackFadeAlpha_, flashAlpha_);
#endif
}
