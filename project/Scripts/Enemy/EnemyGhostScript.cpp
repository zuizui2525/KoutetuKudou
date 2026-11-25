#include "Scripts/Enemy/EnemyGhostScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Graphics/Objects/2d/Circle/Circle2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemyGhostScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDouble = 2.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr float kNearClipW = 0.05f;
    constexpr float kScreenCullMargin = 80.0f;
    constexpr int kUnlitLightingMode = 0;

    // 幽霊化アニメーション定数
    constexpr float kSlotPhaseStep = 1.256637f; // 2*PI / 5
    constexpr int kVacuumActiveHoldFrames = 2;
    constexpr float kVacuumProgressEpsilon = 0.01f;
    constexpr float kVacuumSpinBaseRatio = 0.4f;
    constexpr float kGhostRollAmp = 0.35f;
    constexpr float kColorWaveSpeed = 0.08f;

    // 霊魂＆吸引カラー定数
    constexpr Vector4 kGhostColorCyan = { 0.28f, 0.95f, 1.0f, 0.42f };
    constexpr Vector4 kGhostColorPurple = { 0.76f, 0.28f, 1.0f, 0.48f };
    constexpr Vector4 kVacuumGlowColor = { 0.65f, 1.0f, 1.0f, 0.78f };

    // 2D視界ジャミング＆グリッチ定数
    constexpr float kMinProximityFactor = 0.25f;
    constexpr float kVacuumJamClearRatio = 0.72f;
    constexpr float kVacuumJamShrinkRatio = 0.55f;
    constexpr float kJamPulseFreq = 0.14f;
    constexpr float kJamPulseRadiusAmp = 8.0f;
    constexpr float kDiscBaseAlpha = 0.34f;
    constexpr float kRingBaseAlpha = 0.58f;
    constexpr float kGlitchAlpha = 0.68f;
    constexpr float kMinRingInnerRadius = 1.0f;
    constexpr Vector4 kJamDiscRgb = { 0.14f, 0.04f, 0.24f, 1.0f };
    constexpr Vector4 kJamRingRgb = { 0.45f, 0.90f, 1.0f, 1.0f };
    constexpr Vector4 kGlitchCyanRgb = { 0.35f, 0.98f, 1.0f, 1.0f };
    constexpr Vector4 kGlitchPurpleRgb = { 0.88f, 0.32f, 1.0f, 1.0f };

    constexpr int kGlitchSlotStride = 7;
    constexpr int kGlitchTickPrime = 31;
    constexpr int kGlitchIndexPrime = 17;
    constexpr int kGlitchSecondaryPrime = 73;
    constexpr int kGlitchHashMask = 0xFF;
    constexpr float kGlitchHashDivisor = 255.0f;
    constexpr float kGlitchMinWidthRatio = 0.35f;
    constexpr float kGlitchVarWidthRatio = 0.65f;
    constexpr float kGlitchCenterShiftAmp = 32.0f;
    constexpr int kEvenParityModulo = 2;

    // 2D吸引ゲージ＆ストリーム定数
    constexpr Vector4 kVacuumGaugeColor = { 0.40f, 1.0f, 1.0f, 0.92f };
    constexpr float kDefaultMuzzleScreenX = 880.0f;
    constexpr float kDefaultMuzzleScreenY = 580.0f;
    constexpr float kStreamSpreadRadius = 26.0f;
    constexpr float kStreamAngleStep = 2.0943951f; // 2*PI / 3
    constexpr float kStreamVacuumShrinkRatio = 0.7f;
    constexpr float kStreamBaseAlpha = 0.45f;
    constexpr float kStreamProgressAlpha = 0.50f;
    constexpr Vector4 kStreamCyanRgb = { 0.35f, 0.98f, 1.0f, 1.0f };
    constexpr Vector4 kStreamWhiteRgb = { 0.85f, 0.96f, 1.0f, 1.0f };

    constexpr const char* kWhiteTextureName = "white";
    constexpr const char* kPlayerObjectName = "Player";
}

EnemyGhostScript::EnemyGhostScript()
    : ScriptComponent("EnemyGhostScript") {
}

EnemyGhostScript::~EnemyGhostScript() {
    auto it = std::find(sActiveGhosts_.begin(), sActiveGhosts_.end(), this);
    if (it != sActiveGhosts_.end()) {
        sActiveGhosts_.erase(it);
    }

    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }
}

void EnemyGhostScript::Awake() {
    isGhost_ = false;
    ghostLifeTimer_ = 0;
    ghostAnimTimer_ = kZero;
    ghostPhaseOffset_ = kZero;
    ghostSlotIndex_ = 0;
    vacuumProgress_ = kZero;
    isBeingVacuumed_ = false;
    vacuumActiveFrames_ = 0;
    vacuumTargetMuzzlePos_ = { kZero, kZero, kZero };

    if (std::find(sActiveGhosts_.begin(), sActiveGhosts_.end(), this) == sActiveGhosts_.end()) {
        sActiveGhosts_.push_back(this);
    }
}

void EnemyGhostScript::Start() {
    ResolveReferences();
}

void EnemyGhostScript::ResolveReferences() {
    if (owner_) {
        if (!enemyAI_) {
            enemyAI_ = owner_->GetComponent<EnemyAIScript>();
        }
        if (!healthScript_) {
            healthScript_ = owner_->GetComponent<EnemyHealthScript>();
        }
    }
    if (!cachedPlayer_) {
        if (enemyAI_ && enemyAI_->GetTargetObject()) {
            cachedPlayer_ = enemyAI_->GetTargetObject();
        } else if (auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene())) {
            for (const auto& obj : scene->GetGameObjects()) {
                if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                    cachedPlayer_ = obj.get();
                    break;
                }
            }
        }
    }
}

bool EnemyGhostScript::IsGhost() const {
    if (!isGhost_) {
        return false;
    }
    if (healthScript_ && healthScript_->IsDead()) {
        return false;
    }
    return true;
}

void EnemyGhostScript::EnterGhostState() {
    ResolveReferences();

    isGhost_ = true;
    ghostLifeTimer_ = kGhostLifeDuration;
    ghostAnimTimer_ = kZero;
    ghostSlotIndex_ = (sNextGhostSlot_++) % kGhostSlotCount;
    ghostPhaseOffset_ = static_cast<float>(ghostSlotIndex_) * kSlotPhaseStep;
    vacuumProgress_ = kZero;
    isBeingVacuumed_ = false;
    vacuumActiveFrames_ = 0;

    if (enemyAI_) {
        enemyAI_->NotifyEnterGhostState();
    }
    if (healthScript_) {
        healthScript_->ClearHitReactions();
    }

    if (owner_) {
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect(owner_->GetPosition(), kGhostSpawnSparkCount);
        }

        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            mr->SetLightingMode(kUnlitLightingMode);
            mr->SetColor(kGhostColorCyan);
        }

        float ghostScale = EnemyHealthScript::kEnemyBaseScale * kGhostBaseScaleRatio;
        owner_->SetScale({ ghostScale, ghostScale, ghostScale });
    }
}

bool EnemyGhostScript::ApplyVacuumPull(const Vector3& muzzlePos, float chargeAmount) {
    ResolveReferences();
    if (!IsGhost() || !owner_) {
        return false;
    }

    vacuumActiveFrames_ = kVacuumActiveHoldFrames;
    isBeingVacuumed_ = true;
    vacuumTargetMuzzlePos_ = muzzlePos;
    vacuumProgress_ = std::clamp(vacuumProgress_ + chargeAmount, kZero, kOne);

    if (static_cast<int>(ghostAnimTimer_) % kGhostVacuumSparkInterval == 0) {
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect(owner_->GetPosition(), kGhostVacuumStreamSparkCount);
        }
    }

    if (vacuumProgress_ >= kOne) {
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect(muzzlePos, kGhostExorciseBurstCount);
        }
        isGhost_ = false;
        isBeingVacuumed_ = false;
        if (healthScript_) {
            healthScript_->MarkDead(true);
        } else {
            owner_->SetVisible(false);
        }
        return true;
    }

    return false;
}

void EnemyGhostScript::ApplyGhostSeparation(Vector3& pos) const {
    float minSepSq = kGhostSeparationDistance * kGhostSeparationDistance;

    for (auto* other : sActiveGhosts_) {
        if (!other || other == this || !other->IsGhost() || !other->owner_ || !other->owner_->IsVisible()) {
            continue;
        }

        Vector3 otherPos = other->owner_->GetPosition();
        float dx = pos.x - otherPos.x;
        float dz = pos.z - otherPos.z;
        float distSq = dx * dx + dz * dz;

        if (distSq < minSepSq && distSq > kEpsilon) {
            float dist = std::sqrt(distSq);
            float overlap = (kGhostSeparationDistance - dist) * kGhostSeparationPushForce;
            float nx = dx / dist;
            float nz = dz / dist;
            pos.x += nx * overlap;
            pos.z += nz * overlap;
        }
    }
}

void EnemyGhostScript::OnUpdate() {
    ResolveReferences();
    if (!IsGhost() || !owner_) {
        return;
    }

    // レベルアップ3択選択中は幽霊の浮遊・寿命タイマーを完全一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // 自機が走行戦闘中でない場合は幽霊行動を停止
    if (cachedPlayer_) {
        auto* playerScript = cachedPlayer_->GetComponent<PlayerControllerScript>();
        if (!playerScript || !playerScript->IsAutoMoving()) {
            return;
        }
    }

    // 吸引中は自然消滅タイマーを止め、吸引解除時はゲージを緩やかに減衰
    if (vacuumActiveFrames_ > 0) {
        vacuumActiveFrames_--;
        isBeingVacuumed_ = true;
    } else {
        isBeingVacuumed_ = false;
        if (vacuumProgress_ > kZero) {
            vacuumProgress_ = (std::max)(kZero, vacuumProgress_ - kGhostVacuumDecaySpeed);
        }
        ghostLifeTimer_--;
        if (ghostLifeTimer_ <= 0) {
            isGhost_ = false;
            if (healthScript_) {
                healthScript_->MarkDead(true);
            } else {
                owner_->SetVisible(false);
            }
            return;
        }
    }

    ghostAnimTimer_ += kOne;

    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    Vector3 camPos = camera->GetPosition();
    Vector3 camRot = camera->GetRotation();
    Matrix4x4 rotMat = Math::MakeRotateMatrix(camRot.x, camRot.y, camRot.z);
    Vector3 camRight = { rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] };
    Vector3 camUp = { rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] };
    Vector3 camForward = { rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] };

    // 8の字リサージュ曲線でカメラ前方の視界を横切るターゲット座標
    float swayX = std::sin(ghostAnimTimer_ * kGhostSwayFreqX + ghostPhaseOffset_) * kGhostSwayAmpX;
    float swayY = std::sin(ghostAnimTimer_ * kGhostSwayFreqY + ghostPhaseOffset_) * kGhostSwayAmpY;
    float forwardDist = kGhostHauntDist + static_cast<float>(ghostSlotIndex_ % kGhostDepthLayerCount) * kGhostHauntDistStep;

    Vector3 hauntPos = {
        camPos.x + camForward.x * forwardDist + camRight.x * swayX + camUp.x * swayY,
        camPos.y + camForward.y * forwardDist + camRight.y * swayX + camUp.y * swayY,
        camPos.z + camForward.z * forwardDist + camRight.z * swayX + camUp.z * swayY
    };

    Vector3 pos = owner_->GetPosition();
    if (isBeingVacuumed_ || vacuumProgress_ > kVacuumProgressEpsilon) {
        float swirlAngle = ghostAnimTimer_ * kGhostVacuumSwirlSpeed + ghostPhaseOffset_;
        float swirlR = kGhostVacuumSwirlRadius * (kOne - vacuumProgress_);
        Vector3 pullTarget = {
            vacuumTargetMuzzlePos_.x + (camRight.x * std::cos(swirlAngle) + camUp.x * std::sin(swirlAngle)) * swirlR,
            vacuumTargetMuzzlePos_.y + (camRight.y * std::cos(swirlAngle) + camUp.y * std::sin(swirlAngle)) * swirlR,
            vacuumTargetMuzzlePos_.z + (camRight.z * std::cos(swirlAngle) + camUp.z * std::sin(swirlAngle)) * swirlR
        };
        Vector3 targetPos = {
            hauntPos.x + (pullTarget.x - hauntPos.x) * vacuumProgress_,
            hauntPos.y + (pullTarget.y - hauntPos.y) * vacuumProgress_,
            hauntPos.z + (pullTarget.z - hauntPos.z) * vacuumProgress_
        };
        float pullLerp = kGhostVacuumPullLerpBase + (kGhostVacuumPullLerpMax - kGhostVacuumPullLerpBase) * vacuumProgress_;
        pos.x += (targetPos.x - pos.x) * pullLerp;
        pos.y += (targetPos.y - pos.y) * pullLerp;
        pos.z += (targetPos.z - pos.z) * pullLerp;
    } else {
        pos.x += (hauntPos.x - pos.x) * kGhostFollowLerpSpeed;
        pos.y += (hauntPos.y - pos.y) * kGhostFollowLerpSpeed;
        pos.z += (hauntPos.z - pos.z) * kGhostFollowLerpSpeed;
        ApplyGhostSeparation(pos);
    }
    owner_->SetPosition(pos);

    // 自転＆吸引時の高速スピン・縮小変形
    Vector3 rot = owner_->GetRotate();
    float spinBoost = isBeingVacuumed_ ? (kGhostVacuumSpinBoost * (kVacuumSpinBaseRatio + vacuumProgress_)) : kZero;
    rot.y += kGhostSpinSpeed + spinBoost;
    rot.z = std::sin(ghostAnimTimer_ * kGhostSwayFreqX + ghostPhaseOffset_) * kGhostRollAmp;
    owner_->SetRotate(rot);

    float shrinkFactor = kOne - vacuumProgress_ * kGhostVacuumShrinkRatio;
    float baseGhostScale = EnemyHealthScript::kEnemyBaseScale * kGhostBaseScaleRatio * shrinkFactor;
    float stretch = std::sin(ghostAnimTimer_ * kGhostSwayFreqY + ghostPhaseOffset_) * kGhostWispStretchAmp;
    owner_->SetScale({
        baseGhostScale * (kOne - stretch * kHalf),
        baseGhostScale * (kOne + stretch),
        baseGhostScale * (kOne - stretch * kHalf)
    });

    // シアン⇔パープル間の霊魂カラー明滅
    if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
        float blend = kHalf + kHalf * std::sin(ghostAnimTimer_ * kColorWaveSpeed + ghostPhaseOffset_);
        Vector4 ghostColor = {
            kGhostColorCyan.x + (kGhostColorPurple.x - kGhostColorCyan.x) * blend,
            kGhostColorCyan.y + (kGhostColorPurple.y - kGhostColorCyan.y) * blend,
            kGhostColorCyan.z + (kGhostColorPurple.z - kGhostColorCyan.z) * blend,
            kGhostColorCyan.w + (kGhostColorPurple.w - kGhostColorCyan.w) * blend
        };
        if (vacuumProgress_ > kVacuumProgressEpsilon) {
            ghostColor.x += (kVacuumGlowColor.x - ghostColor.x) * vacuumProgress_;
            ghostColor.y += (kVacuumGlowColor.y - ghostColor.y) * vacuumProgress_;
            ghostColor.z += (kVacuumGlowColor.z - ghostColor.z) * vacuumProgress_;
            ghostColor.w += (kVacuumGlowColor.w - ghostColor.w) * vacuumProgress_;
        }
        if (ghostLifeTimer_ < kGhostFadeOutFrames) {
            float fadeRatio = static_cast<float>(ghostLifeTimer_) / static_cast<float>(kGhostFadeOutFrames);
            ghostColor.w *= fadeRatio;
        }
        mr->SetColor(ghostColor);
    }
}

void EnemyGhostScript::EnsureGhostJammingVisuals() {
    if (!ghostJamDisc_) {
        ghostJamDisc_ = std::make_unique<Circle2DObject>();
        ghostJamDisc_->Initialize();
        SceneHierarchy::GetInstance()->Unregister(ghostJamDisc_.get());
    }
    if (!ghostJamRing_) {
        ghostJamRing_ = std::make_unique<Ring2DObject>();
        ghostJamRing_->Initialize();
        SceneHierarchy::GetInstance()->Unregister(ghostJamRing_.get());
    }
    for (int i = 0; i < kGhostGlitchLineCount; ++i) {
        if (!ghostGlitchLines_[i]) {
            ghostGlitchLines_[i] = std::make_unique<Line2DObject>();
            ghostGlitchLines_[i]->Initialize();
            SceneHierarchy::GetInstance()->Unregister(ghostGlitchLines_[i].get());
        }
    }
    if (!vacuumGaugeRing_) {
        vacuumGaugeRing_ = std::make_unique<Ring2DObject>();
        vacuumGaugeRing_->Initialize();
        SceneHierarchy::GetInstance()->Unregister(vacuumGaugeRing_.get());
    }
    for (int i = 0; i < kVacuumStreamLineCount; ++i) {
        if (!vacuumStreamLines_[i]) {
            vacuumStreamLines_[i] = std::make_unique<Line2DObject>();
            vacuumStreamLines_[i]->Initialize();
            SceneHierarchy::GetInstance()->Unregister(vacuumStreamLines_[i].get());
        }
    }
}

void EnemyGhostScript::Draw2D() {
    ResolveReferences();
    if (!IsGhost() || !owner_ || !owner_->IsVisible()) {
        return;
    }

    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    DrawGhostJamming2D();
}

void EnemyGhostScript::DrawGhostJamming2D() {
    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);

    Vector3 ghostPos = owner_->GetPosition();
    Vector3 camPos = camera->GetPosition();
    Vector3 diff = { ghostPos.x - camPos.x, ghostPos.y - camPos.y, ghostPos.z - camPos.z };
    float distToCam = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);

    if (distToCam > kGhostJamActivationDist) return;

    Matrix4x4 viewProj = Math::Multiply(camera->GetViewMatrix(), camera->GetProjectionMatrix());
    float w = ghostPos.x * viewProj.m[0][3] + ghostPos.y * viewProj.m[1][3] + ghostPos.z * viewProj.m[2][3] + viewProj.m[3][3];
    if (w <= kNearClipW) return;

    float invW = kOne / w;
    float ndcX = (ghostPos.x * viewProj.m[0][0] + ghostPos.y * viewProj.m[1][0] + ghostPos.z * viewProj.m[2][0] + viewProj.m[3][0]) * invW;
    float ndcY = (ghostPos.x * viewProj.m[0][1] + ghostPos.y * viewProj.m[1][1] + ghostPos.z * viewProj.m[2][1] + viewProj.m[3][1]) * invW;

    float screenX = (ndcX * kHalf + kHalf) * kScreenWidth;
    float screenY = (-ndcY * kHalf + kHalf) * kScreenHeight;

    if (screenX < -kScreenCullMargin || screenX > kScreenWidth + kScreenCullMargin ||
        screenY < -kScreenCullMargin || screenY > kScreenHeight + kScreenCullMargin) {
        return;
    }

    EnsureGhostJammingVisuals();

    float proximityFactor = std::clamp(
        kOne - (distToCam - kGhostHauntDist) / (kGhostJamActivationDist - kGhostHauntDist),
        kMinProximityFactor, kOne);
    float fadeFactor = (ghostLifeTimer_ < kGhostFadeOutFrames)
        ? (static_cast<float>(ghostLifeTimer_) / static_cast<float>(kGhostFadeOutFrames))
        : kOne;
    float vacuumClearRatio = kOne - vacuumProgress_ * kVacuumJamClearRatio;
    float intensity = proximityFactor * fadeFactor * vacuumClearRatio;

    float pulse = std::sin(ghostAnimTimer_ * kJamPulseFreq + ghostPhaseOffset_);
    float jamRadius = (kGhostJamDiscRadius + pulse * kJamPulseRadiusAmp) * (kOne - vacuumProgress_ * kVacuumJamShrinkRatio);

    // 1. 霊障ダークパープルシルエット円盤
    if (ghostJamDisc_) {
        ghostJamDisc_->SetRadius(jamRadius);
        ghostJamDisc_->GetMaterialData()->color = { kJamDiscRgb.x, kJamDiscRgb.y, kJamDiscRgb.z, kDiscBaseAlpha * intensity };
        ghostJamDisc_->SetPosition({ screenX - jamRadius, screenY - jamRadius, kZero });
        ghostJamDisc_->Update();
        ghostJamDisc_->Draw(kWhiteTextureName, true);
    }

    // 2. 脈動する霊障オーラ外周リング
    if (ghostJamRing_) {
        ghostJamRing_->SetRadii(jamRadius, (std::max)(kMinRingInnerRadius, jamRadius - kGhostJamRingThickness));
        ghostJamRing_->GetMaterialData()->color = { kJamRingRgb.x, kJamRingRgb.y, kJamRingRgb.z, kRingBaseAlpha * intensity };
        ghostJamRing_->SetPosition({ screenX - jamRadius, screenY - jamRadius, kZero });
        ghostJamRing_->Update();
        ghostJamRing_->Draw(kWhiteTextureName, true);
    }

    // 3. 霊障グリッチノイズ走査線
    int glitchTick = static_cast<int>(ghostAnimTimer_ * kHalf) + ghostSlotIndex_ * kGlitchSlotStride;
    for (int i = 0; i < kGhostGlitchLineCount; ++i) {
        if (!ghostGlitchLines_[i]) continue;

        int seed = (glitchTick * kGlitchTickPrime + i * kGlitchIndexPrime) & kGlitchHashMask;
        float normA = static_cast<float>(seed) / kGlitchHashDivisor;
        float normB = static_cast<float>((seed * kGlitchSecondaryPrime) & kGlitchHashMask) / kGlitchHashDivisor;

        float offsetY = (normA - kHalf) * kDouble * kGhostGlitchSpreadY;
        float halfLen = (kGlitchMinWidthRatio + kGlitchVarWidthRatio * normB) * kGhostGlitchHalfWidth;
        float centerShiftX = (normB - kHalf) * kGlitchCenterShiftAmp;

        Vector2 p0 = { screenX + centerShiftX - halfLen, screenY + offsetY };
        Vector2 p1 = { screenX + centerShiftX + halfLen, screenY + offsetY };

        bool isCyanLine = ((seed + i) % kEvenParityModulo) == 0;
        Vector4 lineColor = isCyanLine
            ? Vector4{ kGlitchCyanRgb.x, kGlitchCyanRgb.y, kGlitchCyanRgb.z, kGlitchAlpha * intensity }
            : Vector4{ kGlitchPurpleRgb.x, kGlitchPurpleRgb.y, kGlitchPurpleRgb.z, kGlitchAlpha * intensity };

        ghostGlitchLines_[i]->SetPoints(p0, p1);
        ghostGlitchLines_[i]->SetThickness(kGhostGlitchThickness);
        ghostGlitchLines_[i]->GetMaterialData()->color = lineColor;
        ghostGlitchLines_[i]->Update();
        ghostGlitchLines_[i]->Draw(kWhiteTextureName, true);
    }

    // 4. 右クリック吸引中の2D収束ゲージリング＆銃口への霊魂ストリーム線
    if (vacuumProgress_ > kVacuumProgressEpsilon) {
        if (vacuumGaugeRing_) {
            float gaugeR = kVacuumGaugeRingStartRadius + (kVacuumGaugeRingEndRadius - kVacuumGaugeRingStartRadius) * vacuumProgress_;
            float gaugeInnerR = (std::max)(kMinRingInnerRadius, gaugeR - kVacuumGaugeRingThickness);
            vacuumGaugeRing_->SetRadii(gaugeR, gaugeInnerR);
            vacuumGaugeRing_->GetMaterialData()->color = kVacuumGaugeColor;
            vacuumGaugeRing_->SetPosition({ screenX - gaugeR, screenY - gaugeR, kZero });
            vacuumGaugeRing_->Update();
            vacuumGaugeRing_->Draw(kWhiteTextureName, true);
        }

        float muzzleScreenX = kDefaultMuzzleScreenX;
        float muzzleScreenY = kDefaultMuzzleScreenY;

        float mw = vacuumTargetMuzzlePos_.x * viewProj.m[0][3] + vacuumTargetMuzzlePos_.y * viewProj.m[1][3] +
                   vacuumTargetMuzzlePos_.z * viewProj.m[2][3] + viewProj.m[3][3];
        if (mw > kNearClipW) {
            float invMw = kOne / mw;
            float mNdcX = (vacuumTargetMuzzlePos_.x * viewProj.m[0][0] + vacuumTargetMuzzlePos_.y * viewProj.m[1][0] +
                           vacuumTargetMuzzlePos_.z * viewProj.m[2][0] + viewProj.m[3][0]) * invMw;
            float mNdcY = (vacuumTargetMuzzlePos_.x * viewProj.m[0][1] + vacuumTargetMuzzlePos_.y * viewProj.m[1][1] +
                           vacuumTargetMuzzlePos_.z * viewProj.m[2][1] + viewProj.m[3][1]) * invMw;
            muzzleScreenX = (mNdcX * kHalf + kHalf) * kScreenWidth;
            muzzleScreenY = (-mNdcY * kHalf + kHalf) * kScreenHeight;
        }

        for (int i = 0; i < kVacuumStreamLineCount; ++i) {
            if (!vacuumStreamLines_[i]) continue;

            float angle = ghostAnimTimer_ * kGhostVacuumSwirlSpeed + static_cast<float>(i) * kStreamAngleStep;
            float spread = kStreamSpreadRadius * (kOne - vacuumProgress_ * kStreamVacuumShrinkRatio);
            Vector2 startPt = {
                screenX + std::cos(angle) * spread,
                screenY + std::sin(angle) * spread
            };
            Vector2 endPt = { muzzleScreenX, muzzleScreenY };

            float streamAlpha = kStreamBaseAlpha + kStreamProgressAlpha * vacuumProgress_;
            Vector4 streamColor = (i % kEvenParityModulo == 0)
                ? Vector4{ kStreamCyanRgb.x, kStreamCyanRgb.y, kStreamCyanRgb.z, streamAlpha }
                : Vector4{ kStreamWhiteRgb.x, kStreamWhiteRgb.y, kStreamWhiteRgb.z, streamAlpha };

            vacuumStreamLines_[i]->SetPoints(startPt, endPt);
            vacuumStreamLines_[i]->SetThickness(kVacuumStreamThickness);
            vacuumStreamLines_[i]->GetMaterialData()->color = streamColor;
            vacuumStreamLines_[i]->Update();
            vacuumStreamLines_[i]->Draw(kWhiteTextureName, true);
        }
    }
}

void EnemyGhostScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.35f, 0.95f, 1.0f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【敵ゴースト・吸引制御】");
    ImGui::Separator();
    ImGui::Text("幽霊状態: %s | 残寿命: %d F | スロット: %d",
        IsGhost() ? "幽霊化中 (Ghost)" : "待機", ghostLifeTimer_, ghostSlotIndex_);
    ImGui::ProgressBar(vacuumProgress_, ImVec2(kZero, kZero),
        isBeingVacuumed_ ? "吸引中 (Vacuuming)" : "吸引ゲージ");
#endif
}
