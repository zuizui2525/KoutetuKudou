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
    constexpr Vector4 kSpawnFlashNormalColor = { 0.85f, 0.98f, 1.0f, 1.0f };
    constexpr Vector4 kSpawnFlashHeavyColor = { 1.0f, 0.72f, 0.45f, 1.0f };
    constexpr float kSpawnFlashFadePower = 1.8f;
    const std::string kEffectHitImpact = "Explosion";
    constexpr const char* kPlayerObjectName = "Player";
    constexpr const char* kHeavyNameKeyword = "Heavy";
    constexpr const char* kBossNameKeyword = "Boss";
    constexpr const char* kFastNameKeyword = "Fast";
    constexpr const char* kShooterNameKeyword = "Shooter";
    constexpr const char* kBomberNameKeyword = "Bomber";
}

EnemyHealthScript::EnemyHealthScript()
    : ScriptComponent("EnemyHealthScript") {
}

void EnemyHealthScript::Awake() {
    hp_ = isBoss_ ? kDefaultBossHp
        : (isHeavy_ ? kDefaultHeavyHp
            : (isBomber_ ? kDefaultBomberHp
                : (isFast_ ? kDefaultFastHp
                    : (isShooter_ ? kDefaultShooterHp : kDefaultNormalHp))));
    maxHp_ = hp_;
    isDead_ = false;
    hitFlashTimer_ = 0;
    hitSquashTimer_ = 0;
    hitKnockbackCooldownTimer_ = 0;
    spawnIntroTimer_ = 0;
    spawnAlertTimer_ = 0;
    spawnElapsedFrames_ = 0;
    spawnDropStartY_ = kZero;
    spawnDropTargetY_ = kZero;
    currentSpawnIntroY_ = kZero;
    spawnIntroInitialized_ = false;
    isOriginalScaleSaved_ = false;
}

void EnemyHealthScript::Start() {
    ResolveReferences();

    if (owner_) {
        const std::string& ownerName = owner_->GetName();
        if (!isBoss_ && ownerName.find(kBossNameKeyword) != std::string::npos) {
            SetBoss(true);
        } else if (!isHeavy_ && !isBoss_ && ownerName.find(kHeavyNameKeyword) != std::string::npos) {
            SetHeavy(true);
        } else if (!isFast_ && !isBoss_ && !isHeavy_ && ownerName.find(kFastNameKeyword) != std::string::npos) {
            SetFast(true);
        } else if (!isShooter_ && !isBoss_ && !isHeavy_ && !isFast_ && ownerName.find(kShooterNameKeyword) != std::string::npos) {
            SetShooter(true);
        } else if (!isBomber_ && !isBoss_ && !isHeavy_ && !isFast_ && !isShooter_ &&
                   ownerName.find(kBomberNameKeyword) != std::string::npos) {
            SetBomber(true);
        }
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            originalColor_ = mr->GetColor();
        }
        EnsureOriginalScaleSaved();
        BeginSpawnIntro();
    }
}

void EnemyHealthScript::OnUpdate() {
    if (isDead_ || !owner_) {
        return;
    }

    // レベルアップ3択選択中は被弾フラッシュ・バウンド・出現演出を一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    ResolveReferences();
    UpdateSpawnIntro();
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
        if (isHeavy_) {
            owner_->SetScale({ kHeavyEnemyBaseScale, kHeavyEnemyBaseScale, kHeavyEnemyBaseScale });
        } else if (isFast_) {
            owner_->SetScale({ kFastEnemyBaseScale, kFastEnemyBaseScale, kFastEnemyBaseScale });
        } else if (isShooter_) {
            owner_->SetScale({ kShooterEnemyBaseScale, kShooterEnemyBaseScale, kShooterEnemyBaseScale });
        } else if (isBomber_) {
            owner_->SetScale({ kBomberEnemyBaseScale, kBomberEnemyBaseScale, kBomberEnemyBaseScale });
        } else if (!isBoss_ && owner_->GetScale().x <= kPreservePrefabScaleThreshold) {
            owner_->SetScale({ kEnemyBaseScale, kEnemyBaseScale, kEnemyBaseScale });
        }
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
    hitKnockbackCooldownTimer_ = 0;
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
    if (isBoss_) {
        isHeavy_ = false;
        isFast_ = false;
        isShooter_ = false;
        isBomber_ = false;
    }
    maxHp_ = isBoss_ ? kDefaultBossHp
        : (isHeavy_ ? kDefaultHeavyHp
            : (isBomber_ ? kDefaultBomberHp
                : (isFast_ ? kDefaultFastHp
                    : (isShooter_ ? kDefaultShooterHp : kDefaultNormalHp))));
    hp_ = maxHp_;
}

void EnemyHealthScript::SetHeavy(bool isHeavy) {
    ResolveReferences();
    isHeavy_ = isHeavy;
    if (isHeavy_) {
        isBoss_ = false;
        isFast_ = false;
        isShooter_ = false;
        isBomber_ = false;
    }
    maxHp_ = isHeavy_ ? kDefaultHeavyHp : (isBoss_ ? kDefaultBossHp : kDefaultNormalHp);
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isHeavy_ ? kHeavyEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isHeavy_ && enemyAI_) {
        enemyAI_->ConfigureForHeavy();
    }
}

void EnemyHealthScript::SetFast(bool isFast) {
    ResolveReferences();
    isFast_ = isFast;
    if (isFast_) {
        isBoss_ = false;
        isHeavy_ = false;
        isShooter_ = false;
        isBomber_ = false;
    }
    maxHp_ = isFast_ ? kDefaultFastHp : kDefaultNormalHp;
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isFast_ ? kFastEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isFast_ && enemyAI_) {
        enemyAI_->ConfigureForFast();
    }
}

void EnemyHealthScript::SetShooter(bool isShooter) {
    ResolveReferences();
    isShooter_ = isShooter;
    if (isShooter_) {
        isBoss_ = false;
        isHeavy_ = false;
        isFast_ = false;
        isBomber_ = false;
    }
    maxHp_ = isShooter_ ? kDefaultShooterHp : kDefaultNormalHp;
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isShooter_ ? kShooterEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isShooter_ && enemyAI_) {
        enemyAI_->ConfigureForShooter();
    }
}

void EnemyHealthScript::SetBomber(bool isBomber) {
    ResolveReferences();
    isBomber_ = isBomber;
    if (isBomber_) {
        isBoss_ = false;
        isHeavy_ = false;
        isFast_ = false;
        isShooter_ = false;
    }
    maxHp_ = isBomber_ ? kDefaultBomberHp : kDefaultNormalHp;
    hp_ = maxHp_;

    if (owner_) {
        float targetScale = isBomber_ ? kBomberEnemyBaseScale : kEnemyBaseScale;
        owner_->SetScale({ targetScale, targetScale, targetScale });
        originalScale_ = owner_->GetScale();
        isOriginalScaleSaved_ = true;
    }

    if (isBomber_ && enemyAI_) {
        enemyAI_->ConfigureForBomber();
    }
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

    // 1. 被弾ノックバック演出（高速連射時の過剰吹き飛びを防ぐクールタイム付き・ダウン中はさらに抑制）
    if (owner_ && hitKnockbackCooldownTimer_ <= 0) {
        if (auto* playerObj = FindPlayerObject()) {
            Vector3 ePos = owner_->GetPosition();
            Vector3 pPos = playerObj->GetPosition();
            Vector3 pushDir = { ePos.x - pPos.x, kZero, ePos.z - pPos.z };
            float pLenSq = pushDir.x * pushDir.x + pushDir.z * pushDir.z;
            if (pLenSq > kEpsilon) {
                float invLen = kOne / std::sqrt(pLenSq);
                bool isStunned = (enemyAI_ != nullptr && enemyAI_->IsStunnedOrDowned());
                float knockbackMul = isStunned ? kStunnedKnockbackMultiplier : kOne;
                if (isHeavy_) {
                    knockbackMul *= kHeavyKnockbackMultiplier;
                }
                float knockbackDist = kHitKnockbackDist * knockbackMul;
                ePos.x += pushDir.x * invLen * knockbackDist;
                ePos.z += pushDir.z * invLen * knockbackDist;
                owner_->SetPosition(ePos);
                hitKnockbackCooldownTimer_ = kHitKnockbackCooldownFrames;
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

float EnemyHealthScript::GetSpawnIntroProgress() const {
    if (!spawnIntroInitialized_ || spawnIntroTimer_ <= 0) {
        return kOne;
    }
    return std::clamp(
        kOne - static_cast<float>(spawnIntroTimer_) / static_cast<float>(kSpawnIntroDurationFrames),
        kZero, kOne);
}

void EnemyHealthScript::BeginSpawnIntro() {
    if (spawnIntroInitialized_ || !owner_) {
        return;
    }
    spawnIntroInitialized_ = true;
    spawnIntroTimer_ = kSpawnIntroDurationFrames;
    spawnAlertTimer_ = kSpawnAlertDurationFrames;
    spawnElapsedFrames_ = 0;

    Vector3 pos = owner_->GetPosition();
    spawnDropTargetY_ = movementScript_ ? movementScript_->GetTargetGroundY() : pos.y;
    const bool isLargeEnemy = (isBoss_ || isHeavy_);
    const float dropOffset = isLargeEnemy ? kSpawnDropHeightLarge : kSpawnDropHeightNormal;
    spawnDropStartY_ = spawnDropTargetY_ + dropOffset;
    currentSpawnIntroY_ = spawnDropStartY_;

    pos.y = currentSpawnIntroY_;
    owner_->SetPosition(pos);
    owner_->SetScale({
        originalScale_.x * kSpawnIntroStartScaleRatio,
        originalScale_.y * kSpawnIntroStartScaleRatio,
        originalScale_.z * kSpawnIntroStartScaleRatio
    });

    if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
        mr->SetColor(isLargeEnemy ? kSpawnFlashHeavyColor : kSpawnFlashNormalColor);
    }

    if (auto* effectMgr = EffectManager::GetInstance()) {
        const uint32_t sparkCount = isLargeEnemy ? kSpawnSparkCountLarge : kSpawnSparkCountNormal;
        effectMgr->PlayGPUEffect({ pos.x, spawnDropTargetY_, pos.z }, sparkCount);
    }
}

void EnemyHealthScript::UpdateSpawnIntro() {
    if (!spawnIntroInitialized_) {
        return;
    }

    spawnElapsedFrames_++;
    if (spawnAlertTimer_ > 0) {
        spawnAlertTimer_--;
    }

    if (spawnIntroTimer_ <= 0) {
        return;
    }

    if ((ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        spawnIntroTimer_ = 0;
        return;
    }

    spawnIntroTimer_--;
    const float progress = GetSpawnIntroProgress();
    const float invP = kOne - progress;
    const float dropEase = kOne - (invP * invP * invP);

    currentSpawnIntroY_ = spawnDropStartY_ + (spawnDropTargetY_ - spawnDropStartY_) * dropEase;
    Vector3 pos = owner_->GetPosition();
    pos.y = currentSpawnIntroY_;
    owner_->SetPosition(pos);

    // オーバーシュート弾みスケール補間（被弾縮み中は被弾演出を優先）
    if (hitSquashTimer_ <= 0) {
        float scaleMul = kOne;
        if (progress <= kSpawnIntroPeakProgress) {
            const float localT = progress / kSpawnIntroPeakProgress;
            const float easeScale = kOne - (kOne - localT) * (kOne - localT);
            scaleMul = kSpawnIntroStartScaleRatio + (kSpawnIntroPeakScaleRatio - kSpawnIntroStartScaleRatio) * easeScale;
        } else {
            const float localT = (progress - kSpawnIntroPeakProgress) / (kOne - kSpawnIntroPeakProgress);
            scaleMul = kSpawnIntroPeakScaleRatio + (kOne - kSpawnIntroPeakScaleRatio) * localT;
        }
        owner_->SetScale({
            originalScale_.x * scaleMul,
            originalScale_.y * scaleMul,
            originalScale_.z * scaleMul
        });
    }

    // 出現白熱フラッシュから通常カラーへフェード（被弾フラッシュ・スタン中は優先しない）
    const bool isStunned = (enemyAI_ != nullptr && enemyAI_->IsStunnedOrDowned());
    if (hitFlashTimer_ <= 0 && !isStunned) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            const float flashWeight = std::pow(std::clamp(kOne - progress, kZero, kOne), kSpawnFlashFadePower);
            const Vector4& flashTint = (isBoss_ || isHeavy_) ? kSpawnFlashHeavyColor : kSpawnFlashNormalColor;
            mr->SetColor({
                originalColor_.x + (flashTint.x - originalColor_.x) * flashWeight,
                originalColor_.y + (flashTint.y - originalColor_.y) * flashWeight,
                originalColor_.z + (flashTint.z - originalColor_.z) * flashWeight,
                originalColor_.w
            });
        }
    }

    if (spawnIntroTimer_ == 0) {
        if (hitSquashTimer_ <= 0) {
            owner_->SetScale(originalScale_);
        }
        if (hitFlashTimer_ <= 0 && !isStunned) {
            RestoreOriginalColor();
        }
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect({ pos.x, spawnDropTargetY_, pos.z }, kSpawnLandingSparkCount);
        }
    }
}

void EnemyHealthScript::UpdateHitReactions() {
    if ((ghostScript_ && ghostScript_->IsGhost()) || (enemyAI_ && enemyAI_->IsGhost())) {
        return;
    }

    if (hitKnockbackCooldownTimer_ > 0) {
        hitKnockbackCooldownTimer_--;
    }

    if (hitFlashTimer_ > 0) {
        hitFlashTimer_--;
        bool isStunned = (enemyAI_ != nullptr && enemyAI_->IsStunnedOrDowned());
        if (hitFlashTimer_ == 0 && owner_ && !isStunned) {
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
    if (ImGui::Checkbox("重装追跡敵属性##EnemyHealthIsHeavy", &isHeavy_)) {
        SetHeavy(isHeavy_);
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
