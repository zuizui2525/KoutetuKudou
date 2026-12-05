#include "Scripts/Player/PlayerWeaponScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerUpgradeScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/PlayerGunViewModelScript.h"
#include "Scripts/Player/BulletScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/BombProjectileScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Component/Components/BoxColliderComponent.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include "Engine/Input/Input.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Audio/Audio.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <algorithm>
#include <cmath>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(PlayerWeaponScript)

namespace {
    constexpr float kEpsilon = 0.0001f;
    constexpr float kHalf = 0.5f;
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr float kDefaultPlayerMuzzleHeight = 1.0f; // カメラ未初期化時のフォールバック高さ
    constexpr float kStageFloorY = 0.0f;               // ステージ床面（StageFloor 上面）のワールド Y 座標
    constexpr int kReloadKey = DIK_R;
    constexpr Vector3 kDefaultForwardDir = { 0.0f, 0.0f, 1.0f };
    constexpr Vector3 kDefaultRightDir = { 1.0f, 0.0f, 0.0f };
    constexpr Vector3 kZeroVec3 = { 0.0f, 0.0f, 0.0f };

    // 動的ゼロイン（レティクル距離計測）用キーワード＆Ray-AABB交差ヘルパー
    const std::string kAimEnemyKeyword = "Enemy";
    const std::string kAimBossKeyword  = "Boss";
    const std::string kAimHeadKeyword  = "Head";
    const std::string kAimBodyKeyword  = "Body";

    bool IntersectRayAABBInterval(const Vector3& origin, const Vector3& dir,
                                  const Vector3& boxMin, const Vector3& boxMax,
                                  float maxDist, float& outTMin, float& outTMax) {
        float tMin = kZero;
        float tMax = maxDist;

        auto testAxis = [&](float orig, float d, float minB, float maxB) -> bool {
            if (std::abs(d) < kEpsilon) {
                return (orig >= minB && orig <= maxB);
            }
            const float invD = kOne / d;
            float t1 = (minB - orig) * invD;
            float t2 = (maxB - orig) * invD;
            if (t1 > t2) {
                std::swap(t1, t2);
            }
            tMin = (std::max)(tMin, t1);
            tMax = (std::min)(tMax, t2);
            return tMin <= tMax;
        };

        if (!testAxis(origin.x, dir.x, boxMin.x, boxMax.x)) return false;
        if (!testAxis(origin.y, dir.y, boxMin.y, boxMax.y)) return false;
        if (!testAxis(origin.z, dir.z, boxMin.z, boxMax.z)) return false;

        if (tMax < kZero || tMin > maxDist) {
            return false;
        }
        outTMin = (std::max)(kZero, tMin);
        outTMax = (std::min)(maxDist, tMax);
        return outTMin <= outTMax;
    }
}

PlayerWeaponScript::PlayerWeaponScript()
    : ScriptComponent("PlayerWeaponScript") {
}

void PlayerWeaponScript::Awake() {
    maxAmmo_ = kDefaultMaxAmmo;
    ammo_ = maxAmmo_;
    reloadDuration_ = kDefaultReloadTime;
    shotInterval_ = kDefaultShotInterval;
    bulletSpeed_ = kDefaultBulletSpeed;
    reloadTimer_ = 0;
    shotIntervalTimer_ = 0;
    shotInputBufferTimer_ = 0;
    shootingSlowdownTimer_ = 0;
    isShooting_ = false;
}

void PlayerWeaponScript::Start() {
    if (auto* audio = Audio::GetInstance()) {
        if (!isSeShootLoaded_) {
            seShoot_ = audio->LoadSound(kSeShootPath);
            isSeShootLoaded_ = true;
        }
        if (!isSeDryFireLoaded_) {
            seDryFire_ = audio->LoadSound(kSeDryFirePath);
            isSeDryFireLoaded_ = true;
        }
        if (!isSeReloadLoaded_) {
            seReload_ = audio->LoadSound(kSeReloadPath);
            isSeReloadLoaded_ = true;
        }
    }
}

void PlayerWeaponScript::OnUpdate() {
    if (!owner_) {
        return;
    }

    // 死亡または溶解演出中は射撃・リロード更新を停止
    if (auto* healthScript = GetHealthScript()) {
        if (healthScript->IsDead() || healthScript->IsMelting()) {
            return;
        }
    }

    // レベルアップ3択選択中は射撃入力・タイマーを一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    const PlayerControllerScript* playerCtrl = GetControllerScript();
    bool isAutoMoving = playerCtrl ? playerCtrl->IsAutoMoving() : false;

    if (!isAutoMoving) {
        shotInputBufferTimer_ = 0;
        shootingSlowdownTimer_ = 0;
        isShooting_ = false;
    }

    // 連射間隔タイマー・先行入力バッファおよび射撃中減速タイマーの更新
    if (shotIntervalTimer_ > 0) {
        shotIntervalTimer_--;
    }
    if (shotInputBufferTimer_ > 0) {
        shotInputBufferTimer_--;
    }
    if (shootingSlowdownTimer_ > 0) {
        shootingSlowdownTimer_--;
    }
    isShooting_ = (shootingSlowdownTimer_ > 0);

    // リロードタイマーの更新
    if (reloadTimer_ > 0) {
        reloadTimer_--;
        if (reloadTimer_ == 0) {
            ammo_ = maxAmmo_;
        }
    }

    // 入力処理（走行中のみ実行可能とし、ルート描画中の誤作動を防止）
    if (isAutoMoving) {
        HandleReload();
        HandleShooting();
    }
}

void PlayerWeaponScript::StartReload() {
    if (reloadTimer_ > 0 || ammo_ >= maxAmmo_) return;

    reloadTimer_ = reloadDuration_;
    shotInputBufferTimer_ = 0;
    shootingSlowdownTimer_ = 0;
    isShooting_ = false;
    if (auto* audio = Audio::GetInstance()) {
        if (isSeReloadLoaded_) {
            audio->PlaySoundW(seReload_, kReloadVolume, false);
        }
    }
}

void PlayerWeaponScript::HandleReload() {
    // エリアクリア演出中はリロード不可
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        if (areaClear->IsClearing()) return;
    }

    auto* input = InputResource::GetInput();
    if (!input) return;

    if (reloadTimer_ <= 0 && ammo_ < maxAmmo_) {
        if (input->Trigger(kReloadKey)) {
            StartReload();
        }
    }
}

void PlayerWeaponScript::HandleShooting() {
    // エリアクリア演出中は射撃不可
    if (auto* areaClear = AreaClearCinematicScript::GetInstance()) {
        if (areaClear->IsClearing()) return;
    }

    auto* input = InputResource::GetInput();
    if (!input) return;

    bool isTrigger = input->MouseTrigger(kShotMouseKey);
    bool isPress = input->MousePress(kShotMouseKey);
    bool hasAmmoReady = infiniteAmmo_ || (reloadTimer_ <= 0 && ammo_ > 0);

    // ラピッドトリガー高速連打の取りこぼしを防ぐため、連射クールタイム中のクリックも短時間バッファ保持する
    if (isTrigger && hasAmmoReady) {
        shotInputBufferTimer_ = kShotInputBufferFrames;
    }

    bool wantsToShoot = isTrigger || isPress || (shotInputBufferTimer_ > 0);
    if (wantsToShoot) {
        bool canShoot = shotIntervalTimer_ <= 0 && hasAmmoReady;
        if (canShoot) {
            shotInputBufferTimer_ = 0;
            Fire();
        }
        // 弾切れ時またはリロード中の空撃ち演出（単発クリックトリガー時のみ乾いた撃針クリック音を再生）
        else if (isTrigger && !infiniteAmmo_ && (ammo_ <= 0 || reloadTimer_ > 0)) {
            if (auto* audio = Audio::GetInstance()) {
                if (isSeDryFireLoaded_) {
                    audio->PlaySoundW(seDryFire_, kDryFireVolume, false);
                }
            }
            if (auto* gunVm = GetGunViewModelScript()) {
                gunVm->TriggerDryFireKick();
            }
        }
    }
}

void PlayerWeaponScript::Fire() {
    if (!infiniteAmmo_) {
        ammo_--;
        // 残弾を撃ち切ったら自動でリロード開始（オートリロード）
        if (ammo_ <= 0) {
            ammo_ = 0;
            StartReload();
        }
    }
    shotIntervalTimer_ = shotInterval_;
    shootingSlowdownTimer_ = kShootingSlowdownHoldFrames;
    isShooting_ = true;

    const PlayerControllerScript* playerCtrl = GetControllerScript();
    Vector3 fallbackDir = playerCtrl ? playerCtrl->GetDirection() : kDefaultForwardDir;
    Vector3 inheritedVel = (playerCtrl && playerCtrl->IsEnableInertia()) ? playerCtrl->GetVelocity() : kZeroVec3;

    // 1. カメラと画面中央レティクルの視線ベクトル（rayDir）を取得
    auto* cameraMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;

    Vector3 rayStart = kZeroVec3;
    Vector3 rayDir = fallbackDir;

    if (camera) {
        float clientW = static_cast<float>(WindowApp::kClientWidth);
        float clientH = static_cast<float>(WindowApp::kClientHeight);
        rayStart = camera->GetPosition();
        camera->CreateRay(Vector2{ clientW * kHalf, clientH * kHalf }, clientW, clientH, rayStart, rayDir);
    }

    // 2. 弾丸のスポーン位置および射出方向の計算
    // 銃が見えている場合はリコイル影響のない安定銃口位置からレティクル目標へ射出。
    // ただし目標が極至近距離の場合は、右手銃口オフセットによる斜め抜けを防ぐためカメラ中心軸から発射する。
    Vector3 bulletSpawnPos;
    Vector3 shootDir;
    PlayerGunViewModelScript* gunVm = GetGunViewModelScript();
    const bool isGunVisible = (gunVm != nullptr && gunVm->IsGunVisible());
    const Vector3 aimTarget = GetAimTargetPosition();

    const Vector3 camToTarget = {
        aimTarget.x - rayStart.x,
        aimTarget.y - rayStart.y,
        aimTarget.z - rayStart.z
    };
    const float camToTargetDistSq = camToTarget.x * camToTarget.x + camToTarget.y * camToTarget.y + camToTarget.z * camToTarget.z;
    const bool useCloseRangeCameraOrigin = (camToTargetDistSq < kCloseRangeDirectRayDist * kCloseRangeDirectRayDist);

    if (isGunVisible && !useCloseRangeCameraOrigin) {
        bulletSpawnPos = gunVm->GetStableMuzzleWorldPosition();
        const Vector3 diff = { aimTarget.x - bulletSpawnPos.x, aimTarget.y - bulletSpawnPos.y, aimTarget.z - bulletSpawnPos.z };
        const float distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
        if (distSq > kEpsilon) {
            const float invDist = kOne / std::sqrt(distSq);
            shootDir = { diff.x * invDist, diff.y * invDist, diff.z * invDist };
        } else {
            shootDir = rayDir;
        }
    } else {
        bulletSpawnPos = {
            rayStart.x + rayDir.x * kBulletCameraForwardOffset,
            rayStart.y + rayDir.y * kBulletCameraForwardOffset,
            rayStart.z + rayDir.z * kBulletCameraForwardOffset
        };
        shootDir = rayDir;
    }

    // 3. 弾丸プレハブの実体化（マルチショット対応：同時発射数に応じて水平扇状にレーザー展開）
    Vector3 spreadRight = kDefaultRightDir;
    if (camera) {
        Vector3 camRot = camera->GetRotation();
        Matrix4x4 rotMat = Math::MakeRotateMatrix(camRot.x, camRot.y, camRot.z);
        spreadRight = { rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] };
    }

    // 攻撃力・貫通強化に応じたレーザービームの太さ＆発光カラー進化（PlayerUpgradeScript から取得）
    const PlayerUpgradeScript* upgradeScript = GetUpgradeScript();
    int bulletDamage = upgradeScript ? upgradeScript->GetBulletDamage() : kFallbackBulletDamage;
    int multiShotCount = upgradeScript ? upgradeScript->GetMultiShotCount() : kFallbackMultiShotCount;
    int bulletPierceCount = upgradeScript ? upgradeScript->GetBulletPierceCount() : kFallbackBulletPierceCount;

    float beamWidthMul = kOne + static_cast<float>((std::max)(0, bulletDamage - 1)) * kHighPowerBeamThicknessStep;
    Vector3 effectiveBulletScale = {
        bulletVisualScale_.x * beamWidthMul,
        bulletVisualScale_.y * beamWidthMul,
        bulletVisualScale_.z
    };

    Vector4 effectiveBulletColor = kPlayerBulletColor;
    if (bulletPierceCount > 0 && bulletDamage >= kHyperHybridDamageThreshold) {
        effectiveBulletColor = kHyperHybridBulletColor;
    } else if (bulletPierceCount > 0) {
        effectiveBulletColor = kPiercingBulletColor;
    } else if (bulletDamage >= kHighPowerDamageThreshold) {
        effectiveBulletColor = kHighPowerBulletColor;
    }

    int totalShots = (std::max)(1, multiShotCount);
    for (int shotIdx = 0; shotIdx < totalShots; ++shotIdx) {
        Vector3 finalVisualDir = shootDir;
        Vector3 finalCollisionDir = rayDir;
        if (totalShots > 1) {
            float centerOffset = static_cast<float>(shotIdx) - kHalf * static_cast<float>(totalShots - 1);
            float spreadAngle = centerOffset * kMultiShotSpreadRad;
            float sinA = std::sin(spreadAngle);
            float cosA = std::cos(spreadAngle);

            auto applyHorizontalSpread = [&](const Vector3& baseDir) -> Vector3 {
                Vector3 spreadDir = {
                    baseDir.x * cosA + spreadRight.x * sinA,
                    baseDir.y * cosA + spreadRight.y * sinA,
                    baseDir.z * cosA + spreadRight.z * sinA
                };
                float len = std::sqrt(spreadDir.x * spreadDir.x + spreadDir.y * spreadDir.y + spreadDir.z * spreadDir.z);
                if (len > kEpsilon) {
                    spreadDir.x /= len;
                    spreadDir.y /= len;
                    spreadDir.z /= len;
                }
                return spreadDir;
            };

            finalVisualDir = applyHorizontalSpread(shootDir);
            finalCollisionDir = applyHorizontalSpread(rayDir);
        }

        // カメラ起点から銃口位置までの視線軸方向オフセットを算出し、初動フレームの判定進行を視覚レーザーと同期させる
        Vector3 camToSpawn = {
            bulletSpawnPos.x - rayStart.x,
            bulletSpawnPos.y - rayStart.y,
            bulletSpawnPos.z - rayStart.z
        };
        float muzzleForwardProjection = (std::max)(
            kZero,
            camToSpawn.x * finalCollisionDir.x + camToSpawn.y * finalCollisionDir.y + camToSpawn.z * finalCollisionDir.z);

        GameObject* bulletObj = BulletScript::AcquirePooledBullet(bulletSpawnPos, true);
        if (bulletObj) {
            auto* bulletScript = bulletObj->GetComponent<BulletScript>();
            if (bulletScript) {
                bulletScript->SetDirection(finalVisualDir);
                bulletScript->SetSpeed(bulletSpeed_);
                bulletScript->SetMaxLifeTime(kPlayerBulletMaxLifeTime);
                bulletScript->SetDamage(bulletDamage);
                bulletScript->SetPierceCount(bulletPierceCount);
                // 走行・カーブ中の横ドリフトでレティクル目標を外すのを防ぐため、自機レーザー弾へは慣性加算しない
                bulletScript->SetInheritedVelocity(kZeroVec3);
                // 当たり判定は常に画面中央レティクル軸で厳密CCDスイープし、銃口パララックスや連射距離変化による弾抜けを完全排除
                bulletScript->SetCollisionRay(rayStart, finalCollisionDir, muzzleForwardProjection);
                bulletScript->SetVisualScale(effectiveBulletScale);
                bulletScript->SetCollisionRadius(bulletCollisionRadius_);
                bulletScript->SetTrailColors(bulletSparkStartColor_, bulletSparkEndColor_);
                bulletScript->SetIsPlayerBullet(true);
            }
            if (auto* mr = bulletObj->GetComponent<MeshRendererComponent>()) {
                mr->SetColor(effectiveBulletColor);
            }
        }
    }

    // 射撃反動のカメラシェイク演出
    ShakeCamera(kShootShakeIntensity, kShootShakeDuration);

    // 銃手持ちモデルの反動（キックバック）＆ 3D火炎・硝煙マズルガス点火をビューモデルへ通知
    if (gunVm) {
        gunVm->TriggerRecoil();
        gunVm->TriggerMuzzleFlash(rayDir, inheritedVel);
    }

    // 射撃効果音 (SE) の再生
    if (auto* audio = Audio::GetInstance()) {
        if (isSeShootLoaded_) {
            audio->PlaySoundW(seShoot_, kShootVolume, false);
        }
    }
}

Vector3 PlayerWeaponScript::GetAimTargetPosition() const {
    const PlayerControllerScript* playerCtrl = GetControllerScript();
    Vector3 fallbackDir = playerCtrl ? playerCtrl->GetDirection() : kDefaultForwardDir;

    auto* cameraMgr = CameraResource::GetCameraManager();
    BaseCamera* camera = cameraMgr ? cameraMgr->GetActiveCamera() : nullptr;
    if (!camera) {
        if (owner_) {
            Vector3 pos = owner_->GetPosition();
            return {
                pos.x + fallbackDir.x * zeroInDistance_,
                pos.y + kDefaultPlayerMuzzleHeight,
                pos.z + fallbackDir.z * zeroInDistance_
            };
        }
        return { kZero, kZero, zeroInDistance_ };
    }

    Vector3 camPos = camera->GetPosition();
    Vector3 camRot = camera->GetRotation();
    Matrix4x4 rotMat = Math::MakeRotateMatrix(camRot.x, camRot.y, camRot.z);
    Vector3 camRight = { rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] };
    Vector3 camUp    = { rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] };

    float clientW = static_cast<float>(WindowApp::kClientWidth);
    float clientH = static_cast<float>(WindowApp::kClientHeight);

    Vector3 rayStart = camPos;
    Vector3 rayDir = fallbackDir;
    camera->CreateRay(Vector2{ clientW * kHalf, clientH * kHalf }, clientW, clientH, rayStart, rayDir);

    // 動的ゼロイン（Dynamic Zeroing）:
    // カメラ中央の視線レイから敵・建物までの正確な距離をリアルタイム計測し、
    // 右側の銃口から放たれた弾がちょうど目標位置（レティクル中心）で一点収束させる
    float targetDist = zeroInDistance_;
    bool hasRaycastHit = false;
    float closestDist = kMaxAimRaycastDist;

    // 1. シーン上の可視な敵コライダー（AABB）との最近接交差距離を計測
    // 実AABBへの命中を最優先し、実AABB交差時は貫通中点 (tMin+tMax)*0.5 を狙うことで銃口からの斜め射出でも確実にヒットさせる
    float exactClosestDist = kMaxAimRaycastDist;
    bool hasExactEnemyHit = false;
    float paddedClosestDist = kMaxAimRaycastDist;
    bool hasPaddedEnemyHit = false;

    if (auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene())) {
        for (const auto& obj : scene->GetGameObjects()) {
            if (!obj || obj.get() == owner_ || !obj->IsVisible()) continue;
            auto* boxCol = obj->GetComponent<BoxColliderComponent>();
            if (!boxCol) continue;

            const std::string& objName = obj->GetName();
            auto* bombScript = obj->GetComponent<BombProjectileScript>();
            const bool isBombTarget = (bombScript != nullptr && bombScript->IsTargetable());
            const bool isEnemyTarget = (objName.find(kAimEnemyKeyword) != std::string::npos ||
                                        objName.find(kAimBossKeyword)  != std::string::npos ||
                                        objName.find(kAimHeadKeyword)  != std::string::npos ||
                                        objName.find(kAimBodyKeyword)  != std::string::npos);
            if (!isEnemyTarget && !isBombTarget) continue;

            // 幽霊化（AiState::Ghost）または死亡済みの個体はゼロイン距離計測から除外
            if (!isBombTarget) {
                if (auto* enemyAI = obj->GetComponent<EnemyAIScript>()) {
                    if (enemyAI->IsGhost() || enemyAI->IsDead()) continue;
                }
            }

            const AABB aabb = boxCol->GetWorldAABB();
            float tMin = kZero;
            float tMax = kZero;
            if (IntersectRayAABBInterval(rayStart, rayDir, aabb.min, aabb.max, exactClosestDist, tMin, tMax)) {
                const float midDist = (tMin + tMax) * kHalf;
                if (midDist < exactClosestDist) {
                    exactClosestDist = midDist;
                    hasExactEnemyHit = true;
                }
            } else if (!hasExactEnemyHit) {
                constexpr float kBombAimPaddingBonus = 0.25f;
                const float pad = isBombTarget ? (kAimRayEnemyPadding + kBombAimPaddingBonus) : kAimRayEnemyPadding;
                const Vector3 paddedMin = { aabb.min.x - pad, aabb.min.y - pad, aabb.min.z - pad };
                const Vector3 paddedMax = { aabb.max.x + pad, aabb.max.y + pad, aabb.max.z + pad };
                if (IntersectRayAABBInterval(rayStart, rayDir, paddedMin, paddedMax, paddedClosestDist, tMin, tMax)) {
                    const float midDist = (tMin + tMax) * kHalf;
                    if (midDist < paddedClosestDist) {
                        paddedClosestDist = midDist;
                        hasPaddedEnemyHit = true;
                    }
                }
            }
        }
    }

    if (hasExactEnemyHit) {
        closestDist = exactClosestDist;
        hasRaycastHit = true;
    } else if (hasPaddedEnemyHit) {
        closestDist = paddedClosestDist;
        hasRaycastHit = true;
    }

    // 2. 建物との最近接交差距離をレイマーチで計測（敵より手前に壁があれば壁までの距離へ収束）
    for (float d = kMinAimConvergenceDist; d < closestDist; d += kAimRayBuildingStep) {
        const Vector3 samplePos = {
            rayStart.x + rayDir.x * d,
            rayStart.y + rayDir.y * d,
            rayStart.z + rayDir.z * d
        };
        if (MapRendererScript::IsInsideBuilding(samplePos, kZero)) {
            closestDist = d;
            hasRaycastHit = true;
            break;
        }
    }

    // 3. ステージ床面 (Y = 0) との解析交差距離を計測（敵・壁より手前で床を狙った場合は床面へ収束）
    if (rayStart.y > kStageFloorY && rayDir.y < -kEpsilon) {
        const float floorDist = (kStageFloorY - rayStart.y) / rayDir.y;
        if (floorDist >= kMinAimConvergenceDist && floorDist < closestDist) {
            closestDist = floorDist;
            hasRaycastHit = true;
        }
    }

    if (hasRaycastHit) {
        targetDist = (std::max)(kMinAimConvergenceDist, closestDist);
    }

    Vector3 rawTargetPos = {
        rayStart.x + rayDir.x * targetDist,
        rayStart.y + rayDir.y * targetDist,
        rayStart.z + rayDir.z * targetDist
    };

    // カメラ基準のオフセット補正（デフォルト 0 でレティクル中心軸と完全一致）
    return {
        rawTargetPos.x + camRight.x * aimCorrection_.x + camUp.x * aimCorrection_.y,
        rawTargetPos.y + camRight.y * aimCorrection_.x + camUp.y * aimCorrection_.y,
        rawTargetPos.z + camRight.z * aimCorrection_.x + camUp.z * aimCorrection_.y
    };
}

void PlayerWeaponScript::ApplyRapidFireUpgrade(int rapidFireLevel, int minShotIntervalFrames, float bulletSpeedBoost) {
    shotInterval_ = (std::max)(minShotIntervalFrames, kDefaultShotInterval - rapidFireLevel);
    bulletSpeed_ *= bulletSpeedBoost;
}

void PlayerWeaponScript::ApplyExtendedMagUpgrade(int bonusAmmo) {
    maxAmmo_ += bonusAmmo;
    ammo_ = maxAmmo_;
    reloadTimer_ = 0;
}

void PlayerWeaponScript::ApplyQuickReloadUpgrade(float reloadTimeFactor, int minReloadDurationFrames) {
    reloadDuration_ = (std::max)(
        minReloadDurationFrames,
        static_cast<int>(static_cast<float>(reloadDuration_) * reloadTimeFactor));
}

void PlayerWeaponScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.72f, 0.25f, 1.0f };
    constexpr ImVec4 kActionColor = { 0.4f, 0.9f, 0.5f, 1.0f };
    constexpr float kTestBtnWidth = 200.0f;
    constexpr float kTestBtnHeight = 26.0f;
    constexpr int kMinReloadFrames = 1;
    constexpr int kMaxReloadFrames = 120;
    constexpr int kMinShotIntervalFrames = 1;
    constexpr int kMaxShotIntervalFrames = 60;
    constexpr float kBulletSpeedStep = 0.05f;
    constexpr float kMinBulletSpeed = 0.1f;
    constexpr float kMaxBulletSpeed = 5.0f;
    constexpr float kBulletScaleStep = 0.02f;
    constexpr float kMinBulletScale = 0.01f;
    constexpr float kMaxBulletScale = 6.0f;
    constexpr float kBulletColStep = 0.02f;
    constexpr float kMinBulletColRadius = 0.05f;
    constexpr float kMaxBulletColRadius = 1.5f;
    constexpr float kAimCorrStep = 0.01f;
    constexpr float kMinAimCorr = -1.0f;
    constexpr float kMaxAimCorr = 1.0f;
    constexpr float kZeroInStep = 0.5f;
    constexpr float kMinZeroInDist = 5.0f;
    constexpr float kMaxZeroInDist = 100.0f;

    ImGui::TextColored(kHeaderColor, "【自機武器・射撃・照準設定】");
    ImGui::Separator();

    ImGui::Checkbox("残弾無限(デバッグ)##InfiniteAmmo", &infiniteAmmo_);
    ImGui::DragInt("最大装弾数##MaxAmmo", &maxAmmo_, 1, kMinAmmoLimit, kMaxAmmoLimit);
    ImGui::Text("残弾数: %d / %d %s", ammo_, maxAmmo_, (reloadTimer_ > 0 ? "[Reloading...]" : ""));

    ImGui::DragInt("リロード時間(F)##ReloadTime", &reloadDuration_, 1, kMinReloadFrames, kMaxReloadFrames);
    ImGui::DragInt("連射間隔(F)##ShotInterval", &shotInterval_, 1, kMinShotIntervalFrames, kMaxShotIntervalFrames);
    ImGui::DragFloat("弾速##BulletSpeed", &bulletSpeed_, kBulletSpeedStep, kMinBulletSpeed, kMaxBulletSpeed, "%.2f");
    ImGui::DragFloat3(
        "自機弾スケール##PlayerBulletScale",
        &bulletVisualScale_.x, kBulletScaleStep, kMinBulletScale, kMaxBulletScale, "%.2f");
    ImGui::DragFloat(
        "自機弾判定半径##PlayerBulletColRadius",
        &bulletCollisionRadius_, kBulletColStep, kMinBulletColRadius, kMaxBulletColRadius, "%.2f m");

    ImGui::Spacing();
    ImGui::TextColored(kActionColor, "【射撃テスト】");
    if (ImGui::Button("テスト発射 (左クリック相当)##TestFireBtn", ImVec2(kTestBtnWidth, kTestBtnHeight))) {
        Fire();
    }

    ImGui::Separator();
    ImGui::DragFloat2("照準補正(右/上)##AimCorrection", &aimCorrection_.x, kAimCorrStep, kMinAimCorr, kMaxAimCorr, "%.2f m");
    ImGui::DragFloat("ゼロイン距離##ZeroInDistance", &zeroInDistance_, kZeroInStep, kMinZeroInDist, kMaxZeroInDist, "%.1f m");
    ImGui::ColorEdit4("弾丸火花発生色##BulletSparkStartColor", &bulletSparkStartColor_.x, ImGuiColorEditFlags_AlphaBar);
    ImGui::ColorEdit4("弾丸火花消滅色##BulletSparkEndColor", &bulletSparkEndColor_.x, ImGuiColorEditFlags_AlphaBar);

    if (ImGui::Button("照準・弾丸設定初期化##ResetAimBullet")) {
        aimCorrection_ = kDefaultAimCorrection;
        zeroInDistance_ = kDefaultZeroInDistance;
        bulletVisualScale_ = kDefaultBulletVisualScale;
        bulletCollisionRadius_ = kDefaultBulletCollisionRadius;
        bulletSparkStartColor_ = kDefaultBulletSparkStart;
        bulletSparkEndColor_ = kDefaultBulletSparkEnd;
    }
#endif
}

PlayerControllerScript* PlayerWeaponScript::GetControllerScript() const {
    return owner_ ? owner_->GetComponent<PlayerControllerScript>() : nullptr;
}

PlayerUpgradeScript* PlayerWeaponScript::GetUpgradeScript() const {
    return owner_ ? owner_->GetComponent<PlayerUpgradeScript>() : nullptr;
}

PlayerHealthScript* PlayerWeaponScript::GetHealthScript() const {
    return owner_ ? owner_->GetComponent<PlayerHealthScript>() : nullptr;
}

PlayerGunViewModelScript* PlayerWeaponScript::GetGunViewModelScript() const {
    return owner_ ? owner_->GetComponent<PlayerGunViewModelScript>() : nullptr;
}
