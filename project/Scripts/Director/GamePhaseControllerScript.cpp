#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/DrawRouteCameraScript.h"
#include "Scripts/Director/DrawRouteHudScript.h"
#include "Scripts/Director/CountdownDirectorScript.h"
#include "Scripts/Director/CombatHudScript.h"
#include "Scripts/Director/UpgradeHudScript.h"
#include "Scripts/Director/AreaClearCinematicScript.h"
#include "Scripts/Route/RouteManagerScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerGhostVacuumScript.h"
#include "Scripts/Player/PlayerHealthScript.h"
#include "Scripts/Player/PlayerUpgradeScript.h"
#include "Scripts/Player/PlayerGunViewModelScript.h"
#include "Scripts/Player/BulletScript.h"
#include "Scripts/Player/ReticleControllerScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemyAIScript.h"
#include "Scripts/Enemy/BombProjectileScript.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/SceneTransitionManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <vector>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(GamePhaseControllerScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kOne = 1.0f;
    constexpr float kDefaultPlayerPosX = 0.0f;
    constexpr float kDefaultPlayerPosY = 0.0f;
    constexpr Vector3 kDefaultPlayerForward = { 0.0f, 0.0f, 1.0f };
    constexpr const char* kPlayerObjectName = "Player";
}

GamePhaseControllerScript::GamePhaseControllerScript()
    : ScriptComponent("GamePhaseControllerScript") {
}

GamePhaseControllerScript::~GamePhaseControllerScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
}

void GamePhaseControllerScript::Awake() {
    sInstance_ = this;
    currentPhase_ = Phase::DrawRoute;
    currentArea_ = 0;
    currentDistance_ = kZero;
    isSceneChanging_ = false;
    drawPhaseFadeAlpha_ = kZero;
    buildingBlindAlpha_ = kZero;
    buildingDamageTimer_ = 0;
    ClearRestraint();
}

void GamePhaseControllerScript::Start() {
    ResolveReferences();
    TransitionToDraw();
}

void GamePhaseControllerScript::ResolveReferences() {
    auto resolveIfNull = [](auto*& target, auto* candidate) {
        if (!target && candidate) {
            target = candidate;
        }
    };

    if (owner_) {
        resolveIfNull(routeMgr_, owner_->GetComponent<RouteManagerScript>());
        resolveIfNull(spawnMgr_, owner_->GetComponent<EnemySpawnManagerScript>());
        resolveIfNull(drawRouteCam_, owner_->GetComponent<DrawRouteCameraScript>());
        resolveIfNull(drawRouteHud_, owner_->GetComponent<DrawRouteHudScript>());
        resolveIfNull(countdownDirector_, owner_->GetComponent<CountdownDirectorScript>());
        resolveIfNull(combatHud_, owner_->GetComponent<CombatHudScript>());
        resolveIfNull(upgradeHud_, owner_->GetComponent<UpgradeHudScript>());
        resolveIfNull(areaClearCinematic_, owner_->GetComponent<AreaClearCinematicScript>());
    }
    resolveIfNull(drawRouteCam_, DrawRouteCameraScript::GetInstance());
    resolveIfNull(drawRouteHud_, DrawRouteHudScript::GetInstance());
    resolveIfNull(countdownDirector_, CountdownDirectorScript::GetInstance());
    resolveIfNull(combatHud_, CombatHudScript::GetInstance());
    resolveIfNull(upgradeHud_, UpgradeHudScript::GetInstance());
    resolveIfNull(areaClearCinematic_, AreaClearCinematicScript::GetInstance());

    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene && scene->GetDirector()) {
        auto* director = scene->GetDirector();
        resolveIfNull(routeMgr_, director->GetScript<RouteManagerScript>());
        resolveIfNull(spawnMgr_, director->GetScript<EnemySpawnManagerScript>());
        resolveIfNull(drawRouteCam_, director->GetScript<DrawRouteCameraScript>());
        resolveIfNull(drawRouteHud_, director->GetScript<DrawRouteHudScript>());
        resolveIfNull(countdownDirector_, director->GetScript<CountdownDirectorScript>());
        resolveIfNull(combatHud_, director->GetScript<CombatHudScript>());
        resolveIfNull(upgradeHud_, director->GetScript<UpgradeHudScript>());
        resolveIfNull(areaClearCinematic_, director->GetScript<AreaClearCinematicScript>());
    }
    const bool needsPlayerRefs = !playerScript_ || !playerGhostVacuumScript_ ||
                                 !playerHealthScript_ || !playerUpgradeScript_ || !playerGunViewModelScript_;
    if (scene && needsPlayerRefs) {
        for (const auto& obj : scene->GetGameObjects()) {
            if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                resolveIfNull(playerScript_, obj->GetComponent<PlayerControllerScript>());
                resolveIfNull(playerGhostVacuumScript_, obj->GetComponent<PlayerGhostVacuumScript>());
                resolveIfNull(playerHealthScript_, obj->GetComponent<PlayerHealthScript>());
                resolveIfNull(playerUpgradeScript_, obj->GetComponent<PlayerUpgradeScript>());
                resolveIfNull(playerGunViewModelScript_, obj->GetComponent<PlayerGunViewModelScript>());
                break;
            }
        }
    }
}

void GamePhaseControllerScript::OnUpdate() {
    ResolveReferences();

    // シーン遷移中はゲームプレイ更新を停止
    if (isSceneChanging_) {
        return;
    }

    // ゲームオーバー判定（自機死亡時：溶解演出の完了を待ってからシーン遷移）
    if (playerHealthScript_ && playerHealthScript_->IsDead()) {
        if (playerScript_) {
            playerScript_->SetAutoMoving(false);
        }

        if (playerHealthScript_->IsDeathAnimationFinished()) {
            isSceneChanging_ = true;
            SceneManager::GetInstance()->ChangeScene(kGameOverSceneName);
            return;
        }
        return;
    }

    // フェーズごとの処理
    if (currentPhase_ == Phase::DrawRoute) {
        UpdateDrawRoutePhase();
    } else if (currentPhase_ == Phase::Countdown) {
        UpdateCountdownPhase();
    } else if (currentPhase_ == Phase::Play) {
        UpdatePlayPhase();
    }
}

void GamePhaseControllerScript::UpdateDrawRoutePhase() {
    // 新エリア開始時の黒フェードイン（暗転から明転）
    if (drawPhaseFadeAlpha_ > kZero) {
        drawPhaseFadeAlpha_ = (std::max)(kZero, drawPhaseFadeAlpha_ - kBlackFadeSpeed * kFadeInSpeedMul);
    }

    if (drawRouteHud_) {
        if (drawRouteHud_->UpdateInput(routeMgr_, drawRouteCam_)) {
            TransitionToCountdown();
        }
    } else if (drawRouteCam_) {
        drawRouteCam_->UpdateCamera(false, false);
    }
}

void GamePhaseControllerScript::UpdateCountdownPhase() {
    if (countdownDirector_) {
        if (countdownDirector_->UpdateCountdown()) {
            TransitionToPlay();
        }
    } else {
        TransitionToPlay();
    }
}

void GamePhaseControllerScript::UpdatePlayPhase() {
    // エリアクリア4幕シネマティック演出中の更新を AreaClearCinematicScript へ委譲
    if (areaClearCinematic_ && areaClearCinematic_->IsClearing()) {
        if (areaClearCinematic_->UpdateCinematic()) {
            HandleAreaClear();
        }
        return;
    }

    // 3択アップグレード選択中は戦闘進行を完全一時停止
    if (upgradeHud_ && upgradeHud_->IsChoosing()) {
        upgradeHud_->UpdateLevelUpChoice();
        return;
    }

    // 保留中のレベルアップがある場合は即座に3択アップグレード選択画面を開く
    if (playerUpgradeScript_ && playerUpgradeScript_->HasPendingLevelUp() && upgradeHud_) {
        upgradeHud_->OpenLevelUpChoice();
        return;
    }

    // 拘束停止円トラップ発動中は自機の自動前進を強制停止（FPS視点旋回・射撃・リロードは自由）
    if (isRestrained_) {
        restraintPulseTimer_ += kRestraintPulseSpeed;
        restraintTimerFrames_--;
        if (restraintTimerFrames_ <= 0) {
            ClearRestraint();
        }
    } else {
        float moveSpeed = playerScript_ ? playerScript_->GetEffectiveMoveSpeed() : playerMoveSpeed_;
        currentDistance_ += moveSpeed;
    }

    if (!routeMgr_ || !playerScript_) {
        return;
    }

    // 自機位置と向きをルートから更新 (足元を地面Y=0に接地)
    Vector3 playerPos = routeMgr_->GetPositionAtDistance(currentDistance_);
    Vector3 playerDir = routeMgr_->GetTangentAtDistance(currentDistance_);
    playerPos.y += kPlayerGroundYOffset;

    if (auto* playerGo = playerScript_->GetOwner()) {
        playerGo->SetPosition(playerPos);
    }
    playerScript_->SetDirection(playerDir);

    // 建物突入判定（視界悪化スモーク＆継続スリップダメージ）
    bool inBuilding = MapRendererScript::IsInsideBuilding(playerPos);
    if (inBuilding) {
        buildingBlindAlpha_ = (std::min)(kBuildingBlindMaxAlpha, buildingBlindAlpha_ + kBuildingBlindFadeInSpeed);
        ScriptComponent::ShakeCamera(kBuildingCollisionShakeIntensity, kBuildingCollisionShakeDuration);

        buildingDamageTimer_++;
        if (buildingDamageTimer_ >= kBuildingDamageInterval) {
            buildingDamageTimer_ = 0;
            if (playerHealthScript_) {
                playerHealthScript_->TakeDamage(kBuildingDamageAmount);
            }
        }
    } else {
        buildingBlindAlpha_ = (std::max)(kZero, buildingBlindAlpha_ - kBuildingBlindFadeOutSpeed);
        buildingDamageTimer_ = 0;
    }

    // エリアゴール到達判定（4幕シネマティック演出を AreaClearCinematicScript へ委譲開始）
    if (currentDistance_ >= routeMgr_->GetTotalDistance()) {
        ClearAllEnemies();
        SetReticleVisible(false);

        if (areaClearCinematic_) {
            areaClearCinematic_->StartCinematic(
                playerScript_, playerPos, playerDir, currentArea_, kMaxAreas, playerMoveSpeed_);
        } else {
            HandleAreaClear();
        }
    }
}

void GamePhaseControllerScript::HandleAreaClear() {
    if (isSceneChanging_) {
        return;
    }

    ClearAllEnemies();

    // 最終エリア走破判定 (currentArea_ は 0-indexed)
    if (currentArea_ + 1 >= kMaxAreas) {
        isSceneChanging_ = true;
        currentArea_ = kMaxAreas - 1;
        if (routeMgr_) {
            currentDistance_ = routeMgr_->GetTotalDistance();
        }
        if (playerScript_) {
            playerScript_->SetAutoMoving(false);
        }
        SceneManager::GetInstance()->ChangeScene(kClearSceneName);
        return;
    }

    // 次のエリアへ移行
    currentArea_++;
    if (routeMgr_) {
        routeMgr_->SetupArea(currentArea_);
    }
    if (spawnMgr_ && routeMgr_) {
        spawnMgr_->ResetSpawns(routeMgr_->GetCurrentAreaStartZ());
        spawnMgr_->SetCurrentArea(currentArea_);
    }
    currentDistance_ = kZero;
    TransitionToDraw();
}

void GamePhaseControllerScript::TriggerRestraint(float durationSeconds, bool isRushActive) {
    if (durationSeconds <= kZero) return;
    isRestrained_ = true;
    isRestraintRushActive_ = isRushActive;
    restraintDurationFrames_ = (std::max)(1, static_cast<int>(durationSeconds * kRestraintTargetFps));
    restraintTimerFrames_ = restraintDurationFrames_;
    restraintPulseTimer_ = kZero;

    ScriptComponent::ShakeCamera(kRestraintLockShakeIntensity, kRestraintLockShakeDuration);
}

void GamePhaseControllerScript::ClearRestraint() {
    isRestrained_ = false;
    isRestraintRushActive_ = false;
    restraintTimerFrames_ = 0;
    restraintDurationFrames_ = 0;
    restraintPulseTimer_ = kZero;
}

float GamePhaseControllerScript::GetRestraintRemainingSeconds() const {
    if (!isRestrained_ || restraintTimerFrames_ <= 0) {
        return kZero;
    }
    return static_cast<float>(restraintTimerFrames_) / kRestraintTargetFps;
}

float GamePhaseControllerScript::GetRestraintRemainingRatio() const {
    if (!isRestrained_ || restraintDurationFrames_ <= 0) {
        return kZero;
    }
    return std::clamp(static_cast<float>(restraintTimerFrames_) / static_cast<float>(restraintDurationFrames_), kZero, kOne);
}

bool GamePhaseControllerScript::IsLevelUpChoosing() const {
    if (upgradeHud_) {
        return upgradeHud_->IsChoosing();
    }
    if (auto* inst = UpgradeHudScript::GetInstance()) {
        return inst->IsChoosing();
    }
    return false;
}

void GamePhaseControllerScript::TransitionToDraw() {
    ResolveReferences();
    currentPhase_ = Phase::DrawRoute;
    buildingBlindAlpha_ = kZero;
    buildingDamageTimer_ = 0;

    if (upgradeHud_) {
        upgradeHud_->Reset();
    }

    ClearRestraint();
    RestraintTrapScript::ResetAllTraps();

    ClearAllEnemies();
    SetReticleVisible(false);

    if (playerScript_) {
        playerScript_->SetAutoMoving(false);
        if (auto* playerGo = playerScript_->GetOwner()) {
            playerGo->SetVisible(true);
            float startZ = routeMgr_ ? routeMgr_->GetCurrentAreaStartZ() : kZero;
            playerGo->SetPosition({ kDefaultPlayerPosX, kDefaultPlayerPosY + kPlayerGroundYOffset, startZ });
        }
        playerScript_->SetDirection(kDefaultPlayerForward);
    }

    if (drawRouteCam_) {
        drawRouteCam_->ResetForArea(routeMgr_);
    }
    if (areaClearCinematic_) {
        areaClearCinematic_->Reset();
    }
    if (countdownDirector_) {
        countdownDirector_->Reset();
    }
    if (combatHud_) {
        combatHud_->ResetForDraw();
    }
    drawPhaseFadeAlpha_ = SceneTransitionManager::GetInstance()->IsTransitioning() ? kZero : kOne;
}

void GamePhaseControllerScript::TransitionToCountdown() {
    ResolveReferences();
    currentPhase_ = Phase::Countdown;
    ClearRestraint();
    RestraintTrapScript::ResetAllTraps();

    if (combatHud_) {
        combatHud_->ResetWhiteFlash();
    }
    if (countdownDirector_) {
        countdownDirector_->StartCountdown();
    }

    SetReticleVisible(false);

    if (routeMgr_) {
        routeMgr_->FinalizeRoute();
    }

    if (playerScript_) {
        playerScript_->SetAutoMoving(false);
        if (routeMgr_) {
            Vector3 startPos = routeMgr_->GetPositionAtDistance(kZero);
            startPos.y += kPlayerGroundYOffset;
            Vector3 startDir = routeMgr_->GetTangentAtDistance(kZero);
            if (auto* go = playerScript_->GetOwner()) {
                go->SetPosition(startPos);
            }
            playerScript_->SetDirection(startDir);
        }
    }
}

void GamePhaseControllerScript::TransitionToPlay() {
    ResolveReferences();
    currentPhase_ = Phase::Play;
    currentDistance_ = kZero;

    if (combatHud_) {
        combatHud_->ResetForPlay();
    }
    if (countdownDirector_) {
        countdownDirector_->PlayEngineBoostSe();
    }

    SetReticleVisible(true);

    if (spawnMgr_ && routeMgr_) {
        spawnMgr_->ResetSpawns(routeMgr_->GetCurrentAreaStartZ());
    }
    if (routeMgr_) {
        routeMgr_->FinalizeRoute();
    }

    if (playerScript_) {
        playerScript_->SetAutoMoving(true);
        if (routeMgr_) {
            Vector3 startPos = routeMgr_->GetPositionAtDistance(kZero);
            startPos.y += kPlayerGroundYOffset;
            Vector3 startDir = routeMgr_->GetTangentAtDistance(kZero);
            if (auto* go = playerScript_->GetOwner()) {
                go->SetPosition(startPos);
            }
            playerScript_->SetDirection(startDir);
        }
    }
}

void GamePhaseControllerScript::Draw() {
    // 全ビル群・床・敵などの不透明3D描画完了後に、半透明の銃口吸引ボルテックス＆マズル硝煙を描画する
    if (currentPhase_ == Phase::Play && !IsLevelUpChoosing()) {
        if (playerGhostVacuumScript_) {
            playerGhostVacuumScript_->DrawVacuumVortex3D();
        }
        if (playerGunViewModelScript_) {
            playerGunViewModelScript_->DrawMuzzleSmoke3D();
        }
    }
}

void GamePhaseControllerScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.8f, 0.2f, 1.0f };
    constexpr ImVec4 kGoalReadyColor = { 0.2f, 1.0f, 0.3f, 1.0f };
    constexpr float kResetBtnWidth = 140.0f;
    constexpr float kResetBtnHeight = 24.0f;
    constexpr float kMoveSpeedDragStep = 0.005f;

    ImGui::TextColored(kHeaderColor, "【ゲーム進行フェーズ管理者】");
    ImGui::Separator();

    const char* phaseName = "走行戦闘 (Play)";
    if (currentPhase_ == Phase::DrawRoute) {
        phaseName = "ルート描画 (DrawRoute)";
    } else if (currentPhase_ == Phase::Countdown) {
        phaseName = "カウントダウン (Countdown)";
    }

    ImGui::Text("現在エリア: エリア %d / %d", currentArea_ + 1, kMaxAreas);
    ImGui::Text("進行フェーズ: %s", phaseName);
    ImGui::Text("現在走行距離: %.2f m", currentDistance_);
    ImGui::Spacing();

    if (playerScript_) {
        playerMoveSpeed_ = playerScript_->GetMoveSpeed();
    }
    if (ImGui::DragFloat(
            "ルート走行速度##PlayerMoveSpeed",
            &playerMoveSpeed_,
            kMoveSpeedDragStep,
            kMinPlayerMoveSpeed,
            kMaxPlayerMoveSpeed,
            "%.3f")) {
        if (playerScript_) {
            playerScript_->SetMoveSpeed(playerMoveSpeed_);
        }
    }
    if (ImGui::Button("速度リセット (0.15)##ResetSpeed", ImVec2(kResetBtnWidth, kResetBtnHeight))) {
        playerMoveSpeed_ = kDefaultPlayerMoveSpeed;
        if (playerScript_) {
            playerScript_->SetMoveSpeed(kDefaultPlayerMoveSpeed);
        }
    }
    ImGui::Separator();

    if (currentPhase_ == Phase::DrawRoute) {
        if (routeMgr_ && routeMgr_->HasReachedGoal()) {
            ImGui::TextColored(kGoalReadyColor, "ゴール到達！GOボタンで走行開始できます。");
            if (ImGui::Button("走行開始 (Start Play)##StartPlayBtn")) {
                TransitionToPlay();
            }
        } else {
            ImGui::TextDisabled("画面上をドラッグしてスタートからゴールまで線を引いてください。");
        }
    } else {
        if (ImGui::Button("ルート描画に戻る##BackToDrawBtn")) {
            TransitionToDraw();
        }
    }
#endif
}

void GamePhaseControllerScript::ClearAllEnemies() {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    BombProjectileScript::ClearAllBombs();

    std::vector<GameObject*> toDestroy;
    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj) continue;
        if (obj->GetComponent<EnemyAIScript>() || obj->GetComponent<BulletScript>()) {
            obj->SetVisible(false);
            toDestroy.push_back(obj.get());
        }
    }

    for (auto* obj : toDestroy) {
        scene->DestroyGameObject(obj);
    }
}

void GamePhaseControllerScript::SetReticleVisible(bool visible) {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    for (const auto& obj : scene->GetGameObjects()) {
        if (!obj) continue;
        if (obj->GetName() == kReticleObjectName || obj->GetComponent<ReticleControllerScript>()) {
            obj->SetVisible(visible);
        }
    }
}
