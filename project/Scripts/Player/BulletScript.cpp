#include "Scripts/Player/BulletScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/ReticleControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Enemy/BombProjectileScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/BoxColliderComponent.h"
#include "Engine/Component/Components/SphereColliderComponent.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Math/Collision/Collision.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Effect/Settings/TacticalParticleEffectSettings.h"
#include "Engine/Component/Components/GPUParticleComponent.h"
#include "Engine/Graphics/Objects/Effect/GPU/GPUParticleObject.h"
#ifdef _USEIMGUI
#include <imgui.h>
#endif

#include <cmath>
#include <algorithm>

REGISTER_SCRIPT(BulletScript)

std::vector<BulletScript*> BulletScript::sPlayerBulletPool_;
std::vector<BulletScript*> BulletScript::sEnemyBulletPool_;

namespace {
    constexpr const char* kBulletPrefabName = "Bullet";
    constexpr size_t kMaxPlayerBulletPoolSize = 64;
    constexpr size_t kMaxEnemyBulletPoolSize = 48;
    constexpr Vector3 kPooledParkPosition = { 0.0f, -500.0f, 0.0f };
    constexpr Vector4 kPrefabDefaultBulletColor = { 0.08f, 0.08f, 0.10f, 1.0f };
    constexpr Vector4 kEnemyTrailStartColor = { 1.0f, 0.2f, 0.4f, 1.0f };
    constexpr Vector4 kEnemyTrailEndColor = { 0.8f, 0.0f, 0.2f, 0.0f };
    constexpr float kEnemyTrailDefaultSpawnRate = 50.0f;
}

BulletScript::BulletScript()
    : ScriptComponent("BulletScript") {
}

BulletScript::~BulletScript() {
    auto removeFromPool = [this](std::vector<BulletScript*>& pool) {
        auto it = std::find(pool.begin(), pool.end(), this);
        if (it != pool.end()) {
            pool.erase(it);
        }
    };
    removeFromPool(sPlayerBulletPool_);
    removeFromPool(sEnemyBulletPool_);
}

GameObject* BulletScript::AcquirePooledBullet(const Vector3& spawnPos, bool isPlayerBullet) {
    auto& pool = isPlayerBullet ? sPlayerBulletPool_ : sEnemyBulletPool_;
    while (!pool.empty()) {
        BulletScript* recycled = pool.back();
        pool.pop_back();
        if (recycled && recycled->GetOwner()) {
            recycled->PrepareForReuse(spawnPos, isPlayerBullet);
            return recycled->GetOwner();
        }
    }

    GameObject* bulletObj = ScriptComponent::Instantiate(kBulletPrefabName, spawnPos);
    if (bulletObj) {
        if (auto* script = bulletObj->GetComponent<BulletScript>()) {
            script->SetIsPlayerBullet(isPlayerBullet);
        }
    }
    return bulletObj;
}

void BulletScript::Awake() {
    currentLifeTimer_ = 0;
    isDead_ = false;
    isPooled_ = false;
    hasPreviousPos_ = false;
    useSeparateCollisionRay_ = false;
    initialCollisionSyncDist_ = 0.0f;
    pierceCount_ = 0;
    hitTargets_.clear();
}

void BulletScript::SetVisualScale(const Vector3& scale) {
    visualScale_ = scale;
    if (owner_) {
        owner_->SetScale(visualScale_);
    }
}

void BulletScript::SetCollisionRay(const Vector3& origin, const Vector3& direction, float initialForwardSyncDist) {
    useSeparateCollisionRay_ = true;
    collisionPos_ = origin;
    collisionDir_ = direction;
    initialCollisionSyncDist_ = (std::max)(0.0f, initialForwardSyncDist);
}

void BulletScript::PrepareForReuse(const Vector3& spawnPos, bool isPlayerBullet) {
    currentLifeTimer_ = 0;
    isDead_ = false;
    isPooled_ = false;
    hasPreviousPos_ = false;
    useSeparateCollisionRay_ = false;
    initialCollisionSyncDist_ = 0.0f;
    pierceCount_ = 0;
    hitTargets_.clear();
    speed_ = kDefaultSpeed;
    maxLifeTime_ = kDefaultMaxLifeTime;
    damage_ = kDefaultDamage;
    collisionRadius_ = kDefaultCollisionRadius;
    visualScale_ = kDefaultVisualScale;
    inheritedVelocity_ = { 0.0f, 0.0f, 0.0f };
    isPlayerBullet_ = isPlayerBullet;

    if (owner_) {
        owner_->SetPosition(spawnPos);
        owner_->SetScale(visualScale_);
        owner_->SetVisible(true);
        if (auto* mr = owner_->GetComponent<MeshRendererComponent>()) {
            mr->SetColor(kPrefabDefaultBulletColor);
        }
    }
    ApplyTrailSetup();
}

void BulletScript::ApplyTrailSetup() {
    if (!owner_) return;

    // 自機弾は粒子パーティクルを噴射せず、一本のシャープな光線ビームとして飛翔する
    if (!isPlayerBullet_) {
        auto* gpuParticle = owner_->GetComponent<GPUParticleComponent>();
        if (!gpuParticle) {
            gpuParticle = owner_->AddComponent<GPUParticleComponent>();
        }
        if (gpuParticle) {
            gpuParticle->ApplyPreset("BulletTrail");
            gpuParticle->SetAutoSpawning(true);
            gpuParticle->SetSpawnRate(kEnemyTrailDefaultSpawnRate);
            if (auto* obj = gpuParticle->GetParticleObject()) {
                obj->Reset();
                auto& s = obj->GetSetting();
                s.startColor = kEnemyTrailStartColor;
                s.endColor = kEnemyTrailEndColor;
            }
        }
    } else {
        if (auto* gpuParticle = owner_->GetComponent<GPUParticleComponent>()) {
            gpuParticle->SetAutoSpawning(false);
            gpuParticle->SetSpawnRate(0.0f);
            if (auto* obj = gpuParticle->GetParticleObject()) {
                obj->Reset();
                auto& s = obj->GetSetting();
                s.isAutoSpawning = false;
                s.spawnRatePerSec = 0.0f;
            }
        }
    }
}

void BulletScript::ReleaseBullet() {
    isDead_ = true;
    if (!owner_) return;

    owner_->SetVisible(false);
    owner_->SetPosition(kPooledParkPosition);

    if (auto* gpuParticle = owner_->GetComponent<GPUParticleComponent>()) {
        gpuParticle->SetAutoSpawning(false);
        gpuParticle->SetSpawnRate(0.0f);
        if (auto* obj = gpuParticle->GetParticleObject()) {
            obj->Reset();
        }
    }

    auto& pool = isPlayerBullet_ ? sPlayerBulletPool_ : sEnemyBulletPool_;
    const size_t maxPoolSize = isPlayerBullet_ ? kMaxPlayerBulletPoolSize : kMaxEnemyBulletPoolSize;
    if (!isPooled_ && pool.size() < maxPoolSize) {
        isPooled_ = true;
        pool.push_back(this);
        return;
    }

    Destroy(owner_);
}

void BulletScript::Start() {
    if (owner_) {
        owner_->SetScale(visualScale_);
        ApplyTrailSetup();
    }
}

void BulletScript::SetDirection(const Vector3& direction) {
    direction_ = direction;
    if (owner_) {
        float yaw = std::atan2(direction.x, direction.z);
        float horizontalDist = std::sqrt(direction.x * direction.x + direction.z * direction.z);
        float pitch = std::atan2(-direction.y, horizontalDist);
        owner_->SetRotate({ pitch, yaw, 0.0f });
    }
}

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kAxisEpsilon = 1e-6f;
    constexpr float kMinWallSweepStep = 0.15f;
    constexpr float kWallSweepRadiusRatio = 0.5f;
    constexpr float kPlayerWallCheckRadius = 0.06f;   // 建物遮蔽判定はレーザー実寸幅に合わせ、壁角での誤爆抜けを防止
    constexpr float kStageFloorY = 0.0f;              // ステージ床面（StageFloor 上面）のワールド Y 座標
    constexpr float kFloorSparkOffsetY = 0.03f;       // 床着弾スパークが地面に埋まらないための微小浮かせ量
    constexpr float kWallHitShakeScale = 0.5f;

    constexpr float kHitShakeIntensity = 0.03f;       // 通常ヒット時の控えめな反動シェイク振幅
    constexpr float kHitShakeDuration = 0.07f;        // 通常ヒット持続時間
    constexpr float kCriticalShakeIntensity = 0.08f;  // ヘッドショットクリティカル時の反動シェイク振幅
    constexpr float kCriticalShakeDuration = 0.14f;   // クリティカル持続時間
    constexpr float kPlayerHurtShakeIntensity = 0.16f;// 自機被弾時の衝撃シェイク振幅
    constexpr float kPlayerHurtShakeDuration = 0.22f; // 被弾衝撃持続時間

    // 当たり判定対象の識別キーワード
    const std::string kHeadKeyword = "Head";
    const std::string kBodyKeyword = "Body";
    const std::string kEnemyKeyword = "Enemy";
    const std::string kBossKeyword = "Boss";
    const std::string kPlayerKeyword = "Player";

    // 線分 [segStart, segEnd] (t ∈ [0, 1]) と AABB のスラブ交差判定
    bool IntersectSegmentAABB(
        const Vector3& segStart,
        const Vector3& segEnd,
        const Vector3& boxMin,
        const Vector3& boxMax,
        float& outHitT) {
        const Vector3 d = {
            segEnd.x - segStart.x,
            segEnd.y - segStart.y,
            segEnd.z - segStart.z
        };
        float tMin = kZero;
        float tMax = kOne;

        auto testAxis = [&](float startVal, float deltaVal, float minB, float maxB) -> bool {
            if (std::abs(deltaVal) < kAxisEpsilon) {
                return (startVal >= minB && startVal <= maxB);
            }
            const float invD = kOne / deltaVal;
            float t1 = (minB - startVal) * invD;
            float t2 = (maxB - startVal) * invD;
            if (t1 > t2) {
                std::swap(t1, t2);
            }
            tMin = (std::max)(tMin, t1);
            tMax = (std::min)(tMax, t2);
            return tMin <= tMax;
        };

        if (!testAxis(segStart.x, d.x, boxMin.x, boxMax.x)) return false;
        if (!testAxis(segStart.y, d.y, boxMin.y, boxMax.y)) return false;
        if (!testAxis(segStart.z, d.z, boxMin.z, boxMax.z)) return false;

        outHitT = tMin;
        return true;
    }

    // 球体スイープ（Minkowski 拡張 AABB ＋ 線分交差）による連続衝突判定
    bool IntersectSweptSphereAABB(
        const Vector3& segStart,
        const Vector3& segEnd,
        float sphereRadius,
        const AABB& targetAABB,
        float& outHitT) {
        const Vector3 expandedMin = {
            targetAABB.min.x - sphereRadius,
            targetAABB.min.y - sphereRadius,
            targetAABB.min.z - sphereRadius
        };
        const Vector3 expandedMax = {
            targetAABB.max.x + sphereRadius,
            targetAABB.max.y + sphereRadius,
            targetAABB.max.z + sphereRadius
        };
        return IntersectSegmentAABB(segStart, segEnd, expandedMin, expandedMax, outHitT);
    }

    // 建物遮蔽の線分スイープ判定（線分上で最初にビルへ当たるパラメータ t ∈ [0, 1] を返す）
    bool FindBuildingHitT(
        const Vector3& segStart,
        const Vector3& segEnd,
        float radius,
        float& outHitT) {
        const Vector3 d = {
            segEnd.x - segStart.x,
            segEnd.y - segStart.y,
            segEnd.z - segStart.z
        };
        const float segLen = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        const float stepLen = (std::max)(kMinWallSweepStep, radius * kWallSweepRadiusRatio);
        const int steps = (segLen > kAxisEpsilon) ? (std::max)(1, static_cast<int>(std::ceil(segLen / stepLen))) : 1;

        for (int i = 0; i <= steps; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const Vector3 samplePos = {
                segStart.x + d.x * t,
                segStart.y + d.y * t,
                segStart.z + d.z * t
            };
            if (MapRendererScript::IsInsideBuilding(samplePos, radius)) {
                outHitT = t;
                return true;
            }
        }
        return false;
    }

    // ステージ床面 (Y = floorY) との連続線分交差判定（最初に床へ到達するパラメータ t ∈ [0, 1] を返す）
    bool FindFloorHitT(
        const Vector3& segStart,
        const Vector3& segEnd,
        float floorY,
        float& outHitT) {
        if (segStart.y <= floorY) {
            outHitT = kZero;
            return true;
        }
        if (segEnd.y <= floorY) {
            const float deltaY = segEnd.y - segStart.y;
            if (std::abs(deltaY) < kAxisEpsilon) {
                outHitT = kZero;
                return true;
            }
            outHitT = std::clamp((floorY - segStart.y) / deltaY, kZero, kOne);
            return true;
        }
        return false;
    }

    Vector3 LerpVec3(const Vector3& a, const Vector3& b, float t) {
        return {
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t,
            a.z + (b.z - a.z) * t
        };
    }

    // 被弾スカッシュ演出中に敵の当たり判定が縦に縮むのを防ぐため、基準スケール以上の下限サイズを保証
    AABB ComputeStableEnemyAABB(const BoxColliderComponent* boxCol, const EnemyHealthScript* enemyHealth) {
        AABB aabb = boxCol->GetWorldAABB();
        if (!enemyHealth || !enemyHealth->IsOriginalScaleSaved()) {
            return aabb;
        }
        const Vector3 center = {
            (aabb.min.x + aabb.max.x) * kHalf,
            (aabb.min.y + aabb.max.y) * kHalf,
            (aabb.min.z + aabb.max.z) * kHalf
        };
        const Vector3 curHalf = {
            (aabb.max.x - aabb.min.x) * kHalf,
            (aabb.max.y - aabb.min.y) * kHalf,
            (aabb.max.z - aabb.min.z) * kHalf
        };
        const Vector3 baseScale = enemyHealth->GetOriginalScale();
        const Vector3 colSize = boxCol->GetSize();
        const Vector3 minHalf = {
            std::abs(colSize.x * baseScale.x) * kHalf,
            std::abs(colSize.y * baseScale.y) * kHalf,
            std::abs(colSize.z * baseScale.z) * kHalf
        };
        const Vector3 finalHalf = {
            (std::max)(curHalf.x, minHalf.x),
            (std::max)(curHalf.y, minHalf.y),
            (std::max)(curHalf.z, minHalf.z)
        };
        return {
            { center.x - finalHalf.x, center.y - finalHalf.y, center.z - finalHalf.z },
            { center.x + finalHalf.x, center.y + finalHalf.y, center.z + finalHalf.z }
        };
    }
}

void BulletScript::OnUpdate() {
    if (isDead_ || isPooled_ || !owner_) {
        return;
    }

    // レベルアップ3択選択中は弾丸の寿命・移動・当たり判定を完全一時停止
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        if (phaseCtrl->IsLevelUpChoosing()) {
            return;
        }
    }

    // 1. 寿命タイマーの更新
    currentLifeTimer_++;
    if (currentLifeTimer_ >= maxLifeTime_) {
        ReleaseBullet();
        return;
    }

    // 2. 弾の移動処理（見た目位置と当たり判定スイープ区間を更新）
    const Vector3 currentPos = owner_->GetPosition();
    const Vector3 visualSegmentStart = hasPreviousPos_ ? previousPos_ : currentPos;

    const Vector3 nextPos = {
        currentPos.x + direction_.x * speed_ + inheritedVelocity_.x,
        currentPos.y + direction_.y * speed_ + inheritedVelocity_.y,
        currentPos.z + direction_.z * speed_ + inheritedVelocity_.z
    };
    owner_->SetPosition(nextPos);

    // 3. 連続衝突判定（自機弾はカメラ中央レティクル軸を厳密スイープし、見た目軌道とのパララックス抜けを排除）
    if (useSeparateCollisionRay_) {
        const Vector3 colStart = collisionPos_;
        const float stepAdvance = speed_ + (!hasPreviousPos_ ? initialCollisionSyncDist_ : kZero);
        const Vector3 colEnd = {
            collisionPos_.x + collisionDir_.x * stepAdvance + inheritedVelocity_.x,
            collisionPos_.y + collisionDir_.y * stepAdvance + inheritedVelocity_.y,
            collisionPos_.z + collisionDir_.z * stepAdvance + inheritedVelocity_.z
        };
        CheckCollisions(colStart, colEnd);
        collisionPos_ = colEnd;
    } else {
        CheckCollisions(visualSegmentStart, nextPos);
    }

    // 4. 次フレーム用に前回座標を確定更新
    previousPos_ = nextPos;
    hasPreviousPos_ = true;
}

void BulletScript::CheckCollisions(const Vector3& segmentStart, const Vector3& segmentEnd) {
    if (!owner_ || isDead_) return;

    // 1. 建物（ビル）およびステージ床面（Y = 0）との連続線分遮蔽判定
    //    自機弾はレーザー実寸幅でビル判定を行い、ビル角からのピーク射撃時の誤爆を防止する
    float wallHitT = kOne;
    const float wallCheckRadius = isPlayerBullet_ ? (std::min)(collisionRadius_, kPlayerWallCheckRadius) : collisionRadius_;
    const bool hasWallHit = FindBuildingHitT(segmentStart, segmentEnd, wallCheckRadius, wallHitT);

    float floorHitT = kOne;
    const bool hasFloorHit = FindFloorHitT(segmentStart, segmentEnd, kStageFloorY, floorHitT);

    bool hasEnvHit = false;
    bool isFloorHit = false;
    float envHitT = kOne;
    if (hasWallHit) {
        hasEnvHit = true;
        envHitT = wallHitT;
    }
    if (hasFloorHit && (!hasEnvHit || floorHitT < envHitT)) {
        hasEnvHit = true;
        isFloorHit = true;
        envHitT = floorHitT;
    }

    // シーン上の GameObject 群を取得して判定
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    const auto& gameObjects = scene->GetGameObjects();

    if (isPlayerBullet_) {
        struct EnemyHitCandidate {
            GameObject* targetObj = nullptr;
            EnemyHealthScript* health = nullptr;
            BombProjectileScript* bomb = nullptr;
            bool isCritical = false;
            float hitT = kOne;
        };
        std::vector<EnemyHitCandidate> candidates;

        for (const auto& targetObj : gameObjects) {
            if (!targetObj || targetObj.get() == owner_ || !targetObj->IsVisible()) {
                continue;
            }
            auto* boxCol = targetObj->GetComponent<BoxColliderComponent>();
            if (!boxCol) continue;

            // 貫通弾が同じ敵・爆弾へ連続多段ヒットするのを防止
            if (std::find(hitTargets_.begin(), hitTargets_.end(), targetObj.get()) != hitTargets_.end()) {
                continue;
            }

            // 空中撃ち落とし対象（BombProjectileScript）の優先チェック
            auto* bombScript = targetObj->GetComponent<BombProjectileScript>();
            if (bombScript) {
                if (!bombScript->IsTargetable()) {
                    continue;
                }
                const AABB bombAABB = boxCol->GetWorldAABB();
                float hitT = kOne;
                if (IntersectSweptSphereAABB(segmentStart, segmentEnd, collisionRadius_, bombAABB, hitT)) {
                    if (!hasEnvHit || hitT <= envHitT) {
                        candidates.push_back({ targetObj.get(), nullptr, bombScript, true, hitT });
                    }
                }
                continue;
            }

            const std::string& name = targetObj->GetName();
            const bool isEnemyPart = (name.find(kEnemyKeyword) != std::string::npos ||
                                      name.find(kBossKeyword) != std::string::npos ||
                                      name.find(kHeadKeyword) != std::string::npos ||
                                      name.find(kBodyKeyword) != std::string::npos);
            if (!isEnemyPart) continue;

            // 幽霊化・撃破崩壊中・死亡済みの個体はすり抜け、奥の敵を狙い撃てるようにする
            EnemyAIScript* enemyAI = targetObj->GetComponent<EnemyAIScript>();
            EnemyHealthScript* enemyHealth = targetObj->GetComponent<EnemyHealthScript>();
            if ((enemyAI && enemyAI->IsGhost()) || (enemyHealth && (enemyHealth->IsDead() || enemyHealth->IsDying()))) {
                continue;
            }

            const AABB stableAABB = ComputeStableEnemyAABB(boxCol, enemyHealth);
            float hitT = kOne;
            if (IntersectSweptSphereAABB(segmentStart, segmentEnd, collisionRadius_, stableAABB, hitT)) {
                if (!hasEnvHit || hitT <= envHitT) {
                    const bool isCritical = (name.find(kHeadKeyword) != std::string::npos);
                    candidates.push_back({ targetObj.get(), enemyHealth, nullptr, isCritical, hitT });
                }
            }
        }

        // 手前の対象（敵・爆弾）から正確な順番でダメージ・貫通処理を解決
        std::sort(candidates.begin(), candidates.end(), [](const EnemyHitCandidate& lhs, const EnemyHitCandidate& rhs) {
            return lhs.hitT < rhs.hitT;
        });

        for (const auto& hit : candidates) {
            const Vector3 impactPos = LerpVec3(segmentStart, segmentEnd, hit.hitT);

            if (hit.bomb) {
                hit.bomb->TakeDamage(damage_);
                hitTargets_.push_back(hit.targetObj);
            } else {
                if (hit.health) {
                    hit.health->TakeDamage(damage_, hit.isCritical);
                }
                hitTargets_.push_back(hit.targetObj);
                ReticleControllerScript::TriggerHitMarker(hit.isCritical);

                if (auto* effectMgr = EffectManager::GetInstance()) {
                    if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
                        const uint32_t sparkCount = hit.isCritical ? kCriticalHitSparkCount : kHitSparkCount;
                        const float sparkScale = hit.isCritical ? kCriticalHitSparkScale : kHitSparkScale;
                        EffectPlayParam sparkParam;
                        sparkParam.position = impactPos;
                        sparkParam.scale = { sparkScale, sparkScale, sparkScale };
                        sparkParam.colorOverride = hit.isCritical ? kCriticalHitSparkColor : kHitSparkColor;
                        sparkPool->EmitAt(sparkCount, sparkParam);
                    }
                    const uint32_t gpuSparkCount = hit.isCritical ? kCriticalHitGpuSparkCount : kHitGpuSparkCount;
                    effectMgr->PlayGPUEffect(impactPos, gpuSparkCount);
                }

                const float shakeIntensity = hit.isCritical ? kCriticalShakeIntensity : kHitShakeIntensity;
                const float shakeDuration = hit.isCritical ? kCriticalShakeDuration : kHitShakeDuration;
                ShakeCamera(shakeIntensity, shakeDuration);
            }

            if (pierceCount_ > 0) {
                pierceCount_--;
                continue;
            }

            ReleaseBullet();
            return;
        }
    } else {
        // 敵弾の場合：プレイヤーに対する連続衝突判定
        for (const auto& targetObj : gameObjects) {
            if (!targetObj || targetObj.get() == owner_ || !targetObj->IsVisible()) {
                continue;
            }
            const std::string& name = targetObj->GetName();
            if (name == kPlayerKeyword || name.find(kPlayerKeyword) != std::string::npos) {
                auto* boxCol = targetObj->GetComponent<BoxColliderComponent>();
                if (!boxCol) continue;

                const AABB targetAABB = boxCol->GetWorldAABB();
                float hitT = kOne;
                if (IntersectSweptSphereAABB(segmentStart, segmentEnd, collisionRadius_, targetAABB, hitT)) {
                    if (!hasEnvHit || hitT <= envHitT) {
                        if (auto* playerHealth = targetObj->GetComponent<PlayerHealthScript>()) {
                            playerHealth->TakeDamage(damage_);
                        }
                        ShakeCamera(kPlayerHurtShakeIntensity, kPlayerHurtShakeDuration);
                        ReleaseBullet();
                        return;
                    }
                }
            }
        }
    }

    // 敵（またはプレイヤー）に消費されず建物・床へ衝突していた場合は着弾点へスパーク発生＆消滅
    if (hasEnvHit) {
        Vector3 envImpactPos = LerpVec3(segmentStart, segmentEnd, envHitT);
        if (isFloorHit) {
            envImpactPos.y = kStageFloorY + kFloorSparkOffsetY;
        }

        if (auto* effectMgr = EffectManager::GetInstance()) {
            if (auto* sparkPool = effectMgr->GetEffect(RouteSparkEffectSetting::kEffectName)) {
                EffectPlayParam sparkParam;
                sparkParam.position = envImpactPos;
                sparkParam.scale = { kWallHitSparkScale, kWallHitSparkScale, kWallHitSparkScale };
                sparkParam.colorOverride = kWallHitSparkColor;
                sparkPool->EmitAt(kWallHitSparkCount, sparkParam);
            }
        }

        if (isPlayerBullet_) {
            ShakeCamera(kHitShakeIntensity * kWallHitShakeScale, kHitShakeDuration);
        }
        ReleaseBullet();
    }
}

void BulletScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.85f, 0.3f, 1.0f };
    ImGui::TextColored(kHeaderColor, "【弾丸スクリプト設定】");
    ImGui::Separator();

    ImGui::DragFloat("弾速##BulletSpeed", &speed_, 0.05f, kMinSpeed, kMaxSpeed, "%.2f");
    ImGui::DragInt("最大寿命##MaxLife", &maxLifeTime_, 1, kMinLifeTime, kMaxLifeTimeLimit);
    if (ImGui::DragFloat3("見た目スケール##VisualScale", &visualScale_.x, 0.02f, 0.1f, 3.0f, "%.2f")) {
        if (owner_) {
            owner_->SetScale(visualScale_);
        }
    }
    ImGui::DragFloat("当たり判定半径##ColRadius", &collisionRadius_, 0.02f, 0.05f, 2.0f, "%.2f");
    ImGui::DragInt("威力##Damage", &damage_, 1, 1, 100);
    ImGui::Checkbox("自機弾フラグ##IsPlayerBullet", &isPlayerBullet_);

    ImGui::Text("寿命進行: %d / %d", currentLifeTimer_, maxLifeTime_);
    ImGui::Text("状態: %s", isDead_ ? "消滅(Dead)" : "アクティブ(Alive)");
#endif
}
