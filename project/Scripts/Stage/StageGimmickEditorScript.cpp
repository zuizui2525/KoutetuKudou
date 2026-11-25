#include "Scripts/Stage/StageGimmickEditorScript.h"
#include "Scripts/Stage/MapGimmickData.h"
#include "Scripts/Stage/MapRendererScript.h"
#include "Scripts/Stage/RestraintTrapScript.h"
#include "Scripts/Enemy/EnemySpawnManagerScript.h"
#include "Scripts/Enemy/EnemySpawnPointScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Base/BaseResource.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cstdio>
#ifdef _USEIMGUI
#include <imgui.h>
#include "Engine/Debug/DebugEditor.h"
#include "Engine/Debug/SceneHierarchy.h"
#endif

REGISTER_SCRIPT(StageGimmickEditorScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr const char* kFallbackAreaMapPrefix = "resources/Maps/Stage1_Area";
    constexpr const char* kFallbackAreaMapExtension = ".json";

#ifdef _USEIMGUI
    constexpr const char* kPaletteWindowId = "【ステージギミックエディター】配置パレット###StageGimmickPalette";
    constexpr float kFullWidthButton = -1.0f;
    constexpr size_t kFilterLabelBufSize = 64;

    constexpr ImVec4 kHeaderColor = { 0.80f, 0.45f, 1.00f, 1.00f };
    constexpr ImVec4 kReopenBtnColor = { 0.20f, 0.70f, 0.30f, 1.00f };
    constexpr ImVec4 kPresetBtnColor = { 0.20f, 0.55f, 0.78f, 1.00f };
    constexpr ImVec4 kMapStudioBtnColor = { 0.16f, 0.56f, 0.52f, 1.00f };
    constexpr ImVec4 kEnemyBtnColor = { 0.78f, 0.42f, 0.14f, 1.00f };
    constexpr ImVec4 kBossBtnColor = { 0.62f, 0.20f, 0.78f, 1.00f };
    constexpr ImVec4 kTrapBtnColor = { 0.55f, 0.22f, 0.72f, 1.00f };
    constexpr ImVec4 kRushTrapBtnColor = { 0.78f, 0.18f, 0.45f, 1.00f };
    constexpr ImVec4 kDeleteBtnColor = { 0.70f, 0.20f, 0.22f, 1.00f };

    constexpr ImVec4 kEnemyBadgeColor = { 1.00f, 0.65f, 0.25f, 1.00f };
    constexpr ImVec4 kBossBadgeColor = { 0.95f, 0.35f, 1.00f, 1.00f };
    constexpr ImVec4 kTrapBadgeColor = { 0.80f, 0.45f, 1.00f, 1.00f };
    constexpr ImVec4 kRushBadgeColor = { 1.00f, 0.35f, 0.58f, 1.00f };
    constexpr ImVec4 kRushActiveTextColor = { 1.00f, 0.50f, 0.65f, 1.00f };
#endif
}

StageGimmickEditorScript::StageGimmickEditorScript()
    : ScriptComponent("StageGimmickEditorScript") {
}

void StageGimmickEditorScript::Start() {
    ResolveReferences();
}

void StageGimmickEditorScript::ResolveReferences() {
    if (!spawnMgr_ && owner_) {
        spawnMgr_ = owner_->GetComponent<EnemySpawnManagerScript>();
    }
    if (!spawnMgr_) {
        auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
        if (scene && scene->GetDirector()) {
            spawnMgr_ = scene->GetDirector()->GetScript<EnemySpawnManagerScript>();
        }
    }
}

void StageGimmickEditorScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    ResolveReferences();

    ImGui::TextColored(kHeaderColor, "【ステージギミックエディター配置パレット制御】");
    ImGui::Separator();

    if (!isEditorWindowOpen_) {
        ImGui::PushStyleColor(ImGuiCol_Button, kReopenBtnColor);
        if (ImGui::Button("★ ステージギミックパレットを再表示する (Show Palette)##ReopenGimmickPaletteBtn",
            ImVec2(kFullWidthButton, kReopenButtonHeight))) {
            isEditorWindowOpen_ = true;
        }
        ImGui::PopStyleColor();
        ImGui::TextDisabled("※右上の[×]で閉じた後も、このボタンでいつでも復活できます。");
    } else {
        if (ImGui::Button("パレットを前面にフォーカス (Focus Palette)##FocusGimmickPaletteBtn")) {
            ImGui::SetWindowFocus(kPaletteWindowId);
        }
        ImGui::SameLine();
        if (ImGui::Button("パレットを閉じる##CloseGimmickPaletteBtn")) {
            isEditorWindowOpen_ = false;
        }
        ImGui::TextDisabled("※敵・ボス・拘束トラップの配置は「【ステージギミックエディター】配置パレット」で行えます。");
    }
#endif
}

void StageGimmickEditorScript::OnGUI() {
#ifdef _USEIMGUI
    if (!isEditorWindowOpen_) return;
    ResolveReferences();
    if (!spawnMgr_) return;

    ImGui::SetNextWindowSize(ImVec2(kDefaultPaletteWidth, kDefaultPaletteHeight), ImGuiCond_FirstUseEver);
    if (ImGui::Begin(kPaletteWindowId, &isEditorWindowOpen_)) {
        DrawPaletteUI();
    }
    ImGui::End();
#endif
}

void StageGimmickEditorScript::DrawPaletteUI() {
#ifdef _USEIMGUI
    if (!spawnMgr_) return;

    ImGui::TextColored(kHeaderColor, "◆ ステージギミック配置パレット (SceneView / MapStudio連携)");
    ImGui::TextDisabled("※[Focus]でSceneViewカメラをギミック位置へ移動し、Inspectorで詳細編集できます");
    ImGui::Separator();

    DrawToolbar();

    ImGui::Spacing();
    static constexpr const char* kAreaTabLabels[kAreaCount] = {
        "Area 1",
        "Area 2",
        "Area 3",
        "Area 4 [Boss]"
    };

    if (ImGui::BeginTabBar("StageGimmickAreaTabs")) {
        for (int areaIdx = 0; areaIdx < kAreaCount; ++areaIdx) {
            if (ImGui::BeginTabItem(kAreaTabLabels[areaIdx])) {
                selectedEditorAreaTab_ = areaIdx;
                DrawAreaTab(areaIdx);
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
#endif
}

void StageGimmickEditorScript::DrawToolbar() {
#ifdef _USEIMGUI
    const int targetArea = (std::clamp)(selectedEditorAreaTab_, kMinAreaIndex, kAreaCount - 1);
    const float defaultZ = static_cast<float>(targetArea) * kAreaSpanZ + kDefaultAreaOffsetZ;

    // 1行目: 各種ステージギミック生成ボタン
    ImGui::PushStyleColor(ImGuiCol_Button, kEnemyBtnColor);
    if (ImGui::Button("＋ 通常敵##AddEnemySpawnBtn")) {
        const Vector3 spawnPos = { kZero, kZero, defaultZ };
        if (GameObject* go = spawnMgr_->CreateSpawnPoint(spawnPos, targetArea, false)) {
            FocusCameraOnObject(go);
        }
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kBossBtnColor);
    if (ImGui::Button("＋ ボス##AddBossSpawnBtn")) {
        const Vector3 bossPos = { kZero, kBossHeightOffset, kDefaultBossSpawnZ };
        if (GameObject* go = spawnMgr_->CreateSpawnPoint(bossPos, kBossAreaIndex, true)) {
            FocusCameraOnObject(go);
        }
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kTrapBtnColor);
    if (ImGui::Button("＋ 拘束トラップ##AddRestraintTrapBtn")) {
        const Vector3 trapPos = { kZero, kZero, defaultZ };
        if (GameObject* go = spawnMgr_->CreateRestraintTrap(
            trapPos, targetArea, kDefaultTrapRadius, false, kDefaultTrapRushCount)) {
            FocusCameraOnObject(go);
        }
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kRushTrapBtnColor);
    if (ImGui::Button("＋ ラッシュトラップ##AddRushTrapBtn")) {
        const Vector3 trapPos = { kZero, kZero, defaultZ };
        if (GameObject* go = spawnMgr_->CreateRestraintTrap(
            trapPos, targetArea, kDefaultTrapRadius, true, kDefaultTrapRushCount)) {
            FocusCameraOnObject(go);
        }
    }
    ImGui::PopStyleColor();

    // 2行目: テストプレビュー・仮配置・可視化トグル
    if (ImGui::Button("▶ プレビュー##PreviewBtn")) {
        spawnMgr_->PreviewAllSpawns();
    }
    ImGui::SameLine();
    if (ImGui::Button("■ 消去##ClearPreviewBtn")) {
        spawnMgr_->ClearPreviewEnemies();
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kPresetBtnColor);
    if (ImGui::Button("↻ 全マップJSONから再展開##ReloadAllMapJsonBtn")) {
        MapRendererScript::ReloadAllMapAssets();
        spawnMgr_->RefreshSpawnPoints();
    }
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("各エリアのマップJSONを再読込し、ビルとギミックを最新状態へ同期します");
    }

    bool showAllZones = spawnMgr_->IsAllHazardZonesVisible();
    if (ImGui::Checkbox("ゾーン・トリガー線を表示##ShowZonesToggle", &showAllZones)) {
        spawnMgr_->SetAllHazardZonesVisible(showAllZones);
    }
#endif
}

void StageGimmickEditorScript::DrawAreaTab(int areaIndex) {
#ifdef _USEIMGUI
    spawnMgr_->RefreshSpawnPoints();
    const auto& spawnPoints = spawnMgr_->GetCachedSpawnPoints();
    const auto& activeTraps = RestraintTrapScript::GetActiveTraps();

    int areaEnemyCount = 0;
    for (const auto* sp : spawnPoints) {
        if (sp && sp->GetTargetArea() == areaIndex && sp->GetOwner()) {
            ++areaEnemyCount;
        }
    }

    int areaTrapCount = 0;
    for (const auto* trap : activeTraps) {
        if (trap && trap->GetTargetArea() == areaIndex && trap->GetOwner()) {
            ++areaTrapCount;
        }
    }
    const int totalGimmickCount = areaEnemyCount + areaTrapCount;

    // MapStudio 連携ボタン
    const std::string areaMapPath = ResolveAreaMapAssetPath(areaIndex);
    ImGui::PushStyleColor(ImGuiCol_Button, kMapStudioBtnColor);
    if (ImGui::Button("Map Studio でこのエリアを編集##OpenMapStudioAreaBtn", ImVec2(kFullWidthButton, kZero))) {
        OpenAreaInMapStudio(areaIndex);
    }
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("対象マップJSON: %s", areaMapPath.c_str());
    }

    // ギミック種別フィルタ
    int filterValue = static_cast<int>(activeFilter_);
    char allLabel[kFilterLabelBufSize];
    char enemyLabel[kFilterLabelBufSize];
    char trapLabel[kFilterLabelBufSize];
    snprintf(allLabel, sizeof(allLabel), "すべて (%d)##FilterAll", totalGimmickCount);
    snprintf(enemyLabel, sizeof(enemyLabel), "敵スポーン (%d)##FilterEnemies", areaEnemyCount);
    snprintf(trapLabel, sizeof(trapLabel), "拘束トラップ (%d)##FilterTraps", areaTrapCount);

    ImGui::RadioButton(allLabel, &filterValue, static_cast<int>(GimmickFilter::All));
    ImGui::SameLine();
    ImGui::RadioButton(enemyLabel, &filterValue, static_cast<int>(GimmickFilter::EnemySpawns));
    ImGui::SameLine();
    ImGui::RadioButton(trapLabel, &filterValue, static_cast<int>(GimmickFilter::RestraintTraps));
    activeFilter_ = static_cast<GimmickFilter>(filterValue);

    GameObject* pendingDeleteObj = nullptr;
    int displayedCount = 0;

    ImGui::BeginChild("StageGimmickList", ImVec2(kZero, kGimmickListChildHeight), true);

    if (activeFilter_ == GimmickFilter::All || activeFilter_ == GimmickFilter::EnemySpawns) {
        for (auto* sp : spawnPoints) {
            if (!sp || sp->GetTargetArea() != areaIndex || !sp->GetOwner()) continue;
            ++displayedCount;
            DrawEnemySpawnRow(sp, displayedCount, pendingDeleteObj);
        }
    }

    if (activeFilter_ == GimmickFilter::All || activeFilter_ == GimmickFilter::RestraintTraps) {
        for (auto* trap : activeTraps) {
            if (!trap || trap->GetTargetArea() != areaIndex || !trap->GetOwner()) continue;
            ++displayedCount;
            DrawRestraintTrapRow(trap, displayedCount, pendingDeleteObj);
        }
    }

    if (displayedCount == 0) {
        ImGui::TextDisabled("表示対象のギミックがありません。\n上部の追加ボタンまたは Map Studio から配置してください。");
    }

    ImGui::EndChild();

    // イテレーション終了後に安全にオブジェクトを破棄
    if (pendingDeleteObj) {
        if (auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene())) {
            scene->DestroyGameObject(pendingDeleteObj);
            spawnMgr_->RefreshSpawnPoints();
        }
    }
#else
    (void)areaIndex;
#endif
}

void StageGimmickEditorScript::DrawEnemySpawnRow(
    EnemySpawnPointScript* spawnPoint,
    int displayIndex,
    GameObject*& pendingDeleteObj) {
#ifdef _USEIMGUI
    GameObject* go = spawnPoint->GetOwner();
    if (!go) return;

    ImGui::PushID(go);
    const Vector3 pos = go->GetPosition();

    if (spawnPoint->IsBoss()) {
        ImGui::TextColored(kBossBadgeColor, "[BOSS]");
    } else {
        ImGui::TextColored(kEnemyBadgeColor, "[ENEMY]");
    }
    ImGui::SameLine();
    ImGui::Text("[%02d] %s", displayIndex, go->GetName().c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("(X:%.1f, Y:%.1f, Z:%.1f)", pos.x, pos.y, pos.z);

    if (ImGui::SmallButton("Focus##FocusSp")) {
        FocusCameraOnObject(go);
    }

    ImGui::SameLine();
    if (spawnPoint->IsUseCircleRadiusTrigger()) {
        ImGui::Text("| 半径: %.1fm", spawnPoint->GetSpawnRadius());
    } else {
        ImGui::Text("| トリガーZ: %.1f", spawnPoint->GetTriggerZ());
    }

    ImGui::SameLine();
    ImGui::Text("| %s", spawnPoint->GetSpawnCountLevelText().c_str());

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
    if (ImGui::SmallButton("削除##DeleteSp")) {
        pendingDeleteObj = go;
    }
    ImGui::PopStyleColor();

    ImGui::PopID();
    ImGui::Separator();
#else
    (void)spawnPoint;
    (void)displayIndex;
    (void)pendingDeleteObj;
#endif
}

void StageGimmickEditorScript::DrawRestraintTrapRow(
    RestraintTrapScript* trap,
    int displayIndex,
    GameObject*& pendingDeleteObj) {
#ifdef _USEIMGUI
    GameObject* go = trap->GetOwner();
    if (!go) return;

    ImGui::PushID(go);
    const Vector3 pos = go->GetPosition();
    const bool isRush = trap->IsTriggerRushOnActivate();

    if (isRush) {
        ImGui::TextColored(kRushBadgeColor, "[RUSH]");
    } else {
        ImGui::TextColored(kTrapBadgeColor, "[TRAP]");
    }
    ImGui::SameLine();
    ImGui::Text("[%02d] %s", displayIndex, go->GetName().c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("(X:%.1f, Y:%.1f, Z:%.1f)", pos.x, pos.y, pos.z);

    if (ImGui::SmallButton("Focus##FocusTrap")) {
        FocusCameraOnObject(go);
    }

    ImGui::SameLine();
    ImGui::Text("| 半径: %.1fm", trap->GetTrapRadius());

    ImGui::SameLine();
    if (isRush) {
        ImGui::TextColored(kRushActiveTextColor, "| ラッシュ: ON(%d体)", trap->GetRushEnemyCount());
    } else {
        ImGui::TextDisabled("| ラッシュ: OFF");
    }

    ImGui::SameLine();
    ImGui::Text("| 拘束: %.1fs", trap->GetEffectiveRestraintDurationSec());

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kDeleteBtnColor);
    if (ImGui::SmallButton("削除##DeleteTrap")) {
        pendingDeleteObj = go;
    }
    ImGui::PopStyleColor();

    ImGui::PopID();
    ImGui::Separator();
#else
    (void)trap;
    (void)displayIndex;
    (void)pendingDeleteObj;
#endif
}

void StageGimmickEditorScript::FocusCameraOnObject(GameObject* targetObj) {
    if (!targetObj) return;

    const Vector3 targetPos = targetObj->GetPosition();

    if (auto* camMgr = CameraResource::GetCameraManager()) {
        BaseCamera* editorCam = camMgr->GetCamera(CameraManager::kEditorCameraName);
        if (!editorCam) {
            editorCam = camMgr->GetActiveCamera();
        }
        if (editorCam) {
            editorCam->SetTarget(targetPos);
            const Vector3 newCamPos = {
                targetPos.x,
                targetPos.y + kCameraFocusElevation,
                targetPos.z - kCameraFocusDistance
            };
            editorCam->SetPosition(newCamPos);
        }
    }

#ifdef _USEIMGUI
    SceneHierarchy::GetInstance()->SetSelected(targetObj);
#endif
}

std::string StageGimmickEditorScript::ResolveAreaMapAssetPath(int areaIndex) const {
    const int clampedArea = (std::clamp)(areaIndex, kMinAreaIndex, kAreaCount - 1);

    for (const auto* mapRenderer : MapRendererScript::GetAllInstances()) {
        if (!mapRenderer) continue;
        const GameObject* mapOwner = mapRenderer->GetOwner();
        if (!mapOwner) continue;

        const float posZ = mapOwner->GetPosition().z;
        const int ownerArea = (std::clamp)(static_cast<int>(posZ / kAreaSpanZ), kMinAreaIndex, kAreaCount - 1);
        if (ownerArea == clampedArea && !mapRenderer->GetMapAssetPath().empty()) {
            return mapRenderer->GetMapAssetPath();
        }
    }

    return std::string(kFallbackAreaMapPrefix) + std::to_string(clampedArea) + kFallbackAreaMapExtension;
}

void StageGimmickEditorScript::OpenAreaInMapStudio(int areaIndex) {
#ifdef _USEIMGUI
    if (auto* debugEditor = DebugEditor::GetInstance()) {
        debugEditor->OpenMapStudio(ResolveAreaMapAssetPath(areaIndex));
    }
#else
    (void)areaIndex;
#endif
}
