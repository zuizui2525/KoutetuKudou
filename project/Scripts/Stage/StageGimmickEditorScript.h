#pragma once
#include "Engine/Component/ScriptComponent.h"
#include <string>

class EnemySpawnManagerScript;
class EnemySpawnPointScript;
class RestraintTrapScript;
class GameObject;

/// <summary>
/// シーン上の全ステージギミック（通常敵・ボス・拘束停止円トラップ・拘束ラッシュ）の
/// 統合配置パレット（ImGui）、SceneViewカメラフォーカス、および MapStudio 連携を担当するエディタツールスクリプト
/// </summary>
class StageGimmickEditorScript : public ScriptComponent {
public:
    StageGimmickEditorScript();
    ~StageGimmickEditorScript() override = default;

    void Start() override;
    void OnInspectorGUI() override;
    void OnGUI() override;

    void SetEditorWindowOpen(bool open) { isEditorWindowOpen_ = open; }
    bool IsEditorWindowOpen() const { return isEditorWindowOpen_; }

private:
    enum class GimmickFilter {
        All = 0,
        EnemySpawns = 1,
        RestraintTraps = 2
    };

    void ResolveReferences();
    void DrawPaletteUI();
    void DrawToolbar();
    void DrawAreaTab(int areaIndex);
    void DrawEnemySpawnRow(EnemySpawnPointScript* spawnPoint, int displayIndex, GameObject*& pendingDeleteObj);
    void DrawRestraintTrapRow(RestraintTrapScript* trap, int displayIndex, GameObject*& pendingDeleteObj);
    void FocusCameraOnObject(GameObject* targetObj);
    std::string ResolveAreaMapAssetPath(int areaIndex) const;
    void OpenAreaInMapStudio(int areaIndex);

private:
    static constexpr int kMinAreaIndex = 0;
    static constexpr int kAreaCount = 4;
    static constexpr int kBossAreaIndex = 3;
    static constexpr float kAreaSpanZ = 120.0f;
    static constexpr float kDefaultAreaOffsetZ = 40.0f;
    static constexpr float kBossHeightOffset = 2.0f;
    static constexpr float kDefaultBossSpawnZ = 360.0f;
    static constexpr float kDefaultPaletteWidth = 480.0f;
    static constexpr float kDefaultPaletteHeight = 620.0f;
    static constexpr float kGimmickListChildHeight = 300.0f;
    static constexpr float kReopenButtonHeight = 32.0f;
    static constexpr float kCameraFocusElevation = 5.0f;
    static constexpr float kCameraFocusDistance = 14.0f;

    EnemySpawnManagerScript* spawnMgr_ = nullptr;
    bool isEditorWindowOpen_ = true;
    int selectedEditorAreaTab_ = 0;
    GimmickFilter activeFilter_ = GimmickFilter::All;
};
