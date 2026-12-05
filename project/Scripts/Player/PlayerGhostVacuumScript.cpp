#include "Scripts/Player/PlayerGhostVacuumScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/PlayerUpgradeScript.h"
#include "Scripts/Player/PlayerWeaponScript.h"
#include "Scripts/Player/PlayerGunViewModelScript.h"
#include "Scripts/Enemy/EnemyGhostScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/CombatHudScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include "Engine/Input/Input.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Zuizui.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Debug/SceneHierarchy.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(PlayerGhostVacuumScript)

namespace {
    constexpr float kEpsilon = 0.0001f;
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kTwoPi = kPi * 2.0f;
    constexpr int kUnlitLightingMode = 0;
    constexpr Vector3 kDefaultForwardDir = { 0.0f, 0.0f, 1.0f };
    constexpr Vector4 kSoulPopupColor = { 0.35f, 0.98f, 1.0f, 1.0f };
    constexpr float kVortexCapturingAlpha = 0.85f;
    constexpr float kVortexIdleAlpha = 0.52f;
    constexpr Vector3 kVortexCapturingRgb = { 0.45f, 1.0f, 1.0f };
    constexpr Vector3 kVortexIdleRgb = { 0.25f, 0.85f, 1.0f };
    constexpr Vector4 kReticleCapturingColor = { 0.45f, 1.0f, 1.0f, 0.88f };
    constexpr Vector4 kReticleIdleColor = { 0.25f, 0.85f, 1.0f, 0.48f };
    constexpr size_t kPopupBufferSize = 96;
}

PlayerGhostVacuumScript::PlayerGhostVacuumScript()
    : ScriptComponent("PlayerGhostVacuumScript") {
}

PlayerGhostVacuumScript::~PlayerGhostVacuumScript() {
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
    for (int i = 0; i < kVacuumVortexRingCount; ++i) {
        vacuumVortexRings_[i].reset();
    }
    vacuumReticleRing_.reset();
}

void PlayerGhostVacuumScript::Awake() {
    isVacuuming_ = false;
    isCapturingGhost_ = false;
    vacuumAnimPhase_ = kZero;
    absorbedGhostCount_ = 0;
    absorbComboCount_ = 0;
    absorbComboExp_ = 0;
    absorbComboTimer_ = 0;
}

void PlayerGhostVacuumScript::Start() {
}

void PlayerGhostVacuumScript::OnUpdate() {
    if (!owner_) {
        return;
    }

    // 死亡または溶解演出中は吸引を停止
    if (auto* healthScript = GetHealthScript()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) {
            isVacuuming_ = false;
            isCapturingGhost_ = false;
            return;
        }
    }

    // レベルアップ3択選択中は吸引入力・タイマーを一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            isVacuuming_ = false;
            isCapturingGhost_ = false;
            return;
        }
    }

    // 複数幽霊の連続吸収コンボ合算ウィンドウタイマー更新
    if (absorbComboTimer_ > 0) {
        absorbComboTimer_--;
        if (absorbComboTimer_ == 0) {
            absorbComboCount_ = 0;
            absorbComboExp_ = 0;
        }
    }

    // 走行中のみ右クリック幽霊吸引を実行可能とし、ルート描画中の誤作動を防止
    const PlayerControllerScript* playerCtrl = GetControllerScript();
    bool isAutoMoving = playerCtrl ? playerCtrl->IsAutoMoving() : false;
    if (isAutoMoving) {
        HandleGhostVacuum();
    } else {
        isVacuuming_ = false;
        isCapturingGhost_ = false;
    }
}

void PlayerGhostVacuumScript::EnsureVacuumVisuals() {
    for (int i = 0; i < kVacuumVortexRingCount; ++i) {
        if (!vacuumVortexRings_[i]) {
            vacuumVortexRings_[i] = std::make_unique<FlatRingObject>(
                kVacuumRingDivideCount, kVacuumRingBaseOuterR, kVacuumRingBaseInnerR);
            vacuumVortexRings_[i]->SetAutoRegisterHierarchy(false);
            vacuumVortexRings_[i]->Initialize(kUnlitLightingMode);
        }
    }
    if (!vacuumReticleRing_) {
        vacuumReticleRing_ = std::make_unique<Ring2DObject>();
        vacuumReticleRing_->Initialize();
        SceneHierarchy::GetInstance()->Unregister(vacuumReticleRing_.get());
    }
}

void PlayerGhostVacuumScript::HandleGhostVacuum() {
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        if (areaClear->IsClearing()) {
            isVacuuming_ = false;
            isCapturingGhost_ = false;
            return;
        }
    }

    auto* input = InputResource::GetInput();
    if (!input) {
        isVacuuming_ = false;
        isCapturingGhost_ = false;
        return;
    }

    isVacuuming_ = input->MousePress(kVacuumMouseKey);
    isCapturingGhost_ = false;
    if (!isVacuuming_) {
        return;
    }

    EnsureVacuumVisuals();

    constexpr float kCycleMax = kOne;
    vacuumAnimPhase_ += kVacuumAnimSpeed;
    if (vacuumAnimPhase_ >= kCycleMax) {
        vacuumAnimPhase_ -= kCycleMax;
    }

    auto* cameraMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    const PlayerControllerScript* playerCtrl = GetControllerScript();
    Vector3 fallbackDir = playerCtrl ? playerCtrl->GetDirection() : kDefaultForwardDir;

    PlayerGunViewModelScript* gunVm = GetGunViewModelScript();
    const PlayerWeaponScript* weaponScript = GetWeaponScript();
    Vector3 camPos = camera->GetPosition();
    Vector3 muzzlePos = gunVm ? gunVm->GetMuzzleWorldPosition() : Vector3{ camPos.x, camPos.y, camPos.z };
    Vector3 aimPos{};
    if (weaponScript) {
        aimPos = weaponScript->GetAimTargetPosition();
    } else {
        float clientW = static_cast<float>(WindowApp::kClientWidth);
        float clientH = static_cast<float>(WindowApp::kClientHeight);
        Vector3 rayStart = camPos;
        Vector3 rayDir = fallbackDir;
        camera->CreateRay(Vector2{ clientW * kHalf, clientH * kHalf }, clientW, clientH, rayStart, rayDir);
        aimPos = {
            rayStart.x + rayDir.x * kFallbackAimDistance,
            rayStart.y + rayDir.y * kFallbackAimDistance,
            rayStart.z + rayDir.z * kFallbackAimDistance
        };
    }

    Vector3 aimDir = { aimPos.x - camPos.x, aimPos.y - camPos.y, aimPos.z - camPos.z };
    float aimLen = std::sqrt(aimDir.x * aimDir.x + aimDir.y * aimDir.y + aimDir.z * aimDir.z);
    if (aimLen > kEpsilon) {
        aimDir.x /= aimLen;
        aimDir.y /= aimLen;
        aimDir.z /= aimLen;
    } else {
        aimDir = fallbackDir;
    }

    // 1. シーン上の全GameObjectを直接走査し、吸引範囲内または吸引開始済みの全幽霊（AiState::Ghost）を漏れなく同時捕捉・成仏
    PlayerUpgradeScript* upgradeScript = GetUpgradeScript();
    float vacuumRangeBonus = upgradeScript ? upgradeScript->GetVacuumRangeBonus() : kFallbackVacuumRangeBonus;
    float vacuumConeCosBonus = upgradeScript ? upgradeScript->GetVacuumConeCosBonus() : kFallbackVacuumConeBonus;
    float vacuumSpeedMultiplier = upgradeScript ? upgradeScript->GetVacuumSpeedMultiplier() : kFallbackVacuumSpeedMul;

    float effectiveMaxRange = kVacuumMaxRange + vacuumRangeBonus;
    float effectiveConeCos = (std::max)(kMinVacuumConeCos, kVacuumConeCosThreshold - vacuumConeCosBonus);
    float effectiveCharge = kVacuumChargePerFrame * vacuumSpeedMultiplier;

    int exorcisedThisFrame = 0;
    if (auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene())) {
        const auto& gameObjects = scene->GetGameObjects();
        for (const auto& obj : gameObjects) {
            if (!obj || !obj->IsVisible()) {
                continue;
            }
            auto* ghost = obj->GetComponent<EnemyGhostScript>();
            if (!ghost || !ghost->IsGhost()) {
                continue;
            }

            Vector3 ghostPos = obj->GetPosition();
            Vector3 toGhost = { ghostPos.x - camPos.x, ghostPos.y - camPos.y, ghostPos.z - camPos.z };
            float distToCam = std::sqrt(toGhost.x * toGhost.x + toGhost.y * toGhost.y + toGhost.z * toGhost.z);
            bool alreadyLocked = (ghost->GetVacuumProgress() > kAlreadyLockedProgressMin);

            if (!alreadyLocked && (distToCam > effectiveMaxRange || distToCam < kEpsilon)) {
                continue;
            }

            float dot = (distToCam > kEpsilon)
                ? ((toGhost.x * aimDir.x + toGhost.y * aimDir.y + toGhost.z * aimDir.z) / distToCam)
                : kOne;

            if (alreadyLocked || distToCam <= kVacuumNearAutoCatchDist || dot >= effectiveConeCos) {
                isCapturingGhost_ = true;
                bool exorcised = ghost->ApplyVacuumPull(muzzlePos, effectiveCharge);
                if (exorcised) {
                    absorbedGhostCount_++;
                    exorcisedThisFrame++;
                    if (upgradeScript) {
                        upgradeScript->GainExp(PlayerUpgradeScript::kExpPerGhostAbsorb);
                    }
                }
            }
        }
    }

    if (exorcisedThisFrame > 0) {
        if (gunVm) {
            gunVm->TriggerRecoil(kExorciseRecoilBoost);
        }
        ShakeCamera(kExorciseShakeIntensity, kExorciseShakeDuration);

        // 同時・連続吸収した全幽霊分のEXPを合算してHUDポップアップ表示
        absorbComboCount_ += exorcisedThisFrame;
        absorbComboExp_ += exorcisedThisFrame * PlayerUpgradeScript::kExpPerGhostAbsorb;
        absorbComboTimer_ = kAbsorbComboWindowFrames;

        if (auto* combatHud = CombatHudScript::GetInstance()) {
            char popBuf[kPopupBufferSize];
            if (absorbComboCount_ <= 1) {
                snprintf(popBuf, sizeof(popBuf), "+%d EXP  SOUL ABSORBED!", absorbComboExp_);
            } else {
                snprintf(popBuf, sizeof(popBuf), "+%d EXP  (x%d SOULS ABSORBED!)", absorbComboExp_, absorbComboCount_);
            }
            combatHud->TriggerHudPopup(popBuf, kSoulPopupColor);
        }
    }

    // 2. 銃口前方に展開する3連3D吸引ボルテックスリング（外から銃口へ連続収縮）のTransform更新
    Vector3 muzzleToAim = { aimPos.x - muzzlePos.x, aimPos.y - muzzlePos.y, aimPos.z - muzzlePos.z };
    float mLen = std::sqrt(muzzleToAim.x * muzzleToAim.x + muzzleToAim.y * muzzleToAim.y + muzzleToAim.z * muzzleToAim.z);
    if (mLen > kEpsilon) {
        muzzleToAim.x /= mLen;
        muzzleToAim.y /= mLen;
        muzzleToAim.z /= mLen;
    } else {
        muzzleToAim = aimDir;
    }

    float hLen = std::sqrt(muzzleToAim.x * muzzleToAim.x + muzzleToAim.z * muzzleToAim.z);
    float ringYaw = std::atan2(muzzleToAim.x, muzzleToAim.z);
    float ringPitch = -std::atan2(muzzleToAim.y, hLen > kEpsilon ? hLen : kEpsilon);

    constexpr float kRingPhaseStep = kOne / static_cast<float>(kVacuumVortexRingCount);
    for (int i = 0; i < kVacuumVortexRingCount; ++i) {
        if (!vacuumVortexRings_[i]) continue;

        // t: 0.0 (前方出現) -> 1.0 (銃口先端へ吸い込まれ収束)
        float t = std::fmod(vacuumAnimPhase_ + static_cast<float>(i) * kRingPhaseStep, kCycleMax);
        float invT = kOne - t;

        float dist = kVacuumVortexMinDist + (kVacuumVortexMaxDist - kVacuumVortexMinDist) * invT;
        float scale = kVacuumVortexMinScale + (kVacuumVortexMaxScale - kVacuumVortexMinScale) * invT;
        float alpha = std::sin(t * kPi) * (isCapturingGhost_ ? kVortexCapturingAlpha : kVortexIdleAlpha);

        Vector3 ringPos = {
            muzzlePos.x + muzzleToAim.x * dist,
            muzzlePos.y + muzzleToAim.y * dist,
            muzzlePos.z + muzzleToAim.z * dist
        };

        const Vector3& rgb = isCapturingGhost_ ? kVortexCapturingRgb : kVortexIdleRgb;
        Vector4 ringColor = { rgb.x, rgb.y, rgb.z, alpha };

        vacuumVortexRings_[i]->SetPosition(ringPos);
        vacuumVortexRings_[i]->SetRotate({ ringPitch, ringYaw, t * kTwoPi });
        vacuumVortexRings_[i]->SetScale({ scale, scale, kOne });
        vacuumVortexRings_[i]->SetColor(ringColor);
        vacuumVortexRings_[i]->Update();
    }
}

void PlayerGhostVacuumScript::DrawVacuumVortex3D() {
    if (auto* healthScript = GetHealthScript()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) return;
    }
    const PlayerControllerScript* playerCtrl = GetControllerScript();
    bool isAutoMoving = playerCtrl ? playerCtrl->IsAutoMoving() : false;
    const PlayerGunViewModelScript* gunVm = GetGunViewModelScript();
    bool isGunVisible = (gunVm != nullptr) ? gunVm->IsGunVisible() : true;
    if (!isAutoMoving || !isGunVisible) return;

    // 右クリック長押し中の銃口3D吸引ボルテックスリング描画 (半透明 Object3D_Alpha)
    if (isVacuuming_) {
        for (int i = 0; i < kVacuumVortexRingCount; ++i) {
            if (vacuumVortexRings_[i]) {
                vacuumVortexRings_[i]->Draw("white", "", "Object3D_Alpha");
            }
        }
    }
}

void PlayerGhostVacuumScript::Draw2D() {
    // レベルアップ3択選択中は吸引リングを非表示にしてUI重なりを防止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    const PlayerControllerScript* playerCtrl = GetControllerScript();
    bool isAutoMoving = playerCtrl ? playerCtrl->IsAutoMoving() : false;
    if (!isAutoMoving || !isVacuuming_) {
        return;
    }

    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);

    EnsureVacuumVisuals();
    if (vacuumReticleRing_) {
        float centerX = kScreenWidth * kHalf;
        float centerY = kScreenHeight * kHalf;
        float outerR = kVacuumReticleBaseRadius + (kOne - vacuumAnimPhase_) * kVacuumReticlePulseAmp;
        float innerR = (std::max)(kMinReticleInnerRadius, outerR - kVacuumReticleThickness);

        Vector4 suctionColor = isCapturingGhost_ ? kReticleCapturingColor : kReticleIdleColor;

        vacuumReticleRing_->SetRadii(outerR, innerR);
        vacuumReticleRing_->GetMaterialData()->color = suctionColor;
        vacuumReticleRing_->SetPosition({ centerX - outerR, centerY - outerR, kZero });
        vacuumReticleRing_->Update();
        vacuumReticleRing_->Draw("white", true);
    }
}

void PlayerGhostVacuumScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.35f, 0.95f, 1.0f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【幽霊吸引 (Ghost Vacuum) 状態】");
    ImGui::Separator();

    ImGui::Text("状態 (右クリック長押し): %s",
        isVacuuming_ ? (isCapturingGhost_ ? "★ 吸引捕捉中!" : "吸引展開中") : "待機");
    ImGui::Text("累計吸収霊魂数: %d 体 | 現在コンボ: x%d (+%d EXP)",
        absorbedGhostCount_, absorbComboCount_, absorbComboExp_);
#endif
}

PlayerControllerScript* PlayerGhostVacuumScript::GetControllerScript() const {
    return owner_ ? owner_->GetComponent<PlayerControllerScript>() : nullptr;
}

PlayerHealthScript* PlayerGhostVacuumScript::GetHealthScript() const {
    return owner_ ? owner_->GetComponent<PlayerHealthScript>() : nullptr;
}

PlayerUpgradeScript* PlayerGhostVacuumScript::GetUpgradeScript() const {
    return owner_ ? owner_->GetComponent<PlayerUpgradeScript>() : nullptr;
}

PlayerWeaponScript* PlayerGhostVacuumScript::GetWeaponScript() const {
    return owner_ ? owner_->GetComponent<PlayerWeaponScript>() : nullptr;
}

PlayerGunViewModelScript* PlayerGhostVacuumScript::GetGunViewModelScript() const {
    return owner_ ? owner_->GetComponent<PlayerGunViewModelScript>() : nullptr;
}
