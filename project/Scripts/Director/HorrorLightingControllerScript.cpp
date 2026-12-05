#include "Scripts/Director/HorrorLightingControllerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/EnemyHealthScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Stage/SkydomeScript.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Core/SceneManager.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Component/Components/LightComponent.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"
#include "Engine/Graphics/Objects/Light/Manager/LightManager.h"
#include "Engine/Graphics/PostProcess/PostProcess.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(HorrorLightingControllerScript)

namespace {
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kDegToRad = kPi / 180.0f;
    constexpr float kAngleSafetyEpsilonDeg = 0.5f;
    constexpr float kMinSpotAngleDeg = 1.0f;
    constexpr float kMaxSpotAngleDeg = 85.0f;

    constexpr Vector3 kLocalRight = { 1.0f, 0.0f, 0.0f };
    constexpr Vector3 kLocalUp = { 0.0f, 1.0f, 0.0f };
    constexpr Vector3 kLocalForward = { 0.0f, 0.0f, 1.0f };

    constexpr const char* kMainCameraName = "MainCamera";
    constexpr const char* kPlayerObjectName = "Player";

    // 敵 6 種別ごとの視線スポットライトプロファイル定数
    constexpr HorrorLightingControllerScript::EnemyLightProfile kNormalEnemyProfile = {
        { 1.0f, 0.30f, 0.14f, 1.0f }, 1.9f, 22.0f, 2.0f, 5.5f, 14.0f
    };
    constexpr HorrorLightingControllerScript::EnemyLightProfile kFastEnemyProfile = {
        { 0.28f, 0.75f, 1.0f, 1.0f }, 1.8f, 19.0f, 2.0f, 5.0f, 12.5f
    };
    constexpr HorrorLightingControllerScript::EnemyLightProfile kShooterEnemyProfile = {
        { 0.22f, 1.0f, 0.42f, 1.0f }, 2.4f, 36.0f, 1.7f, 2.8f, 7.0f
    };
    constexpr HorrorLightingControllerScript::EnemyLightProfile kHeavyEnemyProfile = {
        { 1.0f, 0.10f, 0.12f, 1.0f }, 2.8f, 34.0f, 1.8f, 8.5f, 19.0f
    };
    constexpr HorrorLightingControllerScript::EnemyLightProfile kBomberEnemyProfile = {
        { 1.0f, 0.78f, 0.14f, 1.0f }, 2.1f, 30.0f, 1.9f, 7.0f, 16.0f
    };
    constexpr HorrorLightingControllerScript::EnemyLightProfile kBossEnemyProfile = {
        { 0.92f, 0.16f, 1.0f, 1.0f }, 3.3f, 46.0f, 1.7f, 10.0f, 22.0f
    };

    // ImGui 調整範囲定数
    constexpr float kMaxAmbientIntensityUi = 0.5f;
    constexpr float kMinVignetteScaleUi = 1.0f;
    constexpr float kMaxVignetteScaleUi = 32.0f;
    constexpr float kMinVignetteExpUi = 0.05f;
    constexpr float kMaxVignetteExpUi = 2.5f;
    constexpr float kMaxPlayerIntensityUi = 12.0f;
    constexpr float kMinLightDistanceUi = 5.0f;
    constexpr float kMaxLightDistanceUi = 150.0f;
    constexpr float kMinDecayUi = 0.2f;
    constexpr float kMaxDecayUi = 5.0f;
    constexpr float kMaxGunFillIntensityUi = 3.0f;
    constexpr float kMinGunFillRadiusUi = 0.5f;
    constexpr float kMaxGunFillRadiusUi = 5.0f;
    constexpr float kMinEnemyMulUi = 0.1f;
    constexpr float kMaxEnemyMulUi = 3.0f;
    constexpr float kMinFogDistUi = 1.0f;
    constexpr float kMaxFogDistUi = 120.0f;
    constexpr float kMaxBlurRadiusUi = 14.0f;

    Vector4 LerpColor(const Vector4& a, const Vector4& b, float t) {
        return {
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t,
            a.z + (b.z - a.z) * t,
            a.w + (b.w - a.w) * t
        };
    }

    float LerpFloat(float a, float b, float t) {
        return a + (b - a) * t;
    }

    SpotLight BuildSpotLight(
        const Vector4& color,
        const Vector3& position,
        const Vector3& direction,
        float intensity,
        float distance,
        float decay,
        float innerAngleDeg,
        float outerAngleDeg) {
        const float clampedOuter = std::clamp(outerAngleDeg, kMinSpotAngleDeg, kMaxSpotAngleDeg);
        const float clampedInner = std::clamp(
            innerAngleDeg,
            kMinSpotAngleDeg,
            (std::max)(kMinSpotAngleDeg, clampedOuter - kAngleSafetyEpsilonDeg));

        SpotLight light{};
        light.color = color;
        light.position = position;
        light.intensity = intensity;
        light.direction = Math::Normalize(direction);
        light.distance = distance;
        light.decay = decay;
        light.cosAngle = std::cos(clampedOuter * kDegToRad);
        light.cosFalloffStart = std::cos(clampedInner * kDegToRad);
        light.padding = 0.0f;
        return light;
    }

    struct EnemyLightCandidate {
        GameObject* object = nullptr;
        EnemyAIScript* ai = nullptr;
        EnemyHealthScript* health = nullptr;
        float distSq = 0.0f;
    };
}

HorrorLightingControllerScript::HorrorLightingControllerScript()
    : ScriptComponent("HorrorLightingControllerScript") {
}

HorrorLightingControllerScript::~HorrorLightingControllerScript() {
    CleanupGlobalEffects();
}

void HorrorLightingControllerScript::Awake() {
    darknessFactor_ = kZero;
    effectTimerSec_ = kZero;
    activeEnemyLightCount_ = 0;
    isOriginalEnvSaved_ = false;
    isVignetteOwned_ = false;
    isDepthFogBlurOwned_ = false;
    isClearColorOwned_ = false;
    origClearColorMode_ = static_cast<int>(PostClearColorMode::Blue);
}

void HorrorLightingControllerScript::Start() {
    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    LightComponent* dirLight = nullptr;
    SkydomeScript* skydome = nullptr;
    GameObject* playerObj = nullptr;
    PlayerHealthScript* playerHealth = nullptr;
    ResolveSceneTargets(scene, dirLight, skydome, playerObj, playerHealth);
}

void HorrorLightingControllerScript::OnDestroy() {
    CleanupGlobalEffects();
}

void HorrorLightingControllerScript::CleanupGlobalEffects() {
    if (auto* lightMgr = LightResource::GetLightManager()) {
        lightMgr->ClearDynamicLights();
    }
    if (auto* effectMgr = EffectManager::GetInstance()) {
        effectMgr->SetDistanceFade(kZero, kOne, kZero);
    }
    if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
        if (isVignetteOwned_) {
            postProcess->SetVignetteActive(false);
            isVignetteOwned_ = false;
        }
        if (isDepthFogBlurOwned_) {
            postProcess->SetDepthFogBlurActive(false);
            isDepthFogBlurOwned_ = false;
        }
        if (isClearColorOwned_) {
            postProcess->SetClearColorMode(static_cast<PostClearColorMode>(origClearColorMode_));
            isClearColorOwned_ = false;
        }
    }
}

void HorrorLightingControllerScript::ResolveSceneTargets(
    Scene* scene,
    LightComponent*& outDirLight,
    SkydomeScript*& outSkydome,
    GameObject*& outPlayerObj,
    PlayerHealthScript*& outPlayerHealth) {
    outDirLight = nullptr;
    outSkydome = nullptr;
    outPlayerObj = nullptr;
    outPlayerHealth = nullptr;
    if (!scene) return;

    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj) continue;

        if (!outDirLight) {
            if (auto* light = obj->GetComponent<LightComponent>()) {
                if (light->GetLightType() == LightComponent::LightType::Directional) {
                    outDirLight = light;
                }
            }
        }
        if (!outSkydome) {
            if (auto* sky = obj->GetComponent<SkydomeScript>()) {
                outSkydome = sky;
            }
        }
        if (!outPlayerObj) {
            if (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>()) {
                outPlayerObj = obj.get();
                outPlayerHealth = obj->GetComponent<PlayerHealthScript>();
            }
        }
    }

    if (!isOriginalEnvSaved_ && (outDirLight || outSkydome)) {
        if (outDirLight) {
            origDirLightColor_ = outDirLight->GetColor();
            origDirLightIntensity_ = outDirLight->GetIntensity();
        }
        if (outSkydome) {
            origSkydomeColor_ = outSkydome->GetColor();
        }
        isOriginalEnvSaved_ = true;
    }
}

void HorrorLightingControllerScript::UpdateDarknessFactor() {
    effectTimerSec_ += kFrameTimeStepSec;

    bool shouldDarken = false;
    if (enableHorrorLighting_) {
        if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
            const auto phase = phaseCtrl->GetCurrentPhase();
            shouldDarken = (phase == GamePhaseControllerScript::Phase::Countdown
                || phase == GamePhaseControllerScript::Phase::Play);
        }
    }

    const float target = shouldDarken ? kOne : kZero;
    if (darknessFactor_ < target) {
        darknessFactor_ = (std::min)(target, darknessFactor_ + kDarknessFadeInSpeed);
    } else if (darknessFactor_ > target) {
        darknessFactor_ = (std::max)(target, darknessFactor_ - kDarknessFadeOutSpeed);
    }
}

void HorrorLightingControllerScript::ApplyEnvironmentDarkness(LightComponent* dirLight, SkydomeScript* skydome) {
    const float t = darknessFactor_;

    if (dirLight && isOriginalEnvSaved_) {
        dirLight->SetColor(LerpColor(origDirLightColor_, nightMoonColor_, t));
        dirLight->SetIntensity(LerpFloat(origDirLightIntensity_, nightAmbientIntensity_, t));
    }

    if (skydome && isOriginalEnvSaved_) {
        skydome->SetColor(LerpColor(origSkydomeColor_, nightSkydomeColor_, t));
    }

    if (auto* postProcess = SceneManager::GetInstance()->GetPostProcess()) {
        const bool isDarkActive = (t > kMinActiveDarkness);
        if (isDarkActive) {
            if (!isClearColorOwned_) {
                origClearColorMode_ = static_cast<int>(postProcess->GetClearColorMode());
                isClearColorOwned_ = true;
            }
            if (postProcess->GetClearColorMode() != PostClearColorMode::Black) {
                postProcess->SetClearColorMode(PostClearColorMode::Black);
            }
        } else if (isClearColorOwned_) {
            postProcess->SetClearColorMode(static_cast<PostClearColorMode>(origClearColorMode_));
            isClearColorOwned_ = false;
        }

        const bool wantDepthFogBlur = enableDepthFogBlur_ && isDarkActive;
        if (wantDepthFogBlur) {
            postProcess->SetDepthFogBlurActive(true);
            postProcess->SetDepthFogBlurParams(
                depthFogColor_,
                depthFogDensity_,
                depthFogStart_,
                depthFogEnd_,
                depthBlurStart_,
                depthBlurEnd_,
                depthMaxBlurPx_,
                t);
            isDepthFogBlurOwned_ = true;
        } else if (isDepthFogBlurOwned_) {
            postProcess->SetDepthFogBlurActive(false);
            isDepthFogBlurOwned_ = false;
        }

        // 深度バッファに書き込まないパーティクル群も同一距離カーブで闇・霧へ自然に溶かす
        if (auto* effectMgr = EffectManager::GetInstance()) {
            effectMgr->SetDistanceFade(depthFogStart_, depthFogEnd_, wantDepthFogBlur ? t : kZero);
        }

        const bool wantVignette = enableVignette_ && isDarkActive;
        if (wantVignette) {
            postProcess->SetVignetteActive(true);
            postProcess->SetVignetteScale(vignetteScale_);
            postProcess->SetVignetteExponent(vignetteExponent_ * t);
            isVignetteOwned_ = true;
        } else if (isVignetteOwned_) {
            postProcess->SetVignetteActive(false);
            isVignetteOwned_ = false;
        }
    }
}

void HorrorLightingControllerScript::OnUpdate() {
    UpdateDarknessFactor();

    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    LightComponent* dirLight = nullptr;
    SkydomeScript* skydome = nullptr;
    GameObject* playerObj = nullptr;
    PlayerHealthScript* playerHealth = nullptr;
    ResolveSceneTargets(scene, dirLight, skydome, playerObj, playerHealth);
    ApplyEnvironmentDarkness(dirLight, skydome);
}

void HorrorLightingControllerScript::OnLateUpdate() {
    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    LightComponent* dirLight = nullptr;
    SkydomeScript* skydome = nullptr;
    GameObject* playerObj = nullptr;
    PlayerHealthScript* playerHealth = nullptr;
    ResolveSceneTargets(scene, dirLight, skydome, playerObj, playerHealth);

    RebuildDynamicLights(scene, playerObj, playerHealth);
}

void HorrorLightingControllerScript::RebuildDynamicLights(
    Scene* scene,
    GameObject* playerObj,
    PlayerHealthScript* playerHealth) {
    auto* lightMgr = LightResource::GetLightManager();
    if (!lightMgr) return;

    lightMgr->ClearDynamicLights();
    activeEnemyLightCount_ = 0;

    // スタート／ゴール 3Dゲートは DrawRoute・Play 問わず点光源で明るく照らす
    SubmitGateLights(scene, lightMgr);

    if (darknessFactor_ <= kMinActiveDarkness) {
        return;
    }

    // MainCamera の最新位置・姿勢を取得（DrawRoute 以外は主視点／シネマティック視点を反映）
    BaseCamera* camera = nullptr;
    if (auto* camMgr = CameraResource::GetCameraManager()) {
        camera = camMgr->GetCamera(kMainCameraName);
        if (!camera) {
            camera = camMgr->GetActiveCamera();
        }
    }
    if (!camera) return;

    const Vector3 camPos = camera->GetPosition();
    const Vector3 camRot = camera->GetCalculatedRotation();
    const Matrix4x4 camRotMat = Math::MakeRotateMatrix(camRot.x, camRot.y, camRot.z);
    const Vector3 camForward = Math::Normalize(Math::TransformNormal(kLocalForward, camRotMat));
    const Vector3 camRight = Math::Normalize(Math::TransformNormal(kLocalRight, camRotMat));
    const Vector3 camUp = Math::Normalize(Math::TransformNormal(kLocalUp, camRotMat));

    const Vector3 referencePos = playerObj ? playerObj->GetPosition() : camPos;

    // 幽霊接近判定を先に行うため、先に敵リストを収集してからスロット 0 にプレイヤーを登録
    bool hasNearbyGhost = false;
    if (scene) {
        const float ghostRadiusSq = kGhostFlickerRadius * kGhostFlickerRadius;
        for (const auto& obj : scene->GetGameObjects()) {
            if (!obj || !obj->IsVisible()) continue;
            auto* ai = obj->GetComponent<EnemyAIScript>();
            if (!ai || !ai->IsGhost()) continue;
            const Vector3 diff = Math::Subtract(obj->GetPosition(), referencePos);
            const float distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
            if (distSq <= ghostRadiusSq) {
                hasNearbyGhost = true;
                break;
            }
        }
    }

    const float flickerMul = ComputePlayerFlickerMultiplier(playerHealth, hasNearbyGhost);
    SubmitPlayerLights(lightMgr, camPos, camForward, camRight, camUp, flickerMul);

    if (enableEnemyLights_ && scene) {
        SubmitEnemySightLights(scene, lightMgr, referencePos);
    }
}

void HorrorLightingControllerScript::SubmitGateLights(Scene* scene, LightManager* lightMgr) {
    if (!scene || !lightMgr) return;

    RouteManagerScript* routeMgr = nullptr;
    if (scene->GetDirector()) {
        routeMgr = scene->GetDirector()->GetScript<RouteManagerScript>();
    }
    if (!routeMgr) return;

    const float startZ = routeMgr->GetCurrentAreaStartZ();
    const float goalZ = routeMgr->GetCurrentAreaGoalZ();
    const float pulse = kGateLightPulseBase + kGateLightPulseAmp * std::sin(effectTimerSec_ * kGateLightPulseSpeed);

    const float startIntensity = LerpFloat(kStartGateLightIntensityDraw, kStartGateLightIntensityPlay, darknessFactor_) * pulse;
    const float goalIntensity = LerpFloat(kGoalGateLightIntensityDraw, kGoalGateLightIntensityPlay, darknessFactor_) * pulse;

    // スタートゲート前後2灯（エメラルドグリーンで支柱と足元道路を明るく照射）
    PointLight startFront{};
    startFront.color = kStartGateLightColor;
    startFront.position = { kZero, kStartGateLightHeight, startZ + kStartGateLightOffsetZ };
    startFront.intensity = startIntensity;
    startFront.radius = kStartGateLightRadius;
    startFront.decay = kStartGateLightDecay;
    lightMgr->AddDynamicPointLight(startFront);

    PointLight startBack = startFront;
    startBack.position = { kZero, kStartGateLightHeight, startZ - kStartGateLightOffsetZ };
    lightMgr->AddDynamicPointLight(startBack);

    // ゴールゲート正面＆頭頂2灯（鮮烈レッドで脱出ポータルと周囲廃墟を明るく照射）
    PointLight goalFront{};
    goalFront.color = kGoalGateLightColor;
    goalFront.position = { kZero, kGoalGateLightFrontHeight, goalZ + kGoalGateLightFrontOffsetZ };
    goalFront.intensity = goalIntensity;
    goalFront.radius = kGoalGateLightRadius;
    goalFront.decay = kGoalGateLightDecay;
    lightMgr->AddDynamicPointLight(goalFront);

    PointLight goalCrown{};
    goalCrown.color = kGoalGateLightColor;
    goalCrown.position = { kZero, kGoalGateLightCrownHeight, goalZ + kGoalGateLightCrownOffsetZ };
    goalCrown.intensity = goalIntensity * kGoalGateCrownIntensityRatio;
    goalCrown.radius = kGoalGateLightCrownRadius;
    goalCrown.decay = kGoalGateLightDecay;
    lightMgr->AddDynamicPointLight(goalCrown);
}

void HorrorLightingControllerScript::SubmitPlayerLights(
    LightManager* lightMgr,
    const Vector3& camPos,
    const Vector3& camForward,
    const Vector3& camRight,
    const Vector3& camUp,
    float flickerMul) {
    // 1. スロット 0：プレイヤー視線フラッシュライト（スポットライト）
    const Vector3 flashPos = {
        camPos.x + camRight.x * playerOffsetRight_ + camUp.x * playerOffsetUp_ + camForward.x * playerOffsetForward_,
        camPos.y + camRight.y * playerOffsetRight_ + camUp.y * playerOffsetUp_ + camForward.y * playerOffsetForward_,
        camPos.z + camRight.z * playerOffsetRight_ + camUp.z * playerOffsetUp_ + camForward.z * playerOffsetForward_
    };

    const float effectiveIntensity = playerLightIntensity_ * darknessFactor_ * flickerMul;
    const SpotLight playerSpot = BuildSpotLight(
        playerLightColor_,
        flashPos,
        camForward,
        effectiveIntensity,
        playerLightDistance_,
        playerLightDecay_,
        playerInnerAngleDeg_,
        playerOuterAngleDeg_);
    lightMgr->AddDynamicSpotLight(playerSpot);

    // 2. 手持ち銃の黒潰れ防止用・手元極小点光源
    if (gunFillIntensity_ > kZero && gunFillRadius_ > kZero) {
        PointLight gunFill{};
        gunFill.color = playerLightColor_;
        gunFill.position = {
            camPos.x + camRight.x * kGunFillOffsetRight + camUp.x * kGunFillOffsetUp + camForward.x * kGunFillOffsetForward,
            camPos.y + camRight.y * kGunFillOffsetRight + camUp.y * kGunFillOffsetUp + camForward.y * kGunFillOffsetForward,
            camPos.z + camRight.z * kGunFillOffsetRight + camUp.z * kGunFillOffsetUp + camForward.z * kGunFillOffsetForward
        };
        gunFill.intensity = gunFillIntensity_ * darknessFactor_ * flickerMul;
        gunFill.radius = gunFillRadius_;
        gunFill.decay = kDefaultGunFillDecay;
        lightMgr->AddDynamicPointLight(gunFill);
    }
}

void HorrorLightingControllerScript::SubmitEnemySightLights(
    Scene* scene,
    LightManager* lightMgr,
    const Vector3& referencePos) {
    std::vector<EnemyLightCandidate> candidates;

    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj || !obj->IsVisible()) continue;

        auto* ai = obj->GetComponent<EnemyAIScript>();
        if (!ai || ai->IsDead() || ai->IsGhost()) continue;

        auto* health = obj->GetComponent<EnemyHealthScript>();
        if (health && health->IsDying()) continue;

        const Vector3 pos = obj->GetPosition();
        const Vector3 diff = Math::Subtract(pos, referencePos);
        const float distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;

        EnemyLightCandidate candidate{};
        candidate.object = obj.get();
        candidate.ai = ai;
        candidate.health = health;
        candidate.distSq = distSq;
        candidates.push_back(candidate);
    }

    // プレイヤーに最も近い敵から優先的に GPU スポットライト枠（残り最大 23 灯）を割り当て
    std::sort(candidates.begin(), candidates.end(),
        [](const EnemyLightCandidate& lhs, const EnemyLightCandidate& rhs) {
            return lhs.distSq < rhs.distSq;
        });

    const int maxEnemySlots = (std::max)(0, kMaxSpotLights - 1);
    const int assignCount = (std::min)(static_cast<int>(candidates.size()), maxEnemySlots);

    for (int i = 0; i < assignCount; ++i) {
        const auto& c = candidates[static_cast<size_t>(i)];
        const Vector3 pos = c.object->GetPosition();
        const Vector3 rot = c.object->GetRotate();
        const Vector3 scale = c.object->GetScale();

        const Matrix4x4 rotMat = Math::MakeRotateMatrix(rot.x, rot.y, rot.z);
        const Vector3 forward = Math::Normalize(Math::TransformNormal(kLocalForward, rotMat));
        const Vector3 up = Math::Normalize(Math::TransformNormal(kLocalUp, rotMat));

        const Vector3 eyePos = {
            pos.x + up.x * (scale.y * kEnemyEyeUpOffsetRatio) + forward.x * (scale.z * kEnemyEyeForwardOffsetRatio),
            pos.y + up.y * (scale.y * kEnemyEyeUpOffsetRatio) + forward.y * (scale.z * kEnemyEyeForwardOffsetRatio),
            pos.z + up.z * (scale.y * kEnemyEyeUpOffsetRatio) + forward.z * (scale.z * kEnemyEyeForwardOffsetRatio)
        };

        const EnemyLightProfile profile = ResolveEnemyLightProfile(c.health);
        float stateIntensityMul = kOne;
        const auto aiState = c.ai->GetAiState();
        if (c.health && c.health->IsSpawnIntroActive()) {
            const float progress = c.health->GetSpawnIntroProgress();
            if (progress <= kEnemySpawnLightStartProgress) {
                stateIntensityMul = kEnemySpawnLightMinMul;
            } else {
                const float wakeT = std::clamp(
                    (progress - kEnemySpawnLightStartProgress) / (kOne - kEnemySpawnLightStartProgress),
                    kZero, kOne);
                stateIntensityMul = LerpFloat(kEnemySpawnLightMinMul, kOne, wakeT * wakeT);
            }
        } else if (c.ai->IsStunnedOrDowned()) {
            stateIntensityMul = kEnemyDownedIntensityMul;
        } else if (aiState == EnemyAIScript::AiState::AttackCharge
            || aiState == EnemyAIScript::AiState::PounceStrike) {
            const float pulse = std::sin(effectTimerSec_ * kEnemyChargePulseFreq);
            stateIntensityMul = kEnemyChargePulseBase + kEnemyChargePulseAmp * pulse;
        }

        const float intensity = profile.intensity * enemyLightIntensityMul_ * stateIntensityMul * darknessFactor_;
        const float distance = profile.distance * enemyLightDistanceMul_;

        const SpotLight enemySpot = BuildSpotLight(
            profile.color,
            eyePos,
            forward,
            intensity,
            distance,
            profile.decay,
            profile.innerAngleDeg,
            profile.outerAngleDeg);
        lightMgr->AddDynamicSpotLight(enemySpot);
        activeEnemyLightCount_++;
    }
}

HorrorLightingControllerScript::EnemyLightProfile HorrorLightingControllerScript::ResolveEnemyLightProfile(
    const EnemyHealthScript* health) {
    if (!health) {
        return kNormalEnemyProfile;
    }
    if (health->IsBoss()) return kBossEnemyProfile;
    if (health->IsHeavy()) return kHeavyEnemyProfile;
    if (health->IsShooter()) return kShooterEnemyProfile;
    if (health->IsBomber()) return kBomberEnemyProfile;
    if (health->IsFast()) return kFastEnemyProfile;
    return kNormalEnemyProfile;
}

float HorrorLightingControllerScript::ComputePlayerFlickerMultiplier(
    const PlayerHealthScript* playerHealth,
    bool hasNearbyGhost) const {
    if (!enablePlayerFlicker_) {
        return kOne;
    }

    const bool isHit = (playerHealth != nullptr && playerHealth->IsInvincible());
    if (!isHit && !hasNearbyGhost) {
        return kOne;
    }

    const float wave = std::sin(effectTimerSec_ * kFlickerPrimaryFreq)
        * std::cos(effectTimerSec_ * kFlickerSecondaryFreq);
    const float amp = isHit ? kFlickerHitAmp : kFlickerGhostAmp;
    const float mul = kOne - amp * std::abs(wave);
    return std::clamp(mul, kFlickerMinMultiplier, kOne);
}

void HorrorLightingControllerScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.85f, 0.55f, 1.0f, 1.0f };
    ImGui::TextColored(kHeaderColor, "【ホラー視線ライティング制御 (Horror Lighting)】");
    ImGui::Separator();

    bool changed = false;
    changed |= ImGui::Checkbox("ホラー暗闇ライティングを有効化##HorrorEnable", &enableHorrorLighting_);
    ImGui::Text("現在の暗闇適用度: %.2f | 点灯中の敵ライト: %d / %d",
        darknessFactor_, activeEnemyLightCount_, kMaxSpotLights - 1);

    if (ImGui::TreeNode("暗闇環境＆ビネット##HorrorEnv")) {
        changed |= ImGui::ColorEdit4("夜間月光カラー##NightMoonCol", &nightMoonColor_.x);
        changed |= ImGui::SliderFloat("夜間環境光輝度##NightAmb", &nightAmbientIntensity_, kZero, kMaxAmbientIntensityUi, "%.3f");
        changed |= ImGui::ColorEdit4("夜間天球カラー##NightSkyCol", &nightSkydomeColor_.x);
        changed |= ImGui::Checkbox("周辺減光ビネットを有効化##HorrorVignette", &enableVignette_);
        if (enableVignette_) {
            changed |= ImGui::SliderFloat("ビネット Scale##VigScale", &vignetteScale_, kMinVignetteScaleUi, kMaxVignetteScaleUi, "%.1f");
            changed |= ImGui::SliderFloat("ビネット Exponent##VigExp", &vignetteExponent_, kMinVignetteExpUi, kMaxVignetteExpUi, "%.2f");
        }
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("遠景ぼかし＆暗闇フォグ##HorrorDepthFogBlur")) {
        changed |= ImGui::Checkbox("遠景ぼかし＆暗闇フォグを有効化##EnableDFB", &enableDepthFogBlur_);
        if (enableDepthFogBlur_) {
            changed |= ImGui::SliderFloat("ぼかし開始距離 (m)##DFBBlurS", &depthBlurStart_, kMinFogDistUi, kMaxFogDistUi, "%.1f");
            changed |= ImGui::SliderFloat("ぼかし最大距離 (m)##DFBBlurE", &depthBlurEnd_, kMinFogDistUi, kMaxFogDistUi, "%.1f");
            changed |= ImGui::SliderFloat("最大ボケ半径 (px)##DFBBlurR", &depthMaxBlurPx_, kZero, kMaxBlurRadiusUi, "%.1f");
            ImGui::Separator();
            changed |= ImGui::ColorEdit3("暗霧カラー##DFBCol", &depthFogColor_.x);
            changed |= ImGui::SliderFloat("暗霧の濃さ##DFBDens", &depthFogDensity_, kZero, kOne, "%.2f");
            changed |= ImGui::SliderFloat("暗霧開始距離 (m)##DFBFogS", &depthFogStart_, kMinFogDistUi, kMaxFogDistUi, "%.1f");
            changed |= ImGui::SliderFloat("暗霧到達距離 (m)##DFBFogE", &depthFogEnd_, kMinFogDistUi, kMaxFogDistUi, "%.1f");
        }
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("プレイヤー視線フラッシュライト##HorrorPlayerLight")) {
        changed |= ImGui::ColorEdit4("ライトカラー##PlayerSpotCol", &playerLightColor_.x);
        changed |= ImGui::SliderFloat("輝度##PlayerSpotInt", &playerLightIntensity_, kZero, kMaxPlayerIntensityUi, "%.2f");
        changed |= ImGui::SliderFloat("到達距離 (m)##PlayerSpotDist", &playerLightDistance_, kMinLightDistanceUi, kMaxLightDistanceUi, "%.1f");
        changed |= ImGui::SliderFloat("距離減衰率##PlayerSpotDecay", &playerLightDecay_, kMinDecayUi, kMaxDecayUi, "%.2f");
        changed |= ImGui::SliderFloat("内角 (度)##PlayerSpotIn", &playerInnerAngleDeg_, kMinSpotAngleDeg, kMaxSpotAngleDeg, "%.1f deg");
        changed |= ImGui::SliderFloat("外角 (度)##PlayerSpotOut", &playerOuterAngleDeg_, kMinSpotAngleDeg, kMaxSpotAngleDeg, "%.1f deg");
        changed |= ImGui::Checkbox("被弾・幽霊接近時の明滅演出##PlayerFlicker", &enablePlayerFlicker_);
        changed |= ImGui::SliderFloat("手持ち銃補助光の輝度##GunFillInt", &gunFillIntensity_, kZero, kMaxGunFillIntensityUi, "%.2f");
        changed |= ImGui::SliderFloat("手持ち銃補助光の半径 (m)##GunFillRad", &gunFillRadius_, kMinGunFillRadiusUi, kMaxGunFillRadiusUi, "%.2f");
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("敵 6 種の視線スポットライト##HorrorEnemyLight")) {
        changed |= ImGui::Checkbox("敵の視線ライトを有効化##EnemyLightsEnable", &enableEnemyLights_);
        changed |= ImGui::SliderFloat("敵ライト輝度倍率##EnemyIntMul", &enemyLightIntensityMul_, kMinEnemyMulUi, kMaxEnemyMulUi, "%.2f");
        changed |= ImGui::SliderFloat("敵ライト距離倍率##EnemyDistMul", &enemyLightDistanceMul_, kMinEnemyMulUi, kMaxEnemyMulUi, "%.2f");
        ImGui::TreePop();
    }

    // エディタポーズ中の調整でも即時プレビュー反映
    if (changed) {
        auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
        LightComponent* dirLight = nullptr;
        SkydomeScript* skydome = nullptr;
        GameObject* playerObj = nullptr;
        PlayerHealthScript* playerHealth = nullptr;
        ResolveSceneTargets(scene, dirLight, skydome, playerObj, playerHealth);
        ApplyEnvironmentDarkness(dirLight, skydome);
        RebuildDynamicLights(scene, playerObj, playerHealth);
    }
#endif
}
