#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/PlayerWeaponScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(PlayerControllerScript)

namespace {
    constexpr Vector3 kZeroVec3 = { 0.0f, 0.0f, 0.0f };
}

PlayerControllerScript::PlayerControllerScript()
    : ScriptComponent("PlayerControllerScript") {
}

void PlayerControllerScript::Awake() {
    isAutoMoving_ = false;
    hasPrevPos_ = false;
    currentVelocity_ = kZeroVec3;
}

void PlayerControllerScript::Start() {
    if (owner_) {
        owner_->SetScale({ kPlayerBaseScale, kPlayerBaseScale, kPlayerBaseScale });
    }
}

float PlayerControllerScript::GetEffectiveMoveSpeed() const {
    if (const auto* weaponScript = GetWeaponScript()) {
        if (weaponScript->IsReloading()) {
            return kReloadingMoveSpeed;
        }
        if (weaponScript->IsShooting()) {
            return moveSpeed_ * shootingMoveSpeedMultiplier_;
        }
    }
    return moveSpeed_;
}

void PlayerControllerScript::OnUpdate() {
    if (!owner_) {
        return;
    }

    // 死亡または溶解演出中は走行・慣性更新を停止
    if (auto* healthScript = GetHealthScript()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) {
            return;
        }
    }

    // レベルアップ3択選択中は自機の移動慣性更新を一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // 自機のフレーム移動差分（実速度ベクトル）の算出（弾丸の慣性同期・レティクル完全直進化に使用）
    Vector3 currentPos = owner_->GetPosition();
    if (isAutoMoving_) {
        if (hasPrevPos_) {
            currentVelocity_ = {
                currentPos.x - prevPos_.x,
                currentPos.y - prevPos_.y,
                currentPos.z - prevPos_.z
            };
        } else {
            float effectiveSpeed = GetEffectiveMoveSpeed();
            currentVelocity_ = {
                direction_.x * effectiveSpeed,
                direction_.y * effectiveSpeed,
                direction_.z * effectiveSpeed
            };
            hasPrevPos_ = true;
        }
    } else {
        currentVelocity_ = kZeroVec3;
        hasPrevPos_ = false;
    }
    prevPos_ = currentPos;
}

void PlayerControllerScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.2f, 0.7f, 1.0f, 1.0f };
    constexpr float kMoveSpeedStep = 0.005f;

    ImGui::TextColored(kHeaderColor, "【プレイヤー走行コントローラー設定】");
    ImGui::Separator();

    ImGui::DragFloat("ルート走行速度##MoveSpeed", &moveSpeed_, kMoveSpeedStep, kMinMoveSpeed, kMaxMoveSpeed, "%.3f");
    ImGui::SliderFloat(
        "射撃中速度倍率##ShootSpeedMul",
        &shootingMoveSpeedMultiplier_, kMinShootingSpeedMultiplier, kMaxShootingSpeedMultiplier, "%.2f倍");
    const PlayerWeaponScript* weaponScript = GetWeaponScript();
    bool isReloading = weaponScript ? weaponScript->IsReloading() : false;
    bool isShooting = weaponScript ? weaponScript->IsShooting() : false;
    const char* speedStateLabel = isReloading ? "[リロード停止中]" : (isShooting ? "[射撃減速中]" : "");
    ImGui::Text("現在の実効走行速度: %.3f %s", GetEffectiveMoveSpeed(), speedStateLabel);
    ImGui::Checkbox("自機移動慣性同期 (マズル硝煙)##EnableInertia", &enableInertia_);

    ImGui::Separator();
    ImGui::Checkbox("自動走行中##IsAutoMoving", &isAutoMoving_);
#endif
}

PlayerHealthScript* PlayerControllerScript::GetHealthScript() const {
    return owner_ ? owner_->GetComponent<PlayerHealthScript>() : nullptr;
}

PlayerWeaponScript* PlayerControllerScript::GetWeaponScript() const {
    return owner_ ? owner_->GetComponent<PlayerWeaponScript>() : nullptr;
}
