#include "Scripts/Enemy/EnemySpawnZoneVisualScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Component/Components/TextRenderer2DComponent.h"
#include "Engine/Graphics/Objects/3d/FlatRing/FlatRingObject.h"
#include "Engine/Graphics/Objects/3d/Cylinder/CylinderObject.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(EnemySpawnZoneVisualScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr int kUnlitLightingMode = 0;

    constexpr float kDiscInnerRadiusRatio = 0.0f;
    constexpr float kRingInnerRadiusRatio = 0.88f;
    constexpr float kRingZBias = 0.005f;
    constexpr float kRotationSpeed = 0.015f;
    constexpr float kUnitBaseRadius = 1.0f;
    constexpr float kUnitBaseHeight = 1.0f;
    constexpr float kDefaultTextFontSize = 20.0f;
    constexpr float kTextOutlineWidth = 2.5f;
    constexpr Vector4 kTextOutlineColor = { 0.0f, 0.0f, 0.0f, 0.95f };

    constexpr float kWaveInnerRadiusRatio = 0.88f;
    constexpr float kRisingInnerRadiusRatio = 0.90f;
    constexpr float kWaveZBias = 0.015f;
    constexpr float kEnemyWaveBaseSpeed = 0.014f;
    constexpr float kEnemyWaveCountSpeedBoost = 0.003f;
    constexpr float kEnemyBossWaveSpeedBonus = 0.008f;
    constexpr float kEnemyWaveStartScaleRatio = 0.15f;
    constexpr float kEnemyRisingBaseHeight = 2.0f;
    constexpr float kEnemyRisingCountHeightStep = 0.45f;
    constexpr float kEnemyBossRisingHeight = 4.5f;
    constexpr float kEnemyRisingStartScale = 0.72f;
    constexpr float kEnemyRisingEndScale = 1.05f;
    constexpr float kWaveAlphaPeak = 0.78f;
    constexpr float kRisingAlphaPeak = 0.72f;
    constexpr float kHalfCycleOffset = 0.5f;
    constexpr float kCylinderSoftAlphaRatio = 0.45f;
    constexpr float kCylinderSoftHeightCountRatio = 0.6f;
    constexpr float kDiscAlphaMultiplier = 0.65f;

    const std::string kAlphaPsoKey = "Object3D_Alpha";
    const std::string kWhiteTexKey = "white";
}

EnemySpawnZoneVisualScript::EnemySpawnZoneVisualScript()
    : ScriptComponent("EnemySpawnZoneVisualScript") {
}

EnemySpawnZoneVisualScript::~EnemySpawnZoneVisualScript() {
    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }
    groundDisc_.reset();
    groundRing_.reset();
    expandWaveRing_.reset();
    risingAuraRing_.reset();
    warningCylinder_.reset();
}

void EnemySpawnZoneVisualScript::Awake() {
    triggerFadeAlpha_ = kFullVisibleAlpha;
    visualRotationAngle_ = kZero;
    waveAnimPhase_ = kZero;
    EnsureVisuals();
}

void EnemySpawnZoneVisualScript::Start() {
    ResolveReferences();
    EnsureVisuals();
}

void EnemySpawnZoneVisualScript::ResolveReferences() {
    if (!spawnPoint_ && owner_) {
        spawnPoint_ = owner_->GetComponent<EnemySpawnPointScript>();
    }
}

void EnemySpawnZoneVisualScript::OnUpdate() {
    ResolveReferences();

    visualRotationAngle_ += kRotationSpeed;

    int count = spawnPoint_ ? spawnPoint_->GetCount() : 1;
    bool isBoss = spawnPoint_ ? spawnPoint_->IsBoss() : false;
    bool hasTriggered = spawnPoint_ ? spawnPoint_->HasTriggered() : false;

    float waveSpeed = kEnemyWaveBaseSpeed + static_cast<float>(count) * kEnemyWaveCountSpeedBoost;
    if (isBoss) {
        waveSpeed += kEnemyBossWaveSpeedBonus;
    }
    waveAnimPhase_ += waveSpeed;
    if (waveAnimPhase_ >= kWaveCycleMax) {
        waveAnimPhase_ -= kWaveCycleMax;
    }

    if (hasTriggered && triggerFadeAlpha_ > kZero) {
        triggerFadeAlpha_ = (std::max)(kZero, triggerFadeAlpha_ - kTriggerFadeOutSpeed);
    }
}

void EnemySpawnZoneVisualScript::EnsureVisuals() {
    constexpr float kHalfPi = std::numbers::pi_v<float> * kHalf;

    if (!groundDisc_) {
        groundDisc_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kDiscInnerRadiusRatio);
        groundDisc_->SetAutoRegisterHierarchy(false);
        groundDisc_->Initialize(kUnlitLightingMode);
        groundDisc_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!groundRing_) {
        groundRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kRingInnerRadiusRatio);
        groundRing_->SetAutoRegisterHierarchy(false);
        groundRing_->Initialize(kUnlitLightingMode);
        groundRing_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!expandWaveRing_) {
        expandWaveRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kWaveInnerRadiusRatio);
        expandWaveRing_->SetAutoRegisterHierarchy(false);
        expandWaveRing_->Initialize(kUnlitLightingMode);
        expandWaveRing_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!risingAuraRing_) {
        risingAuraRing_ = std::make_unique<FlatRingObject>(kRingDivideCount, kUnitBaseRadius, kUnitBaseRadius * kRisingInnerRadiusRatio);
        risingAuraRing_->SetAutoRegisterHierarchy(false);
        risingAuraRing_->Initialize(kUnlitLightingMode);
        risingAuraRing_->SetRotate({ kHalfPi, kZero, kZero });
    }

    if (!warningCylinder_) {
        warningCylinder_ = std::make_unique<CylinderObject>();
        warningCylinder_->SetAutoRegisterHierarchy(false);
        warningCylinder_->SetRadius(kUnitBaseRadius);
        warningCylinder_->SetHeight(kUnitBaseHeight);
        warningCylinder_->SetSubdivision(kCylinderSubdivisions);
        warningCylinder_->Initialize(kUnlitLightingMode);
    }

    if (owner_ && !text2D_) {
        text2D_ = owner_->GetComponent<TextRenderer2DComponent>();
        if (!text2D_) {
            text2D_ = owner_->AddComponent<TextRenderer2DComponent>();
        }
        if (text2D_) {
            text2D_->SetFontSize(kDefaultTextFontSize);
            text2D_->SetOutlineEnabled(true);
            text2D_->SetOutlineColor(kTextOutlineColor);
            text2D_->SetOutlineWidth(kTextOutlineWidth);
            text2D_->SetScreenSpace(true);
        }
    }
}

void EnemySpawnZoneVisualScript::UpdateVisuals(bool isGamePlay) {
    if (!owner_ || !spawnPoint_) return;
    EnsureVisuals();

    Vector3 ownerPos = owner_->GetPosition();
    constexpr float kHalfPi = std::numbers::pi_v<float> * kHalf;

    float effectiveRadius = spawnPoint_->GetEffectiveRadius();
    auto theme = spawnPoint_->GetVisualColorTheme();
    bool isBoss = spawnPoint_->IsBoss();
    int count = spawnPoint_->GetCount();
    bool hasTriggered = spawnPoint_->HasTriggered();
    float fadeMul = (isGamePlay && hasTriggered) ? triggerFadeAlpha_ : kFullVisibleAlpha;

    // 1. 地面塗りつぶし円盤
    if (groundDisc_) {
        groundDisc_->SetPosition({ ownerPos.x, kGroundRingElevation, ownerPos.z });
        groundDisc_->SetScale({ effectiveRadius, effectiveRadius, kOne });
        groundDisc_->SetRotate({ kHalfPi, kZero, kZero });

        Vector4 discColor = isGamePlay ? theme.discPlay : theme.discEditor;
        discColor.w *= kDiscAlphaMultiplier * fadeMul;
        groundDisc_->SetColor(discColor);
        groundDisc_->Update();
    }

    // 2. 地面外周リング
    if (groundRing_) {
        groundRing_->SetPosition({ ownerPos.x, kGroundRingElevation + kRingZBias, ownerPos.z });
        groundRing_->SetScale({ effectiveRadius, effectiveRadius, kOne });
        groundRing_->SetRotate({ kHalfPi, kZero, kZero });

        Vector4 ringColor = isGamePlay ? theme.ringPlay : theme.ringEditor;
        ringColor.w *= fadeMul;
        groundRing_->SetColor(ringColor);
        groundRing_->Update();
    }

    // 3. 外向き拡散ソナーリング
    if (expandWaveRing_) {
        float waveScale = effectiveRadius * (kEnemyWaveStartScaleRatio + (kOne - kEnemyWaveStartScaleRatio) * waveAnimPhase_);
        float waveAlpha = (kOne - waveAnimPhase_) * kWaveAlphaPeak * fadeMul;
        Vector4 waveColor = { theme.ringEditor.x, theme.ringEditor.y, theme.ringEditor.z, waveAlpha };

        expandWaveRing_->SetPosition({ ownerPos.x, kGroundRingElevation + kWaveZBias, ownerPos.z });
        expandWaveRing_->SetScale({ waveScale, waveScale, kOne });
        expandWaveRing_->SetRotate({ kHalfPi, kZero, kZero });
        expandWaveRing_->SetColor(waveColor);
        expandWaveRing_->Update();
    }

    // 4. 湧き上がり浮上リング
    if (risingAuraRing_) {
        float risePhase = std::fmod(waveAnimPhase_ + kHalfCycleOffset, kWaveCycleMax);
        float maxRiseHeight = isBoss
            ? kEnemyBossRisingHeight
            : (kEnemyRisingBaseHeight + static_cast<float>(count) * kEnemyRisingCountHeightStep);
        float riseY = kGroundRingElevation + risePhase * maxRiseHeight;
        float riseScale = effectiveRadius * (kEnemyRisingStartScale + (kEnemyRisingEndScale - kEnemyRisingStartScale) * risePhase);
        float riseAlpha = std::sin(risePhase * std::numbers::pi_v<float>) * kRisingAlphaPeak * fadeMul;
        Vector4 riseColor = { theme.textColor.x, theme.textColor.y, theme.textColor.z, riseAlpha };

        risingAuraRing_->SetPosition({ ownerPos.x, riseY, ownerPos.z });
        risingAuraRing_->SetScale({ riseScale, riseScale, kOne });
        risingAuraRing_->SetRotate({ kHalfPi, kZero, kZero });
        risingAuraRing_->SetColor(riseColor);
        risingAuraRing_->Update();
    }

    // 5. 半透明オーラ円柱（DrawRoute / 待機時のみ）
    if (!isGamePlay && warningCylinder_) {
        float softHeight = isBoss
            ? kEnemyBossRisingHeight
            : (kEnemyRisingBaseHeight + static_cast<float>(count) * kEnemyRisingCountHeightStep * kCylinderSoftHeightCountRatio);
        float halfHeight = softHeight * kHalf;
        Vector4 cylColor = theme.cylinderEditor;
        cylColor.w *= kCylinderSoftAlphaRatio;

        warningCylinder_->SetPosition({ ownerPos.x, ownerPos.y + halfHeight + kGroundRingElevation, ownerPos.z });
        warningCylinder_->SetScale({ effectiveRadius, softHeight, effectiveRadius });
        warningCylinder_->SetRotate({ kZero, visualRotationAngle_, kZero });
        warningCylinder_->SetColor(cylColor);
        warningCylinder_->Update();
    }
}

void EnemySpawnZoneVisualScript::DrawVisuals(bool isGamePlay) {
    if (!showHazardZone_ || !spawnPoint_) return;

    if (isGamePlay && spawnPoint_->HasTriggered() && triggerFadeAlpha_ <= kMinVisibleAlpha) {
        return;
    }

    if (groundDisc_) {
        groundDisc_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (groundRing_) {
        groundRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (expandWaveRing_) {
        expandWaveRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (risingAuraRing_) {
        risingAuraRing_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
    if (!isGamePlay && warningCylinder_) {
        warningCylinder_->Draw(kWhiteTexKey, "", kAlphaPsoKey);
    }
}

void EnemySpawnZoneVisualScript::UpdateText2D() {
    if (!text2D_) return;
    // 3Dマップ上では文字表示を撤廃し、色・形・アニメーションで直感識別する設計へ統一
    text2D_->SetActive(false);
}

void EnemySpawnZoneVisualScript::Draw() {
    ResolveReferences();
    if (!spawnPoint_) return;

    auto* gamePhase = GamePhaseControllerScript::GetInstance();
    int activeArea = gamePhase ? gamePhase->GetCurrentArea() : 0;
    if (spawnPoint_->GetTargetArea() != activeArea) {
        if (text2D_) {
            text2D_->SetActive(false);
        }
        return;
    }

    bool isGamePlay = false;
    if (gamePhase) {
        isGamePlay = (gamePhase->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
    } else if (owner_) {
        auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
        if (scene && scene->GetDirector()) {
            if (auto* phaseCtrl = scene->GetDirector()->GetScript<GamePhaseControllerScript>()) {
                isGamePlay = (phaseCtrl->GetCurrentPhase() == GamePhaseControllerScript::Phase::Play);
            }
        }
    }

    UpdateVisuals(isGamePlay);
    DrawVisuals(isGamePlay);
    UpdateText2D();
}

void EnemySpawnZoneVisualScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.3f, 0.9f, 1.0f, 1.0f };
    constexpr float kMinCylinderH = 1.0f;
    constexpr float kMaxCylinderH = 15.0f;
    constexpr float kCylinderDragStep = 0.1f;

    ImGui::TextColored(kHeaderColor, "【スポーンゾーン3D可視化設定】");
    ImGui::Separator();
    ImGui::Checkbox("ゾーン可視化を表示##SpawnZoneShowHazard", &showHazardZone_);
    if (showHazardZone_) {
        ImGui::DragFloat("シリンダー高さ##SpawnZoneCylHeight", &cylinderHeight_, kCylinderDragStep, kMinCylinderH, kMaxCylinderH, "%.1f m");
        ImGui::TextDisabled("※エディタ中: 鮮明シリンダー＋波紋リングで強調\n※プレイ中: 薄い半透明リングのみで邪魔しない");
    }
#endif
}
