#include "Scripts/Player/PlayerGunViewModelScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerGhostVacuumScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/PlayerWeaponScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Zuizui.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/3d/Model/ModelObject.h"
#include "Engine/Graphics/Objects/3d/Line/LineObject.h"
#include "Engine/Graphics/Objects/3d/Cube/CubeObject.h"
#include "Engine/Graphics/Objects/3d/Cone/ConeObject.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/Effect/GPU/GPUParticleObject.h"
#include "Engine/Graphics/Objects/Effect/GPU/GPUParticleSetting.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(PlayerGunViewModelScript)

namespace {
    constexpr float kEpsilon = 0.0001f;
    constexpr float kHalf = 0.5f;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kHalfPi = kPi * kHalf;
    constexpr float kTwoPi = kPi * 2.0f;
    constexpr float kDefaultDeltaTime = 1.0f / 60.0f;
    constexpr int kFullCircleDegrees = 360;
    constexpr float kDegToRad = kPi / 180.0f;
    constexpr int kLitLightingMode = 2;
    constexpr int kUnlitLightingMode = 0;
    constexpr float kUnitSize = 1.0f;
    constexpr float kZeroSize = 0.0f;
    constexpr Vector3 kDefaultForwardDir = { 0.0f, 0.0f, 1.0f };
}

PlayerGunViewModelScript::PlayerGunViewModelScript()
    : ScriptComponent("PlayerGunViewModelScript") {
}

PlayerGunViewModelScript::~PlayerGunViewModelScript() {
    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }
    muzzleFlameOuter_.reset();
    muzzleFlameCore_.reset();
    muzzleCoreDisc_.reset();
    muzzleGpuParticle_.reset();
    magazineModel_.reset();
    gunModel_.reset();
}

void PlayerGunViewModelScript::Awake() {
    gunRecoilProgress_ = 0.0f;
    dryFireShakeProgress_ = 0.0f;
    isGunVisible_ = true;
    muzzleFlashTimer_ = 0;
    isMuzzleFlashTriggeredThisFrame_ = false;
    muzzleFlashRotation_ = 0.0f;
    EnsureGunModel();
}

void PlayerGunViewModelScript::Start() {
}

void PlayerGunViewModelScript::OnUpdate() {
    if (!owner_) {
        return;
    }

    // 自機が死亡または溶解演出中の場合は更新を停止
    if (auto* healthScript = owner_->GetComponent<PlayerHealthScript>()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) {
            return;
        }
    }

    // レベルアップ3択選択中は更新を一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // マズルフラッシュタイマーの減衰（今フレーム新規トリガー分はそのまま点灯させる）
    if (isMuzzleFlashTriggeredThisFrame_) {
        isMuzzleFlashTriggeredThisFrame_ = false;
    } else if (muzzleFlashTimer_ > 0) {
        muzzleFlashTimer_--;
    }

    // 手持ちGunモデル・マガジン・マズル火炎のTransform更新
    UpdateGunTransform();

    // 銃口専用GPUパーティクルエミッターのシミュレーション更新
    if (muzzleGpuParticle_) {
        muzzleGpuParticle_->Update(kDefaultDeltaTime);
    }
}

void PlayerGunViewModelScript::TriggerRecoil(float intensity) {
    gunRecoilProgress_ = (std::max)(gunRecoilProgress_, intensity);
}

void PlayerGunViewModelScript::TriggerDryFireKick() {
    dryFireShakeProgress_ = kFullRecoilIntensity;
}

void PlayerGunViewModelScript::TriggerMuzzleFlash(const Vector3& forwardDir, const Vector3& inheritedVelocity) {
    if (!isGunVisible_) {
        return;
    }

    muzzleFlashTimer_ = kMuzzleFlashDuration;
    isMuzzleFlashTriggeredThisFrame_ = true;
    muzzleFlashRotation_ = static_cast<float>(rand() % kFullCircleDegrees) * kDegToRad;

    Vector3 muzzleWorldPos = GetMuzzleWorldPosition();

    EnsureGunModel();
    if (muzzleGpuParticle_ && muzzleFlashGpuCount_ > 0) {
        Vector3 smokeSpawnPos = {
            muzzleWorldPos.x + forwardDir.x * muzzleSmokeForwardOffset_,
            muzzleWorldPos.y + forwardDir.y * muzzleSmokeForwardOffset_,
            muzzleWorldPos.z + forwardDir.z * muzzleSmokeForwardOffset_
        };

        GPUParticleSetting s;
        s.name = "MuzzleGasSmoke";
        s.textureKey = "circle";
        s.emitterPosition = smokeSpawnPos;
        s.minLifeTime = muzzleSmokeLifeMax_ * kSmokeLifeMinRatio;
        s.maxLifeTime = muzzleSmokeLifeMax_;
        s.startScale = { muzzleSmokeScaleStart_, muzzleSmokeScaleStart_, muzzleSmokeScaleStart_ };
        s.endScale = { muzzleSmokeScaleEnd_, muzzleSmokeScaleEnd_, muzzleSmokeScaleEnd_ };
        s.startColor = smokeStartColor_;
        s.endColor = smokeEndColor_;
        s.gravity = kSmokeGravity;
        s.killAtY = kSmokeKillAtY;
        s.isAutoSpawning = false;
        s.spawnRatePerSec = kZeroSize;
        s.blendMode = kSmokeBlendNormal;

        float minSpd = muzzleSmokeSpeed_ * kSmokeMinSpeedRatio;
        float maxSpd = muzzleSmokeSpeed_ * kSmokeMaxSpeedRatio;
        s.minVelocity = {
            inheritedVelocity.x + forwardDir.x * minSpd - muzzleSmokeSpread_,
            inheritedVelocity.y + forwardDir.y * minSpd - muzzleSmokeSpread_,
            inheritedVelocity.z + forwardDir.z * minSpd - muzzleSmokeSpread_
        };
        s.maxVelocity = {
            inheritedVelocity.x + forwardDir.x * maxSpd + muzzleSmokeSpread_,
            inheritedVelocity.y + forwardDir.y * maxSpd + muzzleSmokeSpread_,
            inheritedVelocity.z + forwardDir.z * maxSpd + muzzleSmokeSpread_
        };

        muzzleGpuParticle_->ApplySetting(s);
        muzzleGpuParticle_->SetPosition(smokeSpawnPos);
        muzzleGpuParticle_->EmitBurst(muzzleFlashGpuCount_);
    }
}

void PlayerGunViewModelScript::EnsureGunModel() {
    if (!gunModel_) {
        gunModel_ = std::make_unique<ModelObject>();
        gunModel_->SetAutoRegisterHierarchy(false);
        gunModel_->Initialize(kLitLightingMode);
        gunModel_->SetColor(gunColor_);
        gunModel_->SetScale(gunScale_);
    }

    if (!muzzleFlameOuter_) {
        muzzleFlameOuter_ = std::make_unique<ConeObject>();
        muzzleFlameOuter_->SetAutoRegisterHierarchy(false);
        muzzleFlameOuter_->SetRadius(kUnitSize);
        muzzleFlameOuter_->SetHeight(kUnitSize);
        muzzleFlameOuter_->Initialize(kUnlitLightingMode);
        muzzleFlameOuter_->SetColor(flameOuterColor_);
    }

    if (!muzzleFlameCore_) {
        muzzleFlameCore_ = std::make_unique<ConeObject>();
        muzzleFlameCore_->SetAutoRegisterHierarchy(false);
        muzzleFlameCore_->SetRadius(kUnitSize);
        muzzleFlameCore_->SetHeight(kUnitSize);
        muzzleFlameCore_->Initialize(kUnlitLightingMode);
        muzzleFlameCore_->SetColor(flameCoreColor_);
    }

    if (!muzzleCoreDisc_) {
        constexpr uint32_t kCoreDivide = 16;
        constexpr float kCoreOuter = 1.0f;
        constexpr float kCoreInner = 0.0f;
        muzzleCoreDisc_ = std::make_unique<FlatRingObject>(kCoreDivide, kCoreOuter, kCoreInner);
        muzzleCoreDisc_->SetAutoRegisterHierarchy(false);
        muzzleCoreDisc_->Initialize(kUnlitLightingMode);
        muzzleCoreDisc_->SetColor(coreDiscColor_);
    }

    if (!muzzleGpuParticle_) {
        muzzleGpuParticle_ = std::make_unique<GPUParticleObject>();
        muzzleGpuParticle_->Initialize(kDefaultMuzzleMaxParticles);
    }

    if (!magazineModel_) {
        magazineModel_ = std::make_unique<CubeObject>();
        magazineModel_->SetAutoRegisterHierarchy(false);
        magazineModel_->Initialize(kLitLightingMode);
        magazineModel_->SetSize(kMagazineSize);
        magazineModel_->SetColor(kMagazineColor);
    }
}

void PlayerGunViewModelScript::UpdateGunTransform() {
    EnsureGunModel();
    if (!gunModel_) return;

    // エリアクリア演出中はFPS手持ち銃およびマガジンを非表示化
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        if (areaClear->IsClearing()) {
            isGunVisible_ = false;
            gunModel_->SetScale({ kZeroSize, kZeroSize, kZeroSize });
            gunModel_->Update();
            if (magazineModel_) {
                magazineModel_->SetScale({ kZeroSize, kZeroSize, kZeroSize });
                magazineModel_->Update();
            }
            return;
        }
    }

    // リコイル回復
    if (gunRecoilProgress_ > kProgressZeroThreshold) {
        gunRecoilProgress_ += (kZeroSize - gunRecoilProgress_) * kGunRecoilRecovery;
    } else {
        gunRecoilProgress_ = kZeroSize;
    }

    // 空撃ち微振動回復
    if (dryFireShakeProgress_ > kProgressZeroThreshold) {
        dryFireShakeProgress_ += (kZeroSize - dryFireShakeProgress_) * kDryFireRecovery;
    } else {
        dryFireShakeProgress_ = kZeroSize;
    }

    // FPS視点用のアクティブカメラを取得
    auto* cameraMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;
    if (!camera) return;

    Vector3 camPos = camera->GetPosition();
    Vector3 camRot = camera->GetRotation();

    isGunVisible_ = true;

    Matrix4x4 rotMat = Math::MakeRotateMatrix(camRot.x, camRot.y, camRot.z);
    Vector3 camRight   = { rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] };
    Vector3 camUp      = { rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] };
    Vector3 camForward = { rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] };

    float recoilKick = gunRecoilProgress_ * kGunRecoilKickbackZ;
    float recoilPitch = gunRecoilProgress_ * kGunRecoilPitch;
    float dryKick = dryFireShakeProgress_ * kDryFireKickbackZ;
    float dryPitch = dryFireShakeProgress_ * kDryFireKickPitch;

    // 兄弟スクリプトからリロード・吸引・進行方向を取得
    const PlayerControllerScript* playerCtrl = owner_ ? owner_->GetComponent<PlayerControllerScript>() : nullptr;
    const PlayerWeaponScript* weaponScript = owner_ ? owner_->GetComponent<PlayerWeaponScript>() : nullptr;
    const PlayerGhostVacuumScript* vacuumScript = owner_ ? owner_->GetComponent<PlayerGhostVacuumScript>() : nullptr;
    int reloadTimer = weaponScript ? weaponScript->GetReloadTimer() : 0;
    int reloadDuration = weaponScript ? weaponScript->GetReloadDuration() : 0;
    bool isVacuuming = vacuumScript ? vacuumScript->IsVacuuming() : false;
    float vacuumAnimPhase = vacuumScript ? vacuumScript->GetVacuumAnimPhase() : kZeroSize;
    Vector3 fallbackDir = playerCtrl ? playerCtrl->GetDirection() : kDefaultForwardDir;

    // リロード演出モーション
    float reloadOffsetY = kZeroSize;
    float reloadPitch = kZeroSize;
    float reloadRoll = kZeroSize;

    if (reloadTimer > 0 && reloadDuration > 0) {
        float t = kUnitSize - static_cast<float>(reloadTimer) / static_cast<float>(reloadDuration);
        float curve = std::sin(t * kPi);
        reloadOffsetY = curve * kReloadDownOffsetY;
        reloadPitch   = curve * kReloadTiltPitch;
        reloadRoll    = curve * kReloadTiltRoll;

        if (t >= kReloadTapStartT && t <= kReloadTapEndT) {
            float tapRange = kReloadTapEndT - kReloadTapStartT;
            float tapT = (t - kReloadTapStartT) / tapRange;
            float tapKnock = std::sin(tapT * kPi) * kReloadTapKnockAmp;
            reloadOffsetY += tapKnock;
        }
    }

    float vacuumVib = isVacuuming
        ? (std::sin(vacuumAnimPhase * kTwoPi * kVacuumGunVibrationFreq) * kVacuumGunVibrationAmp)
        : kZeroSize;

    float totalKick = recoilKick + dryKick + vacuumVib;
    float totalOffsetY = gunOffset_.y + reloadOffsetY + vacuumVib * kVacuumVerticalVibRatio;

    Vector3 gunWorldPos = {
        camPos.x + camRight.x * gunOffset_.x + camUp.x * totalOffsetY + camForward.x * (gunOffset_.z + totalKick),
        camPos.y + camRight.y * gunOffset_.x + camUp.y * totalOffsetY + camForward.y * (gunOffset_.z + totalKick),
        camPos.z + camRight.z * gunOffset_.x + camUp.z * totalOffsetY + camForward.z * (gunOffset_.z + totalKick)
    };

    float clientW = static_cast<float>(WindowApp::kClientWidth);
    float clientH = static_cast<float>(WindowApp::kClientHeight);

    Vector3 rayStart = camPos;
    Vector3 rayDir = fallbackDir;
    camera->CreateRay(Vector2{ clientW * kHalf, clientH * kHalf }, clientW, clientH, rayStart, rayDir);

    float hLen = std::sqrt(rayDir.x * rayDir.x + rayDir.z * rayDir.z);
    float bulletYaw = std::atan2(rayDir.x, rayDir.z);
    float bulletPitch = -std::atan2(rayDir.y, hLen > kEpsilon ? hLen : kEpsilon);

    Vector3 gunWorldRot = {
        bulletPitch + gunRotation_.x + recoilPitch + dryPitch + reloadPitch,
        bulletYaw + gunRotation_.y,
        camRot.z + gunRotation_.z + reloadRoll
    };

    gunModel_->SetPosition(gunWorldPos);
    gunModel_->SetRotate(gunWorldRot);
    gunModel_->SetScale(gunScale_);
    gunModel_->SetColor(gunColor_);
    gunModel_->Update();

    // 3Dマガジン交換アニメーションの更新
    if (magazineModel_) {
        if (reloadTimer > 0 && reloadDuration > 0 && isGunVisible_) {
            float t = kUnitSize - static_cast<float>(reloadTimer) / static_cast<float>(reloadDuration);

            Matrix4x4 gunRotM = Math::MakeRotateMatrix(gunWorldRot.x, gunWorldRot.y, gunWorldRot.z);
            Vector3 gunR = { gunRotM.m[0][0], gunRotM.m[0][1], gunRotM.m[0][2] };
            Vector3 gunU = { gunRotM.m[1][0], gunRotM.m[1][1], gunRotM.m[1][2] };
            Vector3 gunF = { gunRotM.m[2][0], gunRotM.m[2][1], gunRotM.m[2][2] };

            Vector3 baseMagPos = {
                gunWorldPos.x + gunR.x * kMagRelativeOffset.x + gunU.x * kMagRelativeOffset.y + gunF.x * kMagRelativeOffset.z,
                gunWorldPos.y + gunR.y * kMagRelativeOffset.x + gunU.y * kMagRelativeOffset.y + gunF.y * kMagRelativeOffset.z,
                gunWorldPos.z + gunR.z * kMagRelativeOffset.x + gunU.z * kMagRelativeOffset.y + gunF.z * kMagRelativeOffset.z
            };

            if (t < kMagDropEndT) {
                float dropT = t / kMagDropEndT;
                float dropDist = dropT * dropT * kMagDropDist;
                Vector3 magPos = {
                    baseMagPos.x - gunU.x * dropDist,
                    baseMagPos.y - gunU.y * dropDist,
                    baseMagPos.z - gunU.z * dropDist
                };
                magazineModel_->SetPosition(magPos);
                magazineModel_->SetRotate(gunWorldRot);
                magazineModel_->SetScale({ kUnitSize, kUnitSize, kUnitSize });
                magazineModel_->SetColor(kMagazineColor);
                magazineModel_->Update();
            } else if (t >= kMagInsertStartT && t < kMagInsertEndT) {
                float insertSpan = kMagInsertEndT - kMagInsertStartT;
                float insertT = (t - kMagInsertStartT) / insertSpan;
                float easeInsert = insertT * insertT;
                float remainDist = (kUnitSize - easeInsert) * kMagInsertStartDist;
                Vector3 magPos = {
                    baseMagPos.x - gunU.x * remainDist,
                    baseMagPos.y - gunU.y * remainDist,
                    baseMagPos.z - gunU.z * remainDist
                };
                magazineModel_->SetPosition(magPos);
                magazineModel_->SetRotate(gunWorldRot);
                magazineModel_->SetScale({ kUnitSize, kUnitSize, kUnitSize });
                magazineModel_->SetColor(kMagazineColor);
                magazineModel_->Update();
            } else {
                magazineModel_->SetScale({ kZeroSize, kZeroSize, kZeroSize });
                magazineModel_->Update();
            }
        } else {
            magazineModel_->SetScale({ kZeroSize, kZeroSize, kZeroSize });
            magazineModel_->Update();
        }
    }

    // 3Dジェット火炎マズルフラッシュのTransform更新
    if (muzzleFlashTimer_ > 0 && isGunVisible_) {
        Vector3 muzzleWorldPos = GetMuzzleWorldPosition();

        Matrix4x4 gunRotMat = Math::MakeRotateMatrix(gunWorldRot.x, gunWorldRot.y, gunWorldRot.z);
        Vector3 gunForward = { gunRotMat.m[2][0], gunRotMat.m[2][1], gunRotMat.m[2][2] };

        Vector3 flashPos = {
            muzzleWorldPos.x + gunForward.x * muzzleFlashForwardOffset_,
            muzzleWorldPos.y + gunForward.y * muzzleFlashForwardOffset_,
            muzzleWorldPos.z + gunForward.z * muzzleFlashForwardOffset_
        };

        float progress = static_cast<float>(muzzleFlashTimer_) / static_cast<float>(kMuzzleFlashDuration);

        // 1. アウター円錐火炎コーン
        float outerLen = muzzleFlameLength_ * progress;
        float outerRad = muzzleFlameRadius_ * progress;
        Vector3 outerCenter = {
            flashPos.x + gunForward.x * (outerLen * kHalf),
            flashPos.y + gunForward.y * (outerLen * kHalf),
            flashPos.z + gunForward.z * (outerLen * kHalf)
        };
        if (muzzleFlameOuter_) {
            muzzleFlameOuter_->SetPosition(outerCenter);
            muzzleFlameOuter_->SetScale({ outerRad, outerLen, outerRad });
            muzzleFlameOuter_->SetRotate({ gunWorldRot.x + kHalfPi, gunWorldRot.y, gunWorldRot.z + muzzleFlashRotation_ });
            muzzleFlameOuter_->SetColor(flameOuterColor_);
            muzzleFlameOuter_->Update();
        }

        // 2. インナー高温コアコーン
        float coreLen = outerLen * muzzleCoreRatio_;
        float coreRad = outerRad * muzzleCoreRatio_;
        Vector3 coreCenter = {
            flashPos.x + gunForward.x * (coreLen * kHalf),
            flashPos.y + gunForward.y * (coreLen * kHalf),
            flashPos.z + gunForward.z * (coreLen * kHalf)
        };
        if (muzzleFlameCore_) {
            muzzleFlameCore_->SetPosition(coreCenter);
            muzzleFlameCore_->SetScale({ coreRad, coreLen, coreRad });
            muzzleFlameCore_->SetRotate({ gunWorldRot.x + kHalfPi, gunWorldRot.y, gunWorldRot.z + muzzleFlashRotation_ });
            muzzleFlameCore_->SetColor(flameCoreColor_);
            muzzleFlameCore_->Update();
        }

        // 3. 銃口白熱発光ディスク
        if (muzzleCoreDisc_) {
            float discScale = outerRad * kMuzzleDiscScaleRatio;
            muzzleCoreDisc_->SetPosition(flashPos);
            muzzleCoreDisc_->SetScale({ discScale, discScale, kUnitSize });
            muzzleCoreDisc_->SetRotate({ gunWorldRot.x, gunWorldRot.y, gunWorldRot.z + muzzleFlashRotation_ });
            muzzleCoreDisc_->SetColor(coreDiscColor_);
            muzzleCoreDisc_->Update();
        }
    }
}

Vector3 PlayerGunViewModelScript::ComputeMuzzleWorldPosition(bool includeRecoil) const {
    auto* cameraMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;
    if (!camera) {
        if (owner_) {
            Vector3 pos = owner_->GetPosition();
            return { pos.x, pos.y + kDefaultPlayerMuzzleHeight, pos.z };
        }
        return { kZeroSize, kZeroSize, kZeroSize };
    }

    const Vector3 camPos = camera->GetPosition();
    const Vector3 camRot = camera->GetRotation();

    const Matrix4x4 rotMat = Math::MakeRotateMatrix(camRot.x, camRot.y, camRot.z);
    const Vector3 camRight   = { rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] };
    const Vector3 camUp      = { rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] };
    const Vector3 camForward = { rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] };

    const float recoilKick = includeRecoil ? (gunRecoilProgress_ * kGunRecoilKickbackZ) : kZeroSize;
    const float recoilPitch = includeRecoil ? (gunRecoilProgress_ * kGunRecoilPitch) : kZeroSize;

    const Vector3 gunWorldPos = {
        camPos.x + camRight.x * gunOffset_.x + camUp.x * gunOffset_.y + camForward.x * (gunOffset_.z + recoilKick),
        camPos.y + camRight.y * gunOffset_.x + camUp.y * gunOffset_.y + camForward.y * (gunOffset_.z + recoilKick),
        camPos.z + camRight.z * gunOffset_.x + camUp.z * gunOffset_.y + camForward.z * (gunOffset_.z + recoilKick)
    };

    const float clientW = static_cast<float>(WindowApp::kClientWidth);
    const float clientH = static_cast<float>(WindowApp::kClientHeight);

    const PlayerControllerScript* playerCtrl = owner_ ? owner_->GetComponent<PlayerControllerScript>() : nullptr;
    Vector3 rayStart = camPos;
    Vector3 rayDir = playerCtrl ? playerCtrl->GetDirection() : kDefaultForwardDir;
    camera->CreateRay(Vector2{ clientW * kHalf, clientH * kHalf }, clientW, clientH, rayStart, rayDir);

    const float hLen = std::sqrt(rayDir.x * rayDir.x + rayDir.z * rayDir.z);
    const float bulletYaw = std::atan2(rayDir.x, rayDir.z);
    const float bulletPitch = -std::atan2(rayDir.y, hLen > kEpsilon ? hLen : kEpsilon);

    const Vector3 gunWorldRot = {
        bulletPitch + gunRotation_.x + recoilPitch,
        bulletYaw + gunRotation_.y,
        camRot.z + gunRotation_.z
    };

    const Matrix4x4 gunWorldMatrix = Math::MakeAffineMatrix(gunScale_, gunWorldRot, gunWorldPos);
    return Math::Transform(gunWorldMatrix, gunMuzzleOffset_);
}

Vector3 PlayerGunViewModelScript::GetMuzzleWorldPosition() const {
    return ComputeMuzzleWorldPosition(true);
}

Vector3 PlayerGunViewModelScript::GetStableMuzzleWorldPosition() const {
    return ComputeMuzzleWorldPosition(false);
}

void PlayerGunViewModelScript::Draw() {
    if (!owner_) return;

    if (auto* healthScript = owner_->GetComponent<PlayerHealthScript>()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) return;
    }

    const PlayerControllerScript* playerCtrl = owner_->GetComponent<PlayerControllerScript>();
    const PlayerWeaponScript* weaponScript = owner_->GetComponent<PlayerWeaponScript>();
    bool isAutoMoving = playerCtrl ? playerCtrl->IsAutoMoving() : false;
    bool isReloading = weaponScript ? weaponScript->IsReloading() : false;

    if (!isAutoMoving || !isGunVisible_) return;

    EnsureGunModel();
    if (gunModel_) {
        gunModel_->Draw(kGunModelKey, "white");
    }

    if (magazineModel_ && isReloading) {
        magazineModel_->Draw("white");
    }

    if (muzzleFlashTimer_ > 0) {
        if (muzzleFlameOuter_) {
            muzzleFlameOuter_->Draw("white");
        }
        if (muzzleFlameCore_) {
            muzzleFlameCore_->Draw("white");
        }
        if (muzzleCoreDisc_) {
            muzzleCoreDisc_->Draw("white");
        }
    }
}

void PlayerGunViewModelScript::DrawMuzzleSmoke3D() {
    if (!owner_) return;

    if (auto* healthScript = owner_->GetComponent<PlayerHealthScript>()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) return;
    }

    const PlayerControllerScript* playerCtrl = owner_->GetComponent<PlayerControllerScript>();
    bool isAutoMoving = playerCtrl ? playerCtrl->IsAutoMoving() : false;
    if (!isAutoMoving || !isGunVisible_) return;

    if (muzzleGpuParticle_) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                auto* cmdList = dxCommon->GetCommandList();
                muzzleGpuParticle_->DispatchCompute(cmdList);
                muzzleGpuParticle_->Draw(cmdList, "circle", ParticleBlendMode::Normal);
            }
        }
    }
}

void PlayerGunViewModelScript::ResetVisualSettings() {
    gunOffset_ = kGunDefaultOffset;
    gunRotation_ = kGunDefaultRotation;
    gunScale_ = kGunDefaultScale;
    gunColor_ = kGunDefaultColor;
    gunMuzzleOffset_ = kDefaultGunMuzzleOffset;
    muzzleFlameLength_ = kDefaultMuzzleFlameLength;
    muzzleFlameRadius_ = kDefaultMuzzleFlameRadius;
    muzzleCoreRatio_ = kDefaultMuzzleCoreRatio;
    muzzleFlashForwardOffset_ = kDefaultMuzzleFlashForwardOffset;
    muzzleSmokeSpeed_ = kDefaultMuzzleSmokeSpeed;
    muzzleSmokeSpread_ = kDefaultMuzzleSmokeSpread;
    muzzleSmokeForwardOffset_ = kDefaultMuzzleSmokeForwardOffset;
    muzzleSmokeScaleStart_ = kDefaultMuzzleSmokeScaleStart;
    muzzleSmokeScaleEnd_ = kDefaultMuzzleSmokeScaleEnd;
    muzzleSmokeLifeMax_ = kDefaultMuzzleSmokeLifeMax;
    muzzleFlashGpuCount_ = kDefaultMuzzleFlashGpuParticleCount;
    flameOuterColor_ = kDefaultFlameOuterColor;
    flameCoreColor_ = kDefaultFlameCoreColor;
    coreDiscColor_ = kDefaultCoreDiscColor;
    smokeStartColor_ = kDefaultSmokeStartColor;
    smokeEndColor_ = kDefaultSmokeEndColor;
}

void PlayerGunViewModelScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kGunHeaderColor = { 0.8f, 0.4f, 1.0f, 1.0f };
    constexpr ImVec4 kMuzzleHeaderColor = { 1.0f, 0.6f, 0.2f, 1.0f };
    constexpr ImVec4 kColorHeaderColor = { 1.0f, 0.8f, 0.3f, 1.0f };
    constexpr int kGpuFlashCountDragStep = 1;
    constexpr int kMinGpuFlashCount = 0;
    constexpr int kMaxGpuFlashCount = 100;
    constexpr float kOffsetDragSpeed = 0.01f;
    constexpr float kOffsetMin = -2.0f;
    constexpr float kOffsetMax = 2.0f;
    constexpr float kMuzzleOffsetMax = 3.0f;
    constexpr float kRotationDragSpeed = 0.02f;
    constexpr float kScaleDragSpeed = 0.01f;
    constexpr float kScaleMin = 0.01f;
    constexpr float kScaleMax = 5.0f;
    constexpr float kFlameLengthSpeed = 0.005f;
    constexpr float kFlameLengthMin = 0.05f;
    constexpr float kFlameLengthMax = 0.60f;
    constexpr float kFlameRadiusSpeed = 0.002f;
    constexpr float kFlameRadiusMin = 0.01f;
    constexpr float kFlameRadiusMax = 0.20f;
    constexpr float kCoreRatioSpeed = 0.01f;
    constexpr float kCoreRatioMin = 0.2f;
    constexpr float kCoreRatioMax = 0.9f;
    constexpr float kFlashForwardSpeed = 0.005f;
    constexpr float kFlashForwardMin = -0.1f;
    constexpr float kFlashForwardMax = 0.3f;
    constexpr float kSmokeSpeedDrag = 0.2f;
    constexpr float kSmokeSpeedMin = 0.5f;
    constexpr float kSmokeSpeedMax = 30.0f;
    constexpr float kSmokeSpreadDrag = 0.1f;
    constexpr float kSmokeSpreadMin = 0.0f;
    constexpr float kSmokeSpreadMax = 5.0f;
    constexpr float kSmokeForwardDrag = 0.005f;
    constexpr float kSmokeForwardMin = 0.0f;
    constexpr float kSmokeForwardMax = 0.5f;
    constexpr float kSmokeScaleStartDrag = 0.002f;
    constexpr float kSmokeScaleStartMin = 0.005f;
    constexpr float kSmokeScaleStartMax = 0.10f;
    constexpr float kSmokeScaleEndDrag = 0.005f;
    constexpr float kSmokeScaleEndMin = 0.02f;
    constexpr float kSmokeScaleEndMax = 0.40f;
    constexpr float kSmokeLifeDrag = 0.01f;
    constexpr float kSmokeLifeMin = 0.05f;
    constexpr float kSmokeLifeMax = 0.60f;

    ImGui::TextColored(kGunHeaderColor, "【手持ち武器 (Gun Viewmodel) 設定】");
    ImGui::Separator();
    ImGui::Checkbox("銃表示状態##IsGunVisible", &isGunVisible_);
    ImGui::DragFloat3("銃オフセット(右/下/前)##GunOffset", &gunOffset_.x, kOffsetDragSpeed, kOffsetMin, kOffsetMax, "%.2f m");
    ImGui::DragFloat3("銃回転角##GunRotation", &gunRotation_.x, kRotationDragSpeed, -kPi, kPi, "%.2f rad");
    ImGui::DragFloat3("銃スケール##GunScale", &gunScale_.x, kScaleDragSpeed, kScaleMin, kScaleMax, "%.2f");
    ImGui::DragFloat3("銃口オフセット(X/Y/Z)##MuzzleOffset", &gunMuzzleOffset_.x, kOffsetDragSpeed, kOffsetMin, kMuzzleOffsetMax, "%.2f m");
    ImGui::ColorEdit4("銃マテリアル色##GunColor", &gunColor_.x, ImGuiColorEditFlags_AlphaBar);

    ImGui::Separator();
    ImGui::TextColored(kMuzzleHeaderColor, "【リアル・ジェット火炎 ＆ 硝煙ガス設定】");
    ImGui::DragFloat("火炎コーン長さ##FlameLength", &muzzleFlameLength_, kFlameLengthSpeed, kFlameLengthMin, kFlameLengthMax, "%.3f m");
    ImGui::DragFloat("火炎コーン半径##FlameRadius", &muzzleFlameRadius_, kFlameRadiusSpeed, kFlameRadiusMin, kFlameRadiusMax, "%.3f m");
    ImGui::DragFloat("高温コア比率##CoreRatio", &muzzleCoreRatio_, kCoreRatioSpeed, kCoreRatioMin, kCoreRatioMax, "%.2f");
    ImGui::DragFloat(
        "火炎前方位置##FlashForward",
        &muzzleFlashForwardOffset_, kFlashForwardSpeed, kFlashForwardMin, kFlashForwardMax, "%.3f m");
    ImGui::DragFloat("硝煙ガス噴出速度##SmokeSpeed", &muzzleSmokeSpeed_, kSmokeSpeedDrag, kSmokeSpeedMin, kSmokeSpeedMax, "%.1f m/s");
    ImGui::DragFloat("硝煙モクモク拡散##SmokeSpread", &muzzleSmokeSpread_, kSmokeSpreadDrag, kSmokeSpreadMin, kSmokeSpreadMax, "%.1f m/s");
    ImGui::DragFloat(
        "硝煙前方位置##SmokeForward",
        &muzzleSmokeForwardOffset_, kSmokeForwardDrag, kSmokeForwardMin, kSmokeForwardMax, "%.3f m");
    ImGui::DragFloat(
        "硝煙発生サイズ##SmokeScaleStart",
        &muzzleSmokeScaleStart_, kSmokeScaleStartDrag, kSmokeScaleStartMin, kSmokeScaleStartMax, "%.3f m");
    ImGui::DragFloat(
        "硝煙拡散サイズ##SmokeScaleEnd",
        &muzzleSmokeScaleEnd_, kSmokeScaleEndDrag, kSmokeScaleEndMin, kSmokeScaleEndMax, "%.3f m");
    ImGui::DragFloat("硝煙寿命##SmokeLife", &muzzleSmokeLifeMax_, kSmokeLifeDrag, kSmokeLifeMin, kSmokeLifeMax, "%.2f s");

    int gpuFlashCount = static_cast<int>(muzzleFlashGpuCount_);
    if (ImGui::DragInt("硝煙ガス粒子数##MuzzleGpuCount", &gpuFlashCount, kGpuFlashCountDragStep, kMinGpuFlashCount, kMaxGpuFlashCount)) {
        muzzleFlashGpuCount_ = static_cast<uint32_t>((std::max)(kMinGpuFlashCount, gpuFlashCount));
    }

    ImGui::Separator();
    ImGui::TextColored(kColorHeaderColor, "【火炎・硝煙カラー設定】");
    ImGui::ColorEdit4("火炎外層色##FlameOuterColor", &flameOuterColor_.x, ImGuiColorEditFlags_AlphaBar);
    ImGui::ColorEdit4("火炎核色##FlameCoreColor", &flameCoreColor_.x, ImGuiColorEditFlags_AlphaBar);
    ImGui::ColorEdit4("銃口白熱色##CoreDiscColor", &coreDiscColor_.x, ImGuiColorEditFlags_AlphaBar);
    ImGui::ColorEdit4("硝煙発生色##SmokeStartColor", &smokeStartColor_.x, ImGuiColorEditFlags_AlphaBar);
    ImGui::ColorEdit4("硝煙消滅色##SmokeEndColor", &smokeEndColor_.x, ImGuiColorEditFlags_AlphaBar);

    if (ImGui::Button("銃・マズル設定初期化##ResetGunViewModel")) {
        ResetVisualSettings();
    }
#endif
}
