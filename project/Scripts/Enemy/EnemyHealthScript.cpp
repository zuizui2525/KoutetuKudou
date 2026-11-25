#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyGhostScript.h"
#include "Scripts/Enemy/EnemyMovementScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemyHealthScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr Vector4 kFlashColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kCriticalFlashColor = { 1.0f, 0.25f, 0.25f, 1.0f };
    const std::string kEffectHitImpact = "Explosion";
    constexpr const char* kPlayerObjectName = "Player";
}

EnemyHealthScript::EnemyHealthScript()
    : ScriptComponent("EnemyHealthScript") {
}

void EnemyHealthScript::Awake() {
    hp_ = isBoss_ ? kDefaultBossHp : kDefaultNormalHp;
    maxHp_ = hp_;
    isDead_ = false;
    hitFlashTimer_ = 0;
    hitSquashTimer_ = 0;
    isOriginalScaleSaved_ = false;
}

void EnemyHealthScript::Start() {
    ResolveReferences();

    if (owner_) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            originalColor_ = mr->GetColor();
        }
        EnsureOriginalScaleSaved();
    }
}

void EnemyHealthScript::OnUpdate() {
    if (isDead_ || !owner_) {
        return;
    }

    // レベルアップ3択選択中は被弾フラッシュ・バウンド演出を一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    ResolveReferences();
    UpdateHitReactions();
}

void EnemyHealthScript::ResolveReferences() {
    if (owner_) {
        if (!enemyAI_) {
            enemyAI_ = owner_->GetComponent<EnemyAIScript>();
        }
        if (!ghostScript_) {
            ghostScript_ = owner_->GetComponent<EnemyGhostScript>();
        }
        if (!movementScript_) {
            movementScript_ = owner_->GetComponent<EnemyMovementScript>();
        }
    }
}

GameObject* EnemyHealthScript::FindPlayerObject() {
    ResolveReferences();
    if (enemyAI_) {
        if (auto* aiTarget = enemyAI_->GetTargetObject()) {
            cachedPlayer_ = aiTarget;
            return cachedPlayer_;
        }
    }
    if (!cachedPlayer_) {
        if (auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene())) {
            for (const auto& obj : scene->GetGameObjects()) {
                if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                    cachedPlayer_ = obj.get();
                    break;
                }
            }
        }
    }
    return cachedPlayer_;
}

float EnemyHealthScript::GetHpRatio() const {
    if (maxHp_ <= 0) {
        return kZero;
    }
    return std::clamp(static_cast<float>(hp_) / static_cast<float>(maxHp_), kZero, kOne);
}

void EnemyHealthScript::EnsureOriginalScaleSaved() {
    if (!isOriginalScaleSaved_ && owner_) {
        owner_->SetScale({ kEnemyBaseScale, kEnemyBaseScale, kEnemyBaseScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }
}

void EnemyHealthScript::RestoreOriginalColor() {
    if (owner_ && hitFlashTimer_ == 0) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            mr->SetColor(originalColor_);
        }
    }
}

void EnemyHealthScript::RestoreOriginalScale() {
    if (owner_) {
        EnsureOriginalScaleSaved();
        owner_->SetScale(originalScale_);
    }
}

void EnemyHealthScript::ClearHitReactions() {
    hitFlashTimer_ = 0;
    hitSquashTimer_ = 0;
}

void EnemyHealthScript::MarkDead(bool hideOwner) {
    isDead_ = true;
    ClearHitReactions();
    if (owner_) {
        if (isOriginalScaleSaved_) {
            owner_->SetScale(originalScale_);
        }
        if (hideOwner) {
            owner_->SetVisible(false);
        }
    }
}

void EnemyHealthScript::SetBoss(bool isBoss) {
    isBoss_ = isBoss;
    maxHp_ = isBoss ? kDefaultBossHp : kDefaultNormalHp;
    hp_ = maxHp_;
}

void EnemyHealthScript::SetCustomMaxHp(int hp) {
    maxHp_ = (std::max)(kMinHp, hp);
    hp_ = maxHp_;
}

void EnemyHealthScript::TakeDamage(int amount, bool isCritical) {
    ResolveReferences();
    if (isDead_ || (ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        return;
    }

    EnsureOriginalScaleSaved();

    if (movementScript_) {
        movementScript_->CancelVault();
    }

    int finalDamage = isCritical ? (amount * kCriticalMultiplier) : amount;
    hp_ -= finalDamage;
    hitFlashTimer_ = kHitFlashDuration;

    if (owner_) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            mr->SetColor(isCritical ? kCriticalFlashColor : kFlashColor);
        }
    }

    // 1. 被弾ノックバック演出（自機から敵への水平ベクトル方向へ衝撃押し戻し）
    if (owner_) {
        if (auto* playerObj = FindPlayerObject()) {
            Vector3 ePos = owner_->GetPosition();
            Vector3 pPos = playerObj->GetPosition();
            Vector3 pushDir = { ePos.x - pPos.x, kZero, ePos.z - pPos.z };
            float pLenSq = pushDir.x * pushDir.x + pushDir.z * pushDir.z;
            if (pLenSq > kEpsilon) {
                float invLen = kOne / std::sqrt(pLenSq);
                ePos.x += pushDir.x * invLen * kHitKnockbackDist;
                ePos.z += pushDir.z * invLen * kHitKnockbackDist;
                owner_->SetPosition(ePos);
            }
        }
    }

    // 2. 被弾縮みバウンド変形（Squash）
    hitSquashTimer_ = kDefaultHitSquashDuration;
    if (owner_) {
        owner_->SetScale({
            originalScale_.x * kHitSquashScale.x,
            originalScale_.y * kHitSquashScale.y,
            originalScale_.z * kHitSquashScale.z
        });
    }

    // 3. 攻撃阻止（カウンター / アタックキャンセル）判定
    if (enemyAI_ && enemyAI_->TryInterruptAttack()) {
        hitSquashTimer_ = 0;
        RestoreOriginalScale();

        ShakeCamera(kCancelShakeIntensity, kCancelShakeDuration);
        if (owner_) {
            EffectPlayParam cancelParam{};
            cancelParam.position = owner_->GetPosition();
            cancelParam.scale = { kCancelImpactScale, kCancelImpactScale, kCancelImpactScale };
            cancelParam.isLoop = false;
            if (auto* effectMgr = EffectManager::GetInstance()) {
                effectMgr->PlayEffect3D(kEffectHitImpact, cancelParam);
            }
        }
    }

    // 4. HP 0 時の撃破遷移（ボスは即消滅、通常・ラッシュ敵は幽霊状態へ移行）
    if (hp_ <= 0) {
        hp_ = 0;
        if (isBoss_ || !ghostScript_) {
            MarkDead(true);
        } else {
            ClearHitReactions();
            ghostScript_->EnterGhostState();
        }
    }
}

void EnemyHealthScript::UpdateHitReactions() {
    if ((ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        return;
    }

    if (hitFlashTimer_ > 0) {
        hitFlashTimer_--;
        if (hitFlashTimer_ == 0 && owner_) {
            if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
                mr->SetColor(originalColor_);
            }
        }
    }

    if (hitSquashTimer_ > 0) {
        hitSquashTimer_--;
        bool isPouncing = (enemyAI_ != nullptr && enemyAI_->GetAiState() == EnemyAIScript::AiState::PounceStrike);
        if (hitSquashTimer_ == 0 && owner_ && !isPouncing) {
            owner_->SetScale(originalScale_);
        }
    }
}

void EnemyHealthScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.45f, 0.45f, 1.0f };
    constexpr int kDragStep = 1;
    constexpr int kMaxHpInspectorLimit = 500;

    ImGui::TextColored(kHeaderColor, "【敵HP・被弾リアクション】");
    ImGui::Separator();

    if (ImGui::Checkbox("ボス属性##EnemyHealthIsBoss", &isBoss_)) {
        SetBoss(isBoss_);
    }
    if (ImGui::DragInt("最大HP##EnemyHealthMaxHP", &maxHp_, kDragStep, kMinHp, kMaxHpInspectorLimit)) {
        maxHp_ = (std::max)(kMinHp, maxHp_);
        hp_ = (std::min)(hp_, maxHp_);
    }
    ImGui::ProgressBar(GetHpRatio(), ImVec2(kZero, kZero),
        (std::to_string(hp_) + " / " + std::to_string(maxHp_)).c_str());
    ImGui::Text("状態: %s | フラッシュ残F: %d", isDead_ ? "消滅 (Dead)" : "アクティブ", hitFlashTimer_);
#endif
}
