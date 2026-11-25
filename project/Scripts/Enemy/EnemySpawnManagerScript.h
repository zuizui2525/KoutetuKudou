#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapGimmickData.h"
#include <string>
#include <vector>

class EnemySpawnPointScript;
class GameObject;

/// <summary>
/// シーン上に配置された敵スポーン地点（EnemySpawnPointScript）および拘束トラップの一括統括、
/// 走行中の出現判定、ステージプリセット生成、およびプレビュー敵管理を実行するランタイム管理スクリプト。
/// （エディタ配置パレットUIおよびカメラフォーカスは StageGimmickEditorScript が担当）
/// </summary>
class EnemySpawnManagerScript : public ScriptComponent {
public:
    EnemySpawnManagerScript();
    ~EnemySpawnManagerScript() override = default;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// エリア切り替え時やリセット時に、シーン上の全スポーンポイントの出現フラグをリセットします。
    /// </summary>
    void ResetSpawns(float startZ = 0.0f);

    /// <summary>
    /// 現在進行中のエリア番号（0〜3）を設定・取得します。
    /// </summary>
    void SetCurrentArea(int areaIndex) { currentArea_ = areaIndex; }
    int GetCurrentArea() const { return currentArea_; }

    /// <summary>
    /// シーン上に存在するすべての EnemySpawnPointScript を探索して内部リストを更新します。
    /// </summary>
    void RefreshSpawnPoints();

    /// <summary>
    /// キャッシュされているスポーンポイント一覧を取得します。
    /// </summary>
    const std::vector<EnemySpawnPointScript*>& GetCachedSpawnPoints() const { return cachedSpawnPoints_; }

    /// <summary>
    /// 指定エリア・座標に新しい敵スポーン地点 GameObject を生成し、シーンへ登録します。
    /// </summary>
    GameObject* CreateSpawnPoint(const Vector3& spawnPos, int areaIndex, bool isBoss = false);

    /// <summary>
    /// 指定エリア・座標に新しい拘束停止円トラップ GameObject（RestraintTrapScript ＋ RestraintRushSpawnerScript）を生成し、シーンへ登録します。
    /// </summary>
    GameObject* CreateRestraintTrap(
        const Vector3& spawnPos,
        int areaIndex,
        float trapRadius = kDefaultTrapRadius,
        bool enableRush = true,
        int rushEnemyCount = kDefaultTrapRushCount,
        const std::string& customName = "");

    /// <summary>
    /// シーン上の配置済みスポーン地点に基づいて、テスト用の敵を一括生成します。
    /// </summary>
    void PreviewAllSpawns();

    /// <summary>
    /// テスト生成された敵プレビューオブジェクトを一括消去します。
    /// </summary>
    void ClearPreviewEnemies();

    /// <summary>
    /// ステージ1（全4エリア: Area 0〜3）用の仮敵配置および拘束トラッププリセットを一括構築します。
    /// </summary>
    void SetupStage1Preset();

    /// <summary>
    /// 全スポーン地点のハザードゾーン可視化を一括で有効/無効化します。
    /// </summary>
    void SetAllHazardZonesVisible(bool visible);
    bool IsAllHazardZonesVisible() const { return showAllHazardZones_; }

private:
    void CheckSpawnPoints(const Vector3& playerPos);
    void CheckPeriodicFallback(const Vector3& playerPos);

private:
    static constexpr int kAreaCount = 4;
    static constexpr float kDefaultSpawnIntervalZ = 30.0f;
    static constexpr float kSpawnOffsetBack = -10.0f;
    static constexpr float kSpawnOffsetSide = 10.0f;

    float spawnIntervalZ_ = kDefaultSpawnIntervalZ;
    float lastSpawnZ_ = 0.0f;
    int currentArea_ = 0;
    bool enableSpawning_ = true;
    bool enablePeriodicFallback_ = false;
    bool showAllHazardZones_ = true;

    std::vector<EnemySpawnPointScript*> cachedSpawnPoints_;
};
