#include "Scripts/Enemy/BombProjectileScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/ReticleControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Component/Components/BoxColliderComponent.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(BombProjectileScript)

std::vector<BombProjectileScript*> BombProjectileScript::sActiveBombs_;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kHalfPi = kPi * kHalf;
    constexpr float kQuarterPi = kPi * (kHalf * kHalf);
    constexpr float kTwoPi = kPi * 2.0f;
    constexpr int kUnlitLightingMode = 0;
    constexpr int kBlinkModulo = 2;
    constexpr int kCornerCount = 4;
    constexpr int kLinesPerCorner = 2;

    constexpr float kNearClipW = 0.05f;
    constexpr float kOnScreenMargin = 24.0f;
    constexpr float kMinRingRadius = 1.0f;
    constexpr float kMinDrawScale = 0.05f;
    constexpr float kAnimTimerStep = 0.10f;
    constexpr float kBlinkFreqNormal = 5.5f;
    constexpr float kBlinkFreqUrgent = 13.0f;
    constexpr float kDiagonalCos45 = 0.70710678f;
    constexpr float kUrgentDiagThickRatio = 0.72f;
    constexpr float kUrgentPulseRingThickness = 4.2f;
    constexpr float kUrgentPulseRingMaxMul = 1.85f;
    constexpr float kUrgentPulseCycleRate = 0.16f;
    constexpr float kOrbitTiltAngleB = 1.15f;

    // 3D＆2Dカラー定数（トランスフォーマーアーケード風の高視認性 危険赤橙×鮮烈黄×白フラッシュ）
    constexpr Vector4 kCoreBaseColor = { 1.0f, 0.24f, 0.06f, 1.0f };
    constexpr Vector4 kCoreHotColor = { 1.0f, 0.92f, 0.25f, 1.0f };
    constexpr Vector4 kOrbitRingYellowColor = { 1.0f, 0.88f, 0.15f, 0.92f };
    constexpr Vector4 kOrbitRingRedColor = { 1.0f, 0.18f, 0.08f, 0.95f };
    constexpr Vector4 kLandingOuterColor = { 1.0f, 0.28f, 0.10f, 0.86f };
    constexpr Vector4 kLandingFillWarmColor = { 1.0f, 0.68f, 0.12f, 0.36f };
    constexpr Vector4 kLandingFillDangerColor = { 1.0f, 0.15f, 0.08f, 0.52f };
    constexpr Vector4 kShockwaveInterceptColor = { 1.0f, 0.82f, 0.22f, 0.95f };
    constexpr Vector4 kShockwaveLandingColor = { 1.0f, 0.20f, 0.10f, 0.95f };

    constexpr Vector4 kMarkerYellowColor = { 1.0f, 0.90f, 0.12f, 1.0f };
    constexpr Vector4 kMarkerRedColor = { 1.0f, 0.16f, 0.10f, 1.0f };
    constexpr Vector4 kMarkerWhiteColor = { 1.0f, 0.99f, 0.90f, 1.0f };
    constexpr Vector4 kBracketColor = { 1.0f, 0.74f, 0.10f, 0.98f };

    const std::string kWhiteTextureKey = "white";
    const std::string kAlphaPsoKey = "Object3D_Alpha";
    const std::string kExplosionEffectName = "Explosion";
    constexpr const char* kPlayerObjectName = "Player";
}

BombProjectileScript::BombProjectileScript()
    : ScriptComponent("BombProjectileScript") {
    sActiveBombs_.push_back(this);
}

BombProjectileScript::~BombProjectileScript() {
    auto it = std::find(sActiveBombs_.begin(), sActiveBombs_.end(), this);
    if (it != sActiveBombs_.end()) {
        sActiveBombs_.erase(it);
    }

    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
        }
    }
}

void BombProjectileScript::ClearAllBombs() {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    std::vector<GameObject*> toDestroy;
    toDestroy.reserve(sActiveBombs_.size());
    for (auto* bomb : sActiveBombs_) {
        if (bomb && bomb->GetOwner()) {
            bomb->state_ = BombState::Finished;
            bomb->GetOwner()->SetVisible(false);
            toDestroy.push_back(bomb->GetOwner());
        }
    }
    if (scene) {
        for (auto* obj : toDestroy) {
            scene->DestroyGameObject(obj);
        }
    }
}

void BombProjectileScript::Awake() {
    state_ = BombState::Flying;
    hp_ = kDefaultBombHp;
    elapsedFlightFrames_ = 0;
    chainDetonateTimer_ = 0;
    detonateEffectTimer_ = 0;
    wasInterceptedByPlayer_ = false;
    animTimer_ = kZero;
    outerDiamondAngle_ = kZero;
    innerDiamondAngle_ = kQuarterPi;
    snapIntroFrame_ = 0;
}

void BombProjectileScript::Start() {
    EnsurePhysicsAndMesh();
    Ensure3DVisuals();
    Ensure2DVisuals();
}

void BombProjectileScript::EnsurePhysicsAndMesh() {
    if (!owner_) return;

    // オーナー本体のスケールを1.0に統一し、BoxColliderの実寸(1.55m四方)と見た目の球半径(0.65m)を独立制御する
    owner_->SetScale({ kOne, kOne, kOne });

    auto* mr = owner_->GetComponent<MeshRendererComponent>();
    if (!mr) {
        mr = owner_->AddComponent<MeshRendererComponent>();
    }
    if (mr) {
        mr->SetMeshType(MeshRendererComponent::MeshType::Sphere);
        mr->SetTextureKey(kWhiteTextureKey);
        mr->SetLightingMode(kUnlitLightingMode);
        mr->SetColor(kCoreBaseColor);
        Transform meshOffset{};
        meshOffset.scale = { kVisualSphereRadius, kVisualSphereRadius, kVisualSphereRadius };
        meshOffset.rotate = { kZero, kZero, kZero };
        meshOffset.translate = { kZero, kZero, kZero };
        mr->SetOffset(meshOffset);
    }

    auto* boxCol = owner_->GetComponent<BoxColliderComponent>();
    if (!boxCol) {
        boxCol = owner_->AddComponent<BoxColliderComponent>();
    }
    if (boxCol) {
        boxCol->SetSize({ kColliderBoxSize, kColliderBoxSize, kColliderBoxSize });
        boxCol->SetCenterOffset({ kZero, kZero, kZero });
        boxCol->SetTrigger(true);
        boxCol->SetShowDebugGizmo(false);
    }
}

void BombProjectileScript::Ensure3DVisuals() {
    if (!orbitRingA_) {
        orbitRingA_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitOuterRadius, kOrbitRingInnerRadius);
        orbitRingA_->SetAutoRegisterHierarchy(false);
        orbitRingA_->Initialize(kUnlitLightingMode);
    }
    if (!orbitRingB_) {
        orbitRingB_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitOuterRadius, kOrbitRingInnerRadius);
        orbitRingB_->SetAutoRegisterHierarchy(false);
        orbitRingB_->Initialize(kUnlitLightingMode);
    }
    if (!landingOuterRing_) {
        landingOuterRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitOuterRadius, kLandingOuterRingInnerRadius);
        landingOuterRing_->SetAutoRegisterHierarchy(false);
        landingOuterRing_->Initialize(kUnlitLightingMode);
    }
    if (!landingFillRing_) {
        landingFillRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitOuterRadius, kLandingFillRingInnerRadius);
        landingFillRing_->SetAutoRegisterHierarchy(false);
        landingFillRing_->Initialize(kUnlitLightingMode);
    }
    if (!shockwaveRing_) {
        shockwaveRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitOuterRadius, kShockwaveRingInnerRadius);
        shockwaveRing_->SetAutoRegisterHierarchy(false);
        shockwaveRing_->Initialize(kUnlitLightingMode);
    }
}

void BombProjectileScript::Ensure2DVisuals() {
    if (urgentPulseRing_) return;

    urgentPulseRing_ = std::make_unique<Ring2DObject>();
    urgentPulseRing_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(urgentPulseRing_.get());

    for (int i = 0; i < kDiamondEdgeCount; ++i) {
        outerDiamondLines_[i] = std::make_unique<Line2DObject>();
        outerDiamondLines_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(outerDiamondLines_[i].get());

        innerDiamondLines_[i] = std::make_unique<Line2DObject>();
        innerDiamondLines_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(innerDiamondLines_[i].get());

        offscreenDiamondLines_[i] = std::make_unique<Line2DObject>();
        offscreenDiamondLines_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(offscreenDiamondLines_[i].get());
    }

    for (int i = 0; i < kBracketLineCount; ++i) {
        lockBrackets_[i] = std::make_unique<Line2DObject>();
        lockBrackets_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(lockBrackets_[i].get());
    }

    for (int i = 0; i < kUrgentFlashLineCount; ++i) {
        urgentFlashLines_[i] = std::make_unique<Line2DObject>();
        urgentFlashLines_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(urgentFlashLines_[i].get());
    }

    for (int i = 0; i < kOffscreenArrowLineCount; ++i) {
        offscreenArrowLines_[i] = std::make_unique<Line2DObject>();
        offscreenArrowLines_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(offscreenArrowLines_[i].get());
    }
}

void BombProjectileScript::Launch(
    const Vector3& startPos,
    const Vector3& targetPos,
    float flightSeconds,
    float arcPeakHeight) {

    startPos_ = startPos;
    targetPos_ = targetPos;

    const float dx = targetPos.x - startPos.x;
    const float dz = targetPos.z - startPos.z;
    const float horizDist = std::sqrt(dx * dx + dz * dz);

    float effectiveSec = flightSeconds;
    if (effectiveSec <= kZero) {
        const float secByAvgSpeed = horizDist / kDefaultAverageSpeedPerSec;
        const float maxSpeedPerSec = kMaxHorizontalSpeedPerFrame * kTargetFps;
        const float secByCap = horizDist / maxSpeedPerSec;
        effectiveSec = std::clamp((std::max)(secByAvgSpeed, secByCap), kMinFlightSeconds, kMaxFlightSeconds);
    } else {
        effectiveSec = std::clamp(effectiveSec, kMinFlightSeconds, kMaxFlightSeconds);
    }

    totalFlightFrames_ = (std::max)(1, static_cast<int>(effectiveSec * kTargetFps));
    elapsedFlightFrames_ = 0;

    if (arcPeakHeight <= kZero) {
        arcPeakHeight_ = std::clamp(horizDist * kArcHeightDistRatio, kMinArcPeakHeight, kMaxArcPeakHeight);
    } else {
        arcPeakHeight_ = std::clamp(arcPeakHeight, kMinArcPeakHeight, kMaxArcPeakHeight);
    }

    state_ = BombState::Flying;
    hp_ = kDefaultBombHp;
    chainDetonateTimer_ = 0;
    detonateEffectTimer_ = 0;
    snapIntroFrame_ = 0;
    isLaunched_ = true;

    if (owner_) {
        owner_->SetPosition(startPos_);
        owner_->SetVisible(true);
        EnsurePhysicsAndMesh();
    }
}

float BombProjectileScript::GetFlightProgress() const {
    if (totalFlightFrames_ <= 0) {
        return kOne;
    }
    return std::clamp(
        static_cast<float>(elapsedFlightFrames_) / static_cast<float>(totalFlightFrames_),
        kZero, kOne);
}

void BombProjectileScript::TakeDamage(int amount) {
    if (!IsTargetable() || amount <= 0) {
        return;
    }
    hp_ -= amount;
    if (hp_ <= 0) {
        hp_ = 0;
        Detonate(true);
    }
}

void BombProjectileScript::ScheduleChainDetonation(int delayFrames) {
    if (!IsTargetable()) {
        return;
    }
    const int safeDelay = (std::max)(1, delayFrames);
    if (chainDetonateTimer_ <= 0 || safeDelay < chainDetonateTimer_) {
        chainDetonateTimer_ = safeDelay;
    }
}

void BombProjectileScript::Detonate(bool interceptedByPlayer) {
    if (state_ != BombState::Flying || !owner_) {
        return;
    }

    state_ = BombState::Detonating;
    wasInterceptedByPlayer_ = interceptedByPlayer;
    detonateEffectTimer_ = kDetonateShockwaveDurationFrames;
    chainDetonateTimer_ = 0;
    hp_ = 0;

    const Vector3 blastPos = owner_->GetPosition();

    // 爆弾本体メッシュの見た目を即消し、衝撃波リング演出だけ残す
    if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
        Transform hiddenOffset = mr->GetOffset();
        hiddenOffset.scale = { kZero, kZero, kZero };
        mr->SetOffset(hiddenOffset);
    }

    // 爆発3Dエフェクト＆大量GPU火花＆カメラシェイク
    if (auto* effectMgr = EffectManager::GetInstance()) {
        EffectPlayParam explosionParam{};
        explosionParam.position = blastPos;
        const float fxScale = interceptedByPlayer ? kInterceptExplosionEffectScale : kLandingExplosionEffectScale;
        explosionParam.scale = { fxScale, fxScale, fxScale };
        explosionParam.isLoop = false;
        effectMgr->PlayEffect3D(kExplosionEffectName, explosionParam);
        effectMgr->PlayGPUEffect(blastPos, interceptedByPlayer ? kInterceptSparkCount : kLandingSparkCount);
    }

    ShakeCamera(
        interceptedByPlayer ? kInterceptShakeIntensity : kLandingShakeIntensity,
        interceptedByPlayer ? kInterceptShakeDuration : kLandingShakeDuration);

    if (interceptedByPlayer) {
        ApplyInterceptBlast(blastPos);
    } else {
        ApplyLandingBlast(blastPos);
    }
}

void BombProjectileScript::ApplyInterceptBlast(const Vector3& blastPos) {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    // 空中迎撃成功: 自機は無傷で、爆風範囲内の全生存敵へ大ダメージ 65 および強制 2 秒ダウンを適用
    ReticleControllerScript::TriggerHitMarker(true);

    const float blastRadiusSq = blastRadius_ * blastRadius_;
    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj || obj.get() == owner_ || !obj->IsVisible()) {
            continue;
        }
        auto* enemyHealth = obj->GetComponent<EnemyHealthScript>();
        if (!enemyHealth || enemyHealth->IsDead()) {
            continue;
        }
        auto* enemyAI = obj->GetComponent<EnemyAIScript>();
        if (enemyAI && enemyAI->IsGhost()) {
            continue;
        }

        const Vector3 enemyPos = obj->GetPosition();
        const float dx = enemyPos.x - blastPos.x;
        const float dy = enemyPos.y - blastPos.y;
        const float dz = enemyPos.z - blastPos.z;
        const float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq <= blastRadiusSq) {
            enemyHealth->TakeDamage(blastDamage_, false);
            if (!enemyHealth->IsDead() && enemyAI && !enemyAI->IsGhost()) {
                enemyAI->ForceDown();
            }
        }
    }

    // 近傍の他爆弾へ8フレーム遅延の連鎖誘爆を予約
    for (auto* otherBomb : sActiveBombs_) {
        if (!otherBomb || otherBomb == this || !otherBomb->IsTargetable() || !otherBomb->GetOwner()) {
            continue;
        }
        const Vector3 otherPos = otherBomb->GetOwner()->GetPosition();
        const float dx = otherPos.x - blastPos.x;
        const float dy = otherPos.y - blastPos.y;
        const float dz = otherPos.z - blastPos.z;
        if ((dx * dx + dy * dy + dz * dz) <= blastRadiusSq) {
            otherBomb->ScheduleChainDetonation(kChainDetonateDelayFrames);
        }
    }
}

void BombProjectileScript::ApplyLandingBlast(const Vector3& blastPos) {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    // 着弾爆発：着弾危険半径内に自機がいればダメージ3
    const float landingRadiusSq = landingDamageRadius_ * landingDamageRadius_;
    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj || !obj->IsVisible()) {
            continue;
        }
        if (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>()) {
            if (auto* playerHealth = obj->GetComponent<PlayerHealthScript>()) {
                const Vector3 pPos = obj->GetPosition();
                const float dx = pPos.x - blastPos.x;
                const float dz = pPos.z - blastPos.z;
                if ((dx * dx + dz * dz) <= landingRadiusSq) {
                    playerHealth->TakeDamage(landingPlayerDamage_);
                }
            }
            break;
        }
    }
}

void BombProjectileScript::OnUpdate() {
    if (!owner_ || state_ == BombState::Finished) {
        return;
    }

    auto* phaseCtrl = GamePhaseControllerScript::GetInstance();
    if (phaseCtrl) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
        if (phaseCtrl->GetCurrentPhase() != GamePhaseControllerScript::Phase::Play) {
            state_ = BombState::Finished;
            owner_->SetVisible(false);
            Destroy(owner_);
            return;
        }
    }

    animTimer_ += kAnimTimerStep;

    if (state_ == BombState::Detonating) {
        detonateEffectTimer_--;
        if (detonateEffectTimer_ <= 0) {
            state_ = BombState::Finished;
            owner_->SetVisible(false);
            Destroy(owner_);
        }
        return;
    }

    if (!isLaunched_) {
        return;
    }

    // 連鎖誘爆タイマー処理
    if (chainDetonateTimer_ > 0) {
        chainDetonateTimer_--;
        if (chainDetonateTimer_ <= 0) {
            Detonate(true);
            return;
        }
    }

    // 放物線（山なり）軌道の進行更新
    elapsedFlightFrames_++;
    const float t = GetFlightProgress();
    const float arcOffsetY = kParabolaPeakFactor * arcPeakHeight_ * t * (kOne - t);

    const Vector3 nextPos = {
        startPos_.x + (targetPos_.x - startPos_.x) * t,
        startPos_.y + (targetPos_.y - startPos_.y) * t + arcOffsetY,
        startPos_.z + (targetPos_.z - startPos_.z) * t
    };
    owner_->SetPosition(nextPos);

    // 爆弾本体の高速回転・脈動スケール・熱明滅カラー更新
    Vector3 rot = owner_->GetRotate();
    rot.x += kSpinSpeedX;
    rot.y += kSpinSpeedY;
    owner_->SetRotate(rot);

    if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
        const float pulseWave = std::sin(animTimer_ * (kOne / kAnimTimerStep) * kCorePulseSpeed);
        const float hotRatio = (pulseWave * kHalf) + kHalf;
        mr->SetColor({
            kCoreBaseColor.x + (kCoreHotColor.x - kCoreBaseColor.x) * hotRatio,
            kCoreBaseColor.y + (kCoreHotColor.y - kCoreBaseColor.y) * hotRatio,
            kCoreBaseColor.z + (kCoreHotColor.z - kCoreBaseColor.z) * hotRatio,
            kOne
        });

        const float pulsedRadius = kVisualSphereRadius * (kOne + pulseWave * kCoreScalePulseAmp);
        Transform offset = mr->GetOffset();
        offset.scale = { pulsedRadius, pulsedRadius, pulsedRadius };
        mr->SetOffset(offset);
    }

    // 視認しやすい濃い火花トレイル放出
    if ((elapsedFlightFrames_ % kTrailSparkIntervalFrames) == 0) {
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->PlayGPUEffect(nextPos, kTrailSparkCount);
        }
    }

    // 2D演出タイマー更新
    const bool isUrgent = (t >= kUrgentProgressThreshold);
    const float rotMul = isUrgent ? kUrgentRotSpeedMul : kOne;
    outerDiamondAngle_ += kOuterDiamondRotSpeed * rotMul;
    innerDiamondAngle_ += kInnerDiamondRotSpeed * rotMul;
    if (snapIntroFrame_ < kSnapIntroFrames) {
        snapIntroFrame_++;
    }

    // 着弾判定
    if (elapsedFlightFrames_ >= totalFlightFrames_) {
        Detonate(false);
    }
}

void BombProjectileScript::DrawTransparent() {
    if (!owner_ || !owner_->IsVisible() || state_ == BombState::Finished) {
        return;
    }

    Ensure3DVisuals();
    const Vector3 pos = owner_->GetPosition();

    if (state_ == BombState::Detonating) {
        if (shockwaveRing_) {
            const float progress = kOne - (static_cast<float>(detonateEffectTimer_) / static_cast<float>(kDetonateShockwaveDurationFrames));
            const float invP = kOne - progress;
            const float easeOut = kOne - (invP * invP * invP);
            const float maxRadius = wasInterceptedByPlayer_ ? blastRadius_ : landingDamageRadius_;
            const float curRadius = kShockwaveStartRadius + (maxRadius - kShockwaveStartRadius) * easeOut;

            Vector4 waveColor = wasInterceptedByPlayer_ ? kShockwaveInterceptColor : kShockwaveLandingColor;
            waveColor.w *= (invP * invP);

            shockwaveRing_->SetPosition({ pos.x, (std::max)(kLandingRingGroundY, pos.y), pos.z });
            shockwaveRing_->SetRotate({ kHalfPi, kZero, kZero });
            shockwaveRing_->SetScale({ curRadius, curRadius, kOne });
            shockwaveRing_->SetColor(waveColor);
            shockwaveRing_->Update();
            shockwaveRing_->Draw(kWhiteTextureKey, "", kAlphaPsoKey);
        }
        return;
    }

    if (!isLaunched_) {
        return;
    }

    const float t = GetFlightProgress();
    const bool isUrgent = (t >= kUrgentProgressThreshold);
    const bool blink = (static_cast<int>(animTimer_ * (isUrgent ? kBlinkFreqUrgent : kBlinkFreqNormal)) % kBlinkModulo) == 0;
    const Vector4 orbitColor = blink ? kOrbitRingYellowColor : kOrbitRingRedColor;

    // 1. 爆弾周囲を高速回転する直交2枚の3D警告ホロリング
    if (orbitRingA_) {
        orbitRingA_->SetPosition(pos);
        orbitRingA_->SetRotate({ animTimer_ * kOrbitSpinSpeed * kTargetFps * kHalf, animTimer_ * kOrbitSpinSpeed * kTargetFps, kZero });
        orbitRingA_->SetScale({ kOrbitRingRadius, kOrbitRingRadius, kOne });
        orbitRingA_->SetColor(orbitColor);
        orbitRingA_->Update();
        orbitRingA_->Draw(kWhiteTextureKey, "", kAlphaPsoKey);
    }
    if (orbitRingB_) {
        orbitRingB_->SetPosition(pos);
        orbitRingB_->SetRotate({
            kOrbitTiltAngleB - animTimer_ * kOrbitSpinSpeed * kTargetFps * kHalf,
            -animTimer_ * kOrbitSpinSpeed * kTargetFps,
            kHalfPi
        });
        orbitRingB_->SetScale({ kOrbitRingRadius, kOrbitRingRadius, kOne });
        orbitRingB_->SetColor(blink ? kOrbitRingRedColor : kOrbitRingYellowColor);
        orbitRingB_->Update();
        orbitRingB_->Draw(kWhiteTextureKey, "", kAlphaPsoKey);
    }

    // 2. 着弾予定地点の地面警告リング（外枠固定＋進行度で膨らむ内側充填リング）
    if (landingOuterRing_) {
        landingOuterRing_->SetPosition({ targetPos_.x, kLandingRingGroundY, targetPos_.z });
        landingOuterRing_->SetRotate({ kHalfPi, kZero, kZero });
        landingOuterRing_->SetScale({ landingDamageRadius_, landingDamageRadius_, kOne });
        landingOuterRing_->SetColor(blink && isUrgent ? kMarkerWhiteColor : kLandingOuterColor);
        landingOuterRing_->Update();
        landingOuterRing_->Draw(kWhiteTextureKey, "", kAlphaPsoKey);
    }
    if (landingFillRing_) {
        const float fillRadius = (std::max)(kMinDrawScale, landingDamageRadius_ * t);
        landingFillRing_->SetPosition({ targetPos_.x, kLandingRingGroundY, targetPos_.z });
        landingFillRing_->SetRotate({ kHalfPi, kZero, kZero });
        landingFillRing_->SetScale({ fillRadius, fillRadius, kOne });
        landingFillRing_->SetColor(isUrgent ? kLandingFillDangerColor : kLandingFillWarmColor);
        landingFillRing_->Update();
        landingFillRing_->Draw(kWhiteTextureKey, "", kAlphaPsoKey);
    }
}

void BombProjectileScript::Draw2D() {
    if (!owner_ || !owner_->IsVisible() || state_ != BombState::Flying || !isLaunched_) {
        return;
    }

    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing() || phaseCtrl->GetCurrentPhase() != GamePhaseControllerScript::Phase::Play) {
            return;
        }
    }

    auto* camMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = camMgr ? camMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    Ensure2DVisuals();

    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);

    const Vector3 bombPos = owner_->GetPosition();
    const Matrix4x4 viewMat = camera->GetViewMatrix();
    const Matrix4x4 viewProj = Math::Multiply(viewMat, camera->GetProjectionMatrix());

    const float w = bombPos.x * viewProj.m[0][3] + bombPos.y * viewProj.m[1][3] + bombPos.z * viewProj.m[2][3] + viewProj.m[3][3];
    const float t = GetFlightProgress();
    const bool isUrgent = (t >= kUrgentProgressThreshold);

    if (w > kNearClipW) {
        const float invW = kOne / w;
        const float ndcX = (
            bombPos.x * viewProj.m[0][0] + bombPos.y * viewProj.m[1][0] +
            bombPos.z * viewProj.m[2][0] + viewProj.m[3][0]) * invW;
        const float ndcY = (
            bombPos.x * viewProj.m[0][1] + bombPos.y * viewProj.m[1][1] +
            bombPos.z * viewProj.m[2][1] + viewProj.m[3][1]) * invW;
        const float screenX = (ndcX * kHalf + kHalf) * kScreenWidth;
        const float screenY = (-ndcY * kHalf + kHalf) * kScreenHeight;

        const bool isOnScreen = (screenX >= -kOnScreenMargin && screenX <= kScreenWidth + kOnScreenMargin &&
                                 screenY >= -kOnScreenMargin && screenY <= kScreenHeight + kOnScreenMargin);
        if (isOnScreen) {
            DrawOnScreenWarningMarker(screenX, screenY, t, isUrgent);
            return;
        }
    }

    // 画面外・カメラ後方にある場合は画面端に大型オフスクリーン警告矢印を表示
    const Vector3 camPos = camera->GetPosition();
    const Vector3 toBomb = { bombPos.x - camPos.x, bombPos.y - camPos.y, bombPos.z - camPos.z };
    const float viewX = toBomb.x * viewMat.m[0][0] + toBomb.y * viewMat.m[1][0] + toBomb.z * viewMat.m[2][0];
    const float viewY = toBomb.x * viewMat.m[0][1] + toBomb.y * viewMat.m[1][1] + toBomb.z * viewMat.m[2][1];
    const float viewZ = toBomb.x * viewMat.m[0][2] + toBomb.y * viewMat.m[1][2] + toBomb.z * viewMat.m[2][2];
    DrawOffScreenWarningArrow(viewX, viewY, viewZ, isUrgent);
}

void BombProjectileScript::DrawOnScreenWarningMarker(float screenX, float screenY, float flightProgress, bool isUrgent) {
    const float snapT = std::clamp(static_cast<float>(snapIntroFrame_) / static_cast<float>(kSnapIntroFrames), kZero, kOne);
    const float snapInv = kOne - snapT;
    const float snapEase = kOne - (snapInv * snapInv * snapInv);

    const bool blink = (static_cast<int>(animTimer_ * (isUrgent ? kBlinkFreqUrgent : kBlinkFreqNormal)) % kBlinkModulo) == 0;
    const Vector4 primaryColor = isUrgent
        ? (blink ? kMarkerWhiteColor : kMarkerRedColor)
        : (blink ? kMarkerYellowColor : kMarkerRedColor);
    const Vector4 secondaryColor = blink ? kMarkerRedColor : kMarkerYellowColor;

    const float shrinkFactor = kOne - flightProgress * kOuterDiamondUrgentShrink;
    const float outerR = kOuterDiamondBaseRadius * shrinkFactor;
    const float innerR = kInnerDiamondBaseRadius * shrinkFactor;

    // 1. 外側＆内側の逆回転二重ダイヤ警告枠
    for (int i = 0; i < kDiamondEdgeCount; ++i) {
        const float a0 = outerDiamondAngle_ + (kHalfPi * static_cast<float>(i));
        const float a1 = outerDiamondAngle_ + (kHalfPi * static_cast<float>(i + 1));
        outerDiamondLines_[i]->SetPoints(
            { screenX + std::cos(a0) * outerR, screenY + std::sin(a0) * outerR },
            { screenX + std::cos(a1) * outerR, screenY + std::sin(a1) * outerR });
        outerDiamondLines_[i]->SetThickness(kOuterDiamondThickness);
        outerDiamondLines_[i]->GetMaterialData()->color = primaryColor;
        outerDiamondLines_[i]->Update();
        outerDiamondLines_[i]->Draw(kWhiteTextureKey, true);

        const float ia0 = innerDiamondAngle_ + (kHalfPi * static_cast<float>(i));
        const float ia1 = innerDiamondAngle_ + (kHalfPi * static_cast<float>(i + 1));
        innerDiamondLines_[i]->SetPoints(
            { screenX + std::cos(ia0) * innerR, screenY + std::sin(ia0) * innerR },
            { screenX + std::cos(ia1) * innerR, screenY + std::sin(ia1) * innerR });
        innerDiamondLines_[i]->SetThickness(kInnerDiamondThickness);
        innerDiamondLines_[i]->GetMaterialData()->color = secondaryColor;
        innerDiamondLines_[i]->Update();
        innerDiamondLines_[i]->Draw(kWhiteTextureKey, true);
    }

    // 2. 四隅の収束ロックオンL字ブラケット（出現直後に2.8倍からキュッと収束）
    const float restBracketR = outerR + kBracketRadiusOffset;
    const float bracketR = restBracketR * (kSnapStartScale + (kOne - kSnapStartScale) * snapEase);
    const float rotOffset = kSnapStartRotationRad * (kOne - snapEase);
    const float cornerAngles[kCornerCount] = { -kQuarterPi, kQuarterPi, kPi - kQuarterPi, -kPi + kQuarterPi };
    const Vector4 bracketCol = (snapT < kOne) ? kMarkerWhiteColor : (isUrgent ? primaryColor : kBracketColor);

    for (int c = 0; c < kCornerCount; ++c) {
        const float ca = cornerAngles[c] + rotOffset;
        const Vector2 cornerPt = { screenX + std::cos(ca) * bracketR, screenY + std::sin(ca) * bracketR };
        const float dir1 = ca + kPi - kQuarterPi;
        const float dir2 = ca + kPi + kQuarterPi;
        const Vector2 end1 = { cornerPt.x + std::cos(dir1) * kBracketArmLength, cornerPt.y + std::sin(dir1) * kBracketArmLength };
        const Vector2 end2 = { cornerPt.x + std::cos(dir2) * kBracketArmLength, cornerPt.y + std::sin(dir2) * kBracketArmLength };

        const int idx0 = c * kLinesPerCorner;
        const int idx1 = idx0 + 1;
        lockBrackets_[idx0]->SetPoints(cornerPt, end1);
        lockBrackets_[idx0]->SetThickness(kBracketThickness);
        lockBrackets_[idx0]->GetMaterialData()->color = bracketCol;
        lockBrackets_[idx0]->Update();
        lockBrackets_[idx0]->Draw(kWhiteTextureKey, true);

        lockBrackets_[idx1]->SetPoints(cornerPt, end2);
        lockBrackets_[idx1]->SetThickness(kBracketThickness);
        lockBrackets_[idx1]->GetMaterialData()->color = bracketCol;
        lockBrackets_[idx1]->Update();
        lockBrackets_[idx1]->Draw(kWhiteTextureKey, true);
    }

    // 3. 着弾接近時（残り40%以下）の緊急クロス閃光＆連続拡張パルスリング
    if (isUrgent) {
        const float primaryHalf = kUrgentFlashPrimaryLen;
        const float diagHalf = kUrgentFlashDiagLen * kDiagonalCos45;
        urgentFlashLines_[0]->SetPoints({ screenX - primaryHalf, screenY }, { screenX + primaryHalf, screenY });
        urgentFlashLines_[1]->SetPoints({ screenX, screenY - primaryHalf }, { screenX, screenY + primaryHalf });
        urgentFlashLines_[2]->SetPoints({ screenX - diagHalf, screenY - diagHalf }, { screenX + diagHalf, screenY + diagHalf });
        urgentFlashLines_[3]->SetPoints({ screenX - diagHalf, screenY + diagHalf }, { screenX + diagHalf, screenY - diagHalf });

        for (int i = 0; i < kUrgentFlashLineCount; ++i) {
            const bool isPrimary = (i < kBlinkModulo);
            urgentFlashLines_[i]->SetThickness(isPrimary ? kUrgentFlashThickness : (kUrgentFlashThickness * kUrgentDiagThickRatio));
            urgentFlashLines_[i]->GetMaterialData()->color = isPrimary ? primaryColor : secondaryColor;
            urgentFlashLines_[i]->Update();
            urgentFlashLines_[i]->Draw(kWhiteTextureKey, true);
        }

        if (urgentPulseRing_) {
            const float cycle = std::fmod(animTimer_ * kUrgentPulseCycleRate * kTargetFps, kOne);
            const float pulseOuterR = outerR * (kOne + (kUrgentPulseRingMaxMul - kOne) * cycle);
            const float pulseInnerR = (std::max)(kMinRingRadius, pulseOuterR - kUrgentPulseRingThickness);
            Vector4 pulseColor = kMarkerRedColor;
            pulseColor.w = kOne - cycle;
            urgentPulseRing_->SetRadii(pulseOuterR, pulseInnerR);
            urgentPulseRing_->GetMaterialData()->color = pulseColor;
            urgentPulseRing_->SetPosition({ screenX - pulseOuterR, screenY - pulseOuterR, kZero });
            urgentPulseRing_->Update();
            urgentPulseRing_->Draw(kWhiteTextureKey, true);
        }
    }
}

void BombProjectileScript::DrawOffScreenWarningArrow(float viewX, float viewY, float viewZ, bool isUrgent) {
    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);
    const float halfW = kScreenWidth * kHalf;
    const float halfH = kScreenHeight * kHalf;

    // ビュー空間の方向をスクリーン2D方向へ変換（カメラ後方時は左右を強調して下側へ押し出す）
    float dirX = viewX;
    float dirY = -viewY;
    if (viewZ <= kZero && std::abs(dirX) < kEpsilon && std::abs(dirY) < kEpsilon) {
        dirY = kOne;
    }

    const float dirLen = std::sqrt(dirX * dirX + dirY * dirY);
    if (dirLen <= kEpsilon) {
        return;
    }
    dirX /= dirLen;
    dirY /= dirLen;

    const float maxBoundX = halfW - kOffscreenEdgeMargin;
    const float maxBoundY = halfH - kOffscreenEdgeMargin;
    const float scaleX = (std::abs(dirX) > kEpsilon) ? (maxBoundX / std::abs(dirX)) : maxBoundX;
    const float scaleY = (std::abs(dirY) > kEpsilon) ? (maxBoundY / std::abs(dirY)) : maxBoundY;
    const float edgeDist = (std::min)(scaleX, scaleY);

    const Vector2 tipPos = { halfW + dirX * edgeDist, halfH + dirY * edgeDist };
    const float screenAngle = std::atan2(dirX, -dirY);

    const bool blink = (static_cast<int>(animTimer_ * (isUrgent ? kBlinkFreqUrgent : kBlinkFreqNormal)) % kBlinkModulo) == 0;
    const Vector4 arrowColor = blink ? kMarkerYellowColor : kMarkerRedColor;

    // 画面端へ向かう大型V字警告矢印
    const float leftAngle = screenAngle + kOffscreenArrowWingAngle;
    const float rightAngle = screenAngle - kOffscreenArrowWingAngle;
    const Vector2 wingL = {
        tipPos.x + std::sin(leftAngle) * kOffscreenArrowWingLen,
        tipPos.y - std::cos(leftAngle) * kOffscreenArrowWingLen
    };
    const Vector2 wingR = {
        tipPos.x + std::sin(rightAngle) * kOffscreenArrowWingLen,
        tipPos.y - std::cos(rightAngle) * kOffscreenArrowWingLen
    };

    offscreenArrowLines_[0]->SetPoints(tipPos, wingL);
    offscreenArrowLines_[1]->SetPoints(tipPos, wingR);
    for (int i = 0; i < kOffscreenArrowLineCount; ++i) {
        offscreenArrowLines_[i]->SetThickness(kOffscreenArrowThickness);
        offscreenArrowLines_[i]->GetMaterialData()->color = arrowColor;
        offscreenArrowLines_[i]->Update();
        offscreenArrowLines_[i]->Draw(kWhiteTextureKey, true);
    }

    // 矢印内側の小型警告ダイヤ（爆弾アイコン）
    const Vector2 iconCenter = {
        tipPos.x - dirX * kOffscreenDiamondBackOffset,
        tipPos.y - dirY * kOffscreenDiamondBackOffset
    };
    const Vector4 iconColor = blink ? kMarkerWhiteColor : kMarkerYellowColor;
    for (int i = 0; i < kDiamondEdgeCount; ++i) {
        const float a0 = kHalfPi * static_cast<float>(i);
        const float a1 = kHalfPi * static_cast<float>(i + 1);
        offscreenDiamondLines_[i]->SetPoints(
            { iconCenter.x + std::cos(a0) * kOffscreenDiamondRadius, iconCenter.y + std::sin(a0) * kOffscreenDiamondRadius },
            { iconCenter.x + std::cos(a1) * kOffscreenDiamondRadius, iconCenter.y + std::sin(a1) * kOffscreenDiamondRadius });
        offscreenDiamondLines_[i]->SetThickness(kInnerDiamondThickness);
        offscreenDiamondLines_[i]->GetMaterialData()->color = iconColor;
        offscreenDiamondLines_[i]->Update();
        offscreenDiamondLines_[i]->Draw(kWhiteTextureKey, true);
    }
}

void BombProjectileScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.58f, 0.14f, 1.0f };
    constexpr float kPercentScale = 100.0f;
    ImGui::TextColored(kHeaderColor, "【空中撃ち落とし対応 投擲爆弾 (BombProjectile)】");
    ImGui::Separator();
    ImGui::Text("飛行進捗: %.0f %% (%d / %d F)", GetFlightProgress() * kPercentScale, elapsedFlightFrames_, totalFlightFrames_);
    ImGui::Text("HP: %d | 迎撃爆風: %.1f m (Dmg %d) | 着弾範囲: %.1f m (Dmg %d)",
        hp_, blastRadius_, blastDamage_, landingDamageRadius_, landingPlayerDamage_);
#endif
}
