#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include <algorithm>
#include <cstdlib>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(PlayerHealthScript)

PlayerHealthScript::PlayerHealthScript()
    : ScriptComponent("PlayerHealthScript") {
}

PlayerHealthScript::~PlayerHealthScript() {
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
    damageVignetteSprite_.reset();
    damageFlashSprite_.reset();
}

void PlayerHealthScript::Awake() {
    maxHp_ = kDefaultMaxHp;
    hp_ = maxHp_;
    invincibilityTimer_ = 0;
    isDead_ = false;
    isMelting_ = false;
    meltTimer_ = 0;
    isOriginalColorSaved_ = false;
    isInitialScaleSaved_ = false;
    isInitialPosSaved_ = false;
    damageVignetteAlpha_ = 0.0f;
    damageFlashAlpha_ = 0.0f;
}

void PlayerHealthScript::Start() {
    if (owner_ && !isOriginalColorSaved_) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            originalColor_ = mr->GetColor();
            isOriginalColorSaved_ = true;
        }
    }
}

void PlayerHealthScript::OnUpdate() {
    // 被弾演出（画面外周の赤い靄＆赤フラッシュ）の滑らかなフェードアウト更新
    if (damageVignetteAlpha_ > 0.0f) {
        damageVignetteAlpha_ = (std::max)(0.0f, damageVignetteAlpha_ - kDamageVignetteFadeSpeed);
    }
    if (damageFlashAlpha_ > 0.0f) {
        damageFlashAlpha_ = (std::max)(0.0f, damageFlashAlpha_ - kDamageFlashFadeSpeed);
    }

    // 死亡溶解演出の更新
    if (isMelting_) {
        UpdateDeathMeltAnimation();
        return;
    }

    if (isDead_ || !owner_) {
        return;
    }

    // レベルアップ3択選択中は無敵時間タイマーの進行を一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // 無敵時間タイマーおよび被弾点滅演出の更新
    if (invincibilityTimer_ > 0) {
        invincibilityTimer_--;
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            if (invincibilityTimer_ == 0) {
                mr->SetColor(originalColor_);
            } else {
                bool isFlash = ((invincibilityTimer_ / kDamageFlashCycle) % kFlashParityDivisor == 0);
                mr->SetColor(isFlash ? kInvincibleFlashColor : originalColor_);
            }
        }
    }
}

void PlayerHealthScript::TakeDamage(int amount) {
    if (isDead_ || invincibilityTimer_ > 0) return;

    if (owner_ && !isOriginalColorSaved_) {
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            originalColor_ = mr->GetColor();
            isOriginalColorSaved_ = true;
        }
    }

    hp_ -= amount;
    invincibilityTimer_ = kDefaultInvincibilityDuration;

    // 被弾演出: 画面外周の赤い靄（ダメージビネット）＆ 瞬間赤フラッシュを点灯
    damageVignetteAlpha_ = kDamageVignetteInitialAlpha;
    damageFlashAlpha_ = kDamageFlashInitialAlpha;

    if (hp_ <= 0) {
        hp_ = 0;
        isDead_ = true;
        isMelting_ = true;
        meltTimer_ = 0;

        if (owner_) {
            if (!isInitialScaleSaved_) {
                initialScale_ = owner_->GetScale();
                isInitialScaleSaved_ = true;
            }
            if (!isInitialPosSaved_) {
                initialPos_ = owner_->GetPosition();
                isInitialPosSaved_ = true;
            }
            // 被弾直後は被弾煙を発生
            if (auto* effectMgr = EffectManager::GetInstance()) {
                effectMgr->PlayGPUEffect(initialPos_, kHitSmokeCount);
            }
        }
    }
}

void PlayerHealthScript::ApplyArmorRepairUpgrade(int maxHpBonus, int healAmount) {
    maxHp_ += maxHpBonus;
    hp_ = (std::min)(maxHp_, hp_ + healAmount);
}

void PlayerHealthScript::UpdateDeathMeltAnimation() {
    if (!owner_) return;

    meltTimer_++;

    // フェーズ1: カメラが自機正面へ回り込むまでの待機期間（被弾硬直・微震動）
    if (meltTimer_ < kCameraAlignFrames) {
        float rx = (static_cast<float>(rand()) / RAND_MAX - kRandOffsetCenter) * kDeathShakeIntensity;
        float rz = (static_cast<float>(rand()) / RAND_MAX - kRandOffsetCenter) * kDeathShakeIntensity;
        owner_->SetPosition({ initialPos_.x + rx, initialPos_.y, initialPos_.z + rz });

        // 被弾による赤みフラッシュ
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            bool isFlash = ((meltTimer_ / kDamageFlashCycle) % kFlashParityDivisor == 0);
            mr->SetColor(isFlash ? kMeltAlignFlashColor : originalColor_);
        }
        return;
    }

    // カメラが正面に到達した瞬間に本格溶解のバーストエフェクトを発生
    if (meltTimer_ == kCameraAlignFrames) {
        owner_->SetPosition(initialPos_);
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect(initialPos_, kMeltBurstCount);
        }
    }

    // フェーズ2: 正面アングルでの本格溶解演出
    float meltProgress = static_cast<float>(meltTimer_ - kCameraAlignFrames) /
        static_cast<float>(kDeathMeltDuration - kCameraAlignFrames);
    meltProgress = std::clamp(meltProgress, 0.0f, 1.0f);

    // 1. スケール変形（Y軸がペシャンコに潰れ、XZ軸が液状に広がる）
    float scaleY = initialScale_.y * (1.0f - meltProgress * kMeltVerticalCollapseFactor);
    float scaleXZ = 1.0f + meltProgress * kMeltHorizontalSpreadFactor;
    owner_->SetScale({ initialScale_.x * scaleXZ, scaleY, initialScale_.z * scaleXZ });

    // 2. 重心の地面沈み込み（Y方向の低下）
    Vector3 pos = owner_->GetPosition();
    if (pos.y > kMinSinkGroundY) {
        pos.y -= kMeltSinkSpeed;
        owner_->SetPosition(pos);
    }

    // 3. マテリアル色の変化（黒紫色へ変色しつつフェードアウト）
    if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
        float alpha = (1.0f - meltProgress);
        Vector4 meltColor = {
            originalColor_.x * (1.0f - meltProgress) * kMeltColorRedWeight + kMeltColorTargetRed * meltProgress,
            kMeltColorGreen,
            originalColor_.z * (1.0f - meltProgress) * kMeltColorBlueWeight + kMeltColorTargetBlue * meltProgress,
            alpha
        };
        mr->SetColor(meltColor);
    }

    // 4. 定期的な溶解泡パーティクルの噴出
    if ((meltTimer_ - kCameraAlignFrames) % kBubbleInterval == 0 && meltProgress < kMeltSmokeMaxProgress) {
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect(owner_->GetPosition(), kMeltStepCount);
        }
    }

    // 5. 溶解完了時
    if (meltTimer_ >= kDeathMeltDuration) {
        isMelting_ = false;
        owner_->SetVisible(false); // 完全に溶けきって消滅
        owner_->SetPosition(initialPos_);
    }
}

void PlayerHealthScript::EnsureDamageVisuals() {
    if (!damageFlashSprite_) {
        damageFlashSprite_ = std::make_unique<SpriteObject>();
        damageFlashSprite_->Initialize();
        SceneHierarchy::GetInstance()->Unregister(damageFlashSprite_.get());
    }
    if (!damageVignetteSprite_) {
        damageVignetteSprite_ = std::make_unique<SpriteObject>();
        damageVignetteSprite_->Initialize();
        SceneHierarchy::GetInstance()->Unregister(damageVignetteSprite_.get());
    }
}

void PlayerHealthScript::Draw2D() {
    // レベルアップ3択選択中は被弾2D演出を非表示にしてUI重なりを防止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    if (damageFlashAlpha_ <= kMinVisibleAlpha && damageVignetteAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    EnsureDamageVisuals();

    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);

    // 1. 被弾瞬間の全画面赤フラッシュ（被弾インパクトの強調）
    if (damageFlashSprite_ && damageFlashAlpha_ > kMinVisibleAlpha) {
        damageFlashSprite_->SetPosition({ 0.0f, 0.0f, 0.0f });
        damageFlashSprite_->SetSize(kScreenWidth, kScreenHeight);
        damageFlashSprite_->GetMaterialData()->color = {
            kDamageFlashColor.x, kDamageFlashColor.y, kDamageFlashColor.z, damageFlashAlpha_
        };
        damageFlashSprite_->Update();
        damageFlashSprite_->Draw("white", true);
    }

    // 2. 画面外周の赤い靄（ダメージビネット・ブラッディスクリーン）
    if (damageVignetteSprite_ && damageVignetteAlpha_ > kMinVisibleAlpha) {
        damageVignetteSprite_->SetPosition({ 0.0f, 0.0f, 0.0f });
        damageVignetteSprite_->SetSize(kScreenWidth, kScreenHeight);
        damageVignetteSprite_->GetMaterialData()->color = {
            kDamageVignetteColor.x, kDamageVignetteColor.y, kDamageVignetteColor.z, damageVignetteAlpha_
        };
        damageVignetteSprite_->Update();
        damageVignetteSprite_->Draw("damageVignette", true);
    }
}

void PlayerHealthScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.3f, 0.95f, 0.55f, 1.0f };
    constexpr ImVec4 kInvColor = { 1.0f, 0.8f, 0.2f, 1.0f };
    constexpr float kDragSpeed = 1.0f;

    ImGui::TextColored(kHeaderColor, "【自機HP・生存状態設定】");
    ImGui::Separator();

    if (ImGui::DragInt("最大HP##MaxHP", &maxHp_, kDragSpeed, kMinHpLimit, kMaxHpLimit)) {
        hp_ = (std::min)(hp_, maxHp_);
    }
    float hpRatio = (maxHp_ > 0) ? (static_cast<float>(hp_) / static_cast<float>(maxHp_)) : 0.0f;
    ImGui::ProgressBar(hpRatio, ImVec2(0.0f, 0.0f),
        std::to_string(hp_).append(" / ").append(std::to_string(maxHp_)).c_str());

    if (invincibilityTimer_ > 0) {
        ImGui::TextColored(kInvColor, "★ 無敵時間中: %d フレーム", invincibilityTimer_);
    }
    ImGui::Text("状態: %s", isDead_ ? (isMelting_ ? "溶解中(Melting)" : "撃墜(Dead)") : "健在(Alive)");
#endif
}
