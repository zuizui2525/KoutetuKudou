#include "Scripts/Stage/RestraintTrapScript.h"
#include "Scripts/Stage/RestraintRushSpawnerScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteHudScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/3d/Cylinder/CylinderObject.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include <algorithm>
#include <cmath>
#include <string>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(RestraintTrapScript)

std::vector<RestraintTrapScript*> RestraintTrapScript::sActiveTraps_;

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    const std::string kAlphaPsoKey = "Object3D_Alpha";
    const std::string kWhiteTexKey = "white";
    constexpr int kUnlitLightingMode = 0;
    constexpr float kPulseCycleMax = 1.0f;
    constexpr float kActivePulseMultiplier = 2.2f;
    constexpr float kCageHalfRatio = 0.5f;
    constexpr float kHalf = 0.5f;
    constexpr float kHoverPulseFrequency = 4.0f;
    constexpr float kHoverWhiteBlendDisc = 0.45f;
    constexpr float kHoverWhiteBlendRing = 0.72f;
    constexpr float kHoverWhiteBlendCage = 0.52f;
    constexpr float kHoverAlphaBoost = 1.55f;
    constexpr float kHoverCageAlphaBoost = 2.15f;
    constexpr float kHoverRingPulseScaleAmp = 0.07f;
    constexpr float kHoverCageHeightMul = 2.80f;
    constexpr float kHoverLockRingLiftY = 1.80f;
    constexpr float kMaxHoverAlpha = 0.96f;
    constexpr const char* kPlayerObjectName = "Player";

    Vector4 BlendTrapTowardWhite(const Vector4& color, float whiteRatio, float alphaMul) {
        return {
            color.x + (kOne - color.x) * whiteRatio,
            color.y + (kOne - color.y) * whiteRatio,
            color.z + (kOne - color.z) * whiteRatio,
            (std::min)(kMaxHoverAlpha, color.w * alphaMul)
        };
    }
}

RestraintTrapScript::RestraintTrapScript()
    : ScriptComponent("RestraintTrapScript") {
    sActiveTraps_.push_back(this);
}

RestraintTrapScript::~RestraintTrapScript() {
    auto it = std::find(sActiveTraps_.begin(), sActiveTraps_.end(), this);
    if (it != sActiveTraps_.end()) {
        sActiveTraps_.erase(it);
    }

    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }

    groundDisc_.reset();
    outerRing_.reset();
    innerPulseRing_.reset();
    floatingLockRing_.reset();
    energyCage_.reset();
}

RestraintRushSpawnerScript* RestraintTrapScript::ResolveRushSpawner() const {
    if (!rushSpawner_ && owner_) {
        rushSpawner_ = owner_->GetComponent<RestraintRushSpawnerScript>();
    }
    return rushSpawner_;
}

void RestraintTrapScript::ResetAllTraps() {
    for (auto* trap : sActiveTraps_) {
        if (trap) {
            trap->ResetTrap();
        }
    }
}

void RestraintTrapScript::ResetTrap() {
    state_ = TrapState::Armed;
    activeTimerFrames_ = 0;
    visualPulseTimer_ = kZero;
    disarmFadeAlpha_ = kFullVisibleAlpha;

    if (auto* spawner = ResolveRushSpawner()) {
        spawner->ResetRush();
    }
    SyncDurationFromRushCount();
}

void RestraintTrapScript::SyncDurationFromRushCount() {
    if (IsTriggerRushOnActivate() && autoCalcDurationByEnemyCount_) {
        restraintDurationSec_ = static_cast<float>((std::max)(kMinEnemyDurationCount, GetRushEnemyCount())) * durationPerEnemySec_;
    }
}

float RestraintTrapScript::GetEffectiveRestraintDurationSec() const {
    if (IsTriggerRushOnActivate() && autoCalcDurationByEnemyCount_) {
        return static_cast<float>((std::max)(kMinEnemyDurationCount, GetRushEnemyCount())) * durationPerEnemySec_;
    }
    return restraintDurationSec_;
}

void RestraintTrapScript::SetDurationPerEnemySec(float secPerEnemy) {
    durationPerEnemySec_ = std::clamp(secPerEnemy, kMinDurationPerEnemySec, kMaxDurationPerEnemySec);
    SyncDurationFromRushCount();
}

void RestraintTrapScript::SetAutoCalcDurationByEnemyCount(bool enable) {
    autoCalcDurationByEnemyCount_ = enable;
    SyncDurationFromRushCount();
}

bool RestraintTrapScript::IsTriggerRushOnActivate() const {
    if (auto* spawner = ResolveRushSpawner()) {
        return spawner->IsRushEnabled();
    }
    return false;
}

void RestraintTrapScript::SetTriggerRushOnActivate(bool enable) {
    if (auto* spawner = ResolveRushSpawner()) {
        spawner->SetRushEnabled(enable);
    }
    SyncDurationFromRushCount();
}

int RestraintTrapScript::GetRushEnemyCount() const {
    if (auto* spawner = ResolveRushSpawner()) {
        return spawner->GetRushEnemyCount();
    }
    return RestraintRushSpawnerScript::kDefaultRushEnemyCount;
}

void RestraintTrapScript::SetRushEnemyCount(int count) {
    if (auto* spawner = ResolveRushSpawner()) {
        spawner->SetRushEnemyCount(count);
    }
    SyncDurationFromRushCount();
}

Vector4 RestraintTrapScript::GetMapColor() const {
    return (state_ == TrapState::Active) ? kActiveRingColor : kArmedRingColor;
}

void RestraintTrapScript::Awake() {
    ResetTrap();
    EnsureVisuals();
}

void RestraintTrapScript::Start() {
    ResolveRushSpawner();
    SyncDurationFromRushCount();
    EnsureVisuals();
}

void RestraintTrapScript::EnsureVisuals() {
    if (!groundDisc_) {
        groundDisc_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kDiscInnerRadius);
        groundDisc_->SetAutoRegisterHierarchy(false);
        groundDisc_->Initialize(kUnlitLightingMode);
    }
    if (!outerRing_) {
        outerRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kOuterRingInnerRadius);
        outerRing_->SetAutoRegisterHierarchy(false);
        outerRing_->Initialize(kUnlitLightingMode);
    }
    if (!innerPulseRing_) {
        innerPulseRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kPulseRingInnerRadius);
        innerPulseRing_->SetAutoRegisterHierarchy(false);
        innerPulseRing_->Initialize(kUnlitLightingMode);
    }
    if (!floatingLockRing_) {
        floatingLockRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kFloatingRingInnerRadius);
        floatingLockRing_->SetAutoRegisterHierarchy(false);
        floatingLockRing_->Initialize(kUnlitLightingMode);
    }
    if (!energyCage_) {
        energyCage_ = std::make_unique<CylinderObject>();
        energyCage_->SetAutoRegisterHierarchy(false);
        energyCage_->SetRadius(kUnitBaseRadius);
        energyCage_->SetHeight(kUnitBaseRadius);
        energyCage_->SetSubdivision(kCageSubdivisions);
        energyCage_->Initialize(kUnlitLightingMode);
    }
}

void RestraintTrapScript::OnUpdate() {
    float speedMul = (state_ == TrapState::Active) ? kActivePulseMultiplier : kOne;
    visualPulseTimer_ += kPulseSpeed * speedMul;
    if (visualPulseTimer_ >= kPulseCycleMax) {
        visualPulseTimer_ -= kPulseCycleMax;
    }
    cageRotationAngle_ += kCageRotationSpeed * speedMul;
    floatingBobTimer_ += kFloatingRingBobSpeed * speedMul;

    auto* gamePhase = GamePhaseControllerScript::GetInstance();
    if (!gamePhase || !owner_) return;

    if (gamePhase->IsLevelUpChoosing()) {
        return;
    }
    if (gamePhase->GetCurrentPhase() != GamePhaseControllerScript::Phase::Play) {
        return;
    }
    if (gamePhase->GetCurrentArea() != targetArea_) {
        return;
    }

    if (state_ == TrapState::Disarmed) {
        if (disarmFadeAlpha_ > kZero) {
            disarmFadeAlpha_ = (std::max)(kZero, disarmFadeAlpha_ - kDisarmFadeOutSpeed);
        }
        return;
    }

    if (state_ == TrapState::Active) {
        if (disarmFadeAlpha_ > kZero) {
            disarmFadeAlpha_ = (std::max)(kZero, disarmFadeAlpha_ - kDisarmFadeOutSpeed);
        }

        if (auto* spawner = ResolveRushSpawner()) {
            spawner->UpdateRushWave(cachedPlayer_);
        }

        activeTimerFrames_--;
        if (activeTimerFrames_ <= 0 || !gamePhase->IsRestrained()) {
            state_ = TrapState::Disarmed;
        }
        return;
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
    if (!cachedPlayer_) return;

    Vector3 trapPos = owner_->GetPosition();
    Vector3 playerPos = cachedPlayer_->GetPosition();
    float dx = playerPos.x - trapPos.x;
    float dz = playerPos.z - trapPos.z;
    float distSq = dx * dx + dz * dz;
    float radiusSq = trapRadius_ * trapRadius_;

    if (distSq <= radiusSq) {
        state_ = TrapState::Active;
        float effectiveDurationSec = GetEffectiveRestraintDurationSec();
        restraintDurationSec_ = effectiveDurationSec;
        activeTimerFrames_ = static_cast<int>(effectiveDurationSec * kTargetFps);

        bool rushActive = IsTriggerRushOnActivate();
        gamePhase->TriggerRestraint(effectiveDurationSec, rushActive);

        if (auto* spawner = ResolveRushSpawner()) {
            spawner->BeginRush(cachedPlayer_);
        }
    }
}

void RestraintTrapScript::Draw() {
    if (!owner_) return;

    auto* gamePhase = GamePhaseControllerScript::GetInstance();
    int activeArea = gamePhase ? gamePhase->GetCurrentArea() : 0;
    if (targetArea_ != activeArea) {
        return;
    }

    bool isPlayPhase = gamePhase && (gamePhase->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
    if (isPlayPhase && state_ != TrapState::Armed && disarmFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    EnsureVisuals();
    UpdateAndDrawVisuals(isPlayPhase);
}

void RestraintTrapScript::UpdateAndDrawVisuals(bool isPlayPhase) {
    Vector3 pos = owner_->GetPosition();
    bool isTriggered = (state_ != TrapState::Armed);
    bool useActiveTheme = (isPlayPhase && isTriggered);
    float fadeMul = (isPlayPhase && isTriggered) ? disarmFadeAlpha_ : kFullVisibleAlpha;

    Vector4 discColor = useActiveTheme ? kActiveDiscColor : kArmedDiscColor;
    Vector4 ringColor = useActiveTheme ? kActiveRingColor : kArmedRingColor;
    Vector4 pulseColor = useActiveTheme ? kActivePulseColor : kArmedPulseColor;
    Vector4 cageColor = useActiveTheme ? kActiveCageColor : kArmedCageColor;
    Vector4 lockRingColor = useActiveTheme ? kActiveLockRingColor : kArmedLockRingColor;

    discColor.w *= fadeMul;
    ringColor.w *= fadeMul;
    pulseColor.w *= fadeMul;
    cageColor.w *= fadeMul;
    lockRingColor.w *= fadeMul;

    // DrawRoute 中の2Dミニマップ／3D上空IFFタグ ホバー連動強調
    bool isHoveredOnHud = false;
    if (!isPlayPhase) {
        if (auto* drawHud = DrawRouteHudScript::GetInstance()) {
            isHoveredOnHud = (drawHud->GetHoveredTrap() == this);
        }
    }
    const float hoverPulse = isHoveredOnHud
        ? (kHalf + kHalf * std::sin(floatingBobTimer_ * kHoverPulseFrequency))
        : kZero;
    const float hoverRingScale = isHoveredOnHud ? (kOne + kHoverRingPulseScaleAmp * hoverPulse) : kOne;

    if (isHoveredOnHud) {
        discColor = BlendTrapTowardWhite(discColor, kHoverWhiteBlendDisc, kHoverAlphaBoost);
        ringColor = BlendTrapTowardWhite(ringColor, kHoverWhiteBlendRing, kHoverAlphaBoost);
        pulseColor = BlendTrapTowardWhite(pulseColor, kHoverWhiteBlendRing, kHoverAlphaBoost);
        cageColor = BlendTrapTowardWhite(cageColor, kHoverWhiteBlendCage, kHoverCageAlphaBoost);
        lockRingColor = BlendTrapTowardWhite(lockRingColor, kHoverWhiteBlendRing, kHoverAlphaBoost);
    }

    float bobWave = std::sin(floatingBobTimer_);

    if (groundDisc_) {
        groundDisc_->SetPosition({ pos.x, kTrapDiscElevation, pos.z });
        groundDisc_->SetRotate({ kHalfPi, kZero, kZero });
        groundDisc_->SetScale({ trapRadius_, trapRadius_, kOne });
        groundDisc_->SetColor(discColor);
        groundDisc_->Update();
        groundDisc_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }

    if (outerRing_) {
        outerRing_->SetPosition({ pos.x, kTrapRingElevation, pos.z });
        outerRing_->SetRotate({ kHalfPi, kZero, kZero });
        outerRing_->SetScale({ trapRadius_ * hoverRingScale, trapRadius_ * hoverRingScale, kOne });
        outerRing_->SetColor(ringColor);
        outerRing_->Update();
        outerRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }

    if (innerPulseRing_) {
        float pulseScale = trapRadius_ * (kPulseCycleMax - visualPulseTimer_);
        if (pulseScale > kMinVisibleScale) {
            innerPulseRing_->SetPosition({ pos.x, kTrapPulseRingElevation, pos.z });
            innerPulseRing_->SetRotate({ kHalfPi, kZero, kZero });
            innerPulseRing_->SetScale({ pulseScale * hoverRingScale, pulseScale * hoverRingScale, kOne });
            Vector4 dynamicPulseColor = pulseColor;
            dynamicPulseColor.w *= (kPulseCycleMax - visualPulseTimer_);
            innerPulseRing_->SetColor(dynamicPulseColor);
            innerPulseRing_->Update();
            innerPulseRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
        }
    }

    if (floatingLockRing_) {
        float lockBaseY = useActiveTheme ? kFloatingRingActiveBaseY : kFloatingRingPreviewBaseY;
        if (isHoveredOnHud) {
            lockBaseY += kHoverLockRingLiftY;
        }
        float lockY = lockBaseY + bobWave * kFloatingRingBobAmpY;
        floatingLockRing_->SetPosition({ pos.x, lockY, pos.z });
        floatingLockRing_->SetRotate({ kHalfPi, kZero, kZero });
        floatingLockRing_->SetScale({ trapRadius_ * hoverRingScale, trapRadius_ * hoverRingScale, kOne });
        floatingLockRing_->SetColor(lockRingColor);
        floatingLockRing_->Update();
        floatingLockRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }

    if (energyCage_ && (!isPlayPhase || (isTriggered && disarmFadeAlpha_ > kMinVisibleAlpha))) {
        float cageHeight = useActiveTheme
            ? (kCageActiveHeight + bobWave * kCagePreviewBobAmp)
            : (kCagePreviewHeight + bobWave * kCagePreviewBobAmp);
        if (isHoveredOnHud) {
            cageHeight *= kHoverCageHeightMul;
        }
        energyCage_->SetPosition({ pos.x, cageHeight * kCageHalfRatio + kTrapDiscElevation, pos.z });
        energyCage_->SetScale({ trapRadius_, cageHeight, trapRadius_ });
        energyCage_->SetRotate({ kZero, cageRotationAngle_, kZero });
        energyCage_->SetColor(cageColor);
        energyCage_->Update();
        energyCage_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
}

void RestraintTrapScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.88f, 0.25f, 1.0f, 1.0f };
    ImGui::TextColored(kHeaderColor, "【拘束停止円トラップ (Restraint Circle)】");
    ImGui::Separator();

    const char* stateLabel = (state_ == TrapState::Armed) ? "待機中 (Armed)" :
                             (state_ == TrapState::Active) ? "拘束発動中 (Active)" : "解除済み (Disarmed)";
    ImGui::Text("状態: %s", stateLabel);
    ImGui::SliderFloat("有効半径 (m)", &trapRadius_, kMinTrapRadius, kMaxTrapRadius, "%.1f m");
    ImGui::SliderInt("対象エリア (0-3)", &targetArea_, kMinAreaIndex, kMaxAreaIndex);

    if (IsTriggerRushOnActivate()) {
        ImGui::Checkbox("敵数から拘束時間を自動算出 (敵1体につき秒数指定)", &autoCalcDurationByEnemyCount_);
        if (autoCalcDurationByEnemyCount_) {
            if (ImGui::SliderFloat(
                    "敵1体あたりの拘束時間 (秒)",
                    &durationPerEnemySec_, kMinDurationPerEnemySec, kMaxDurationPerEnemySec, "%.1f 秒/体")) {
                SetDurationPerEnemySec(durationPerEnemySec_);
            }
            restraintDurationSec_ = GetEffectiveRestraintDurationSec();
            ImGui::Text("合計拘束時間: %.1f 秒 (%d体 × %.1f秒)", restraintDurationSec_, GetRushEnemyCount(), durationPerEnemySec_);
        } else {
            ImGui::SliderFloat("拘束時間 (秒)", &restraintDurationSec_, kMinRestraintDurationSec, kMaxRestraintDurationSec, "%.1f 秒");
        }
    } else {
        ImGui::SliderFloat("拘束時間 (秒)", &restraintDurationSec_, kMinRestraintDurationSec, kMaxRestraintDurationSec, "%.1f 秒");
    }

    if (ImGui::Button("トラップ状態をリセット")) {
        ResetTrap();
    }
#endif
}
