#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapGimmickData.h"
#include <string>
#include <vector>

class EnemySpawnPointScript;
class GameObject;

/// <summary>
/// シーン上に配置された敵スポーン地点（EnemySpawnPointScript）の一括統括と
/// 走行中の出現判定を実行するランタイム管理スクリプト。
/// （エディタ上のステージギミック配置・編集は Map Studio が担当）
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
    /// 現在進行中のエリア番号（0〜3）を設定します。
    /// </summary>
    void SetCurrentArea(int areaIndex) { currentArea_ = areaIndex; }

    /// <summary>
    /// 現在進行中のエリア番号（0〜3）を取得します。
    /// </summary>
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
    /// 全スポーン地点のハザードゾーン可視化を一括で有効/無効化します。
    /// </summary>
    void SetAllHazardZonesVisible(bool visible);

    /// <summary>
    /// 全スポーン地点のハザードゾーン一括可視化が有効であるかを取得します。
    /// </summary>
    bool IsAllHazardZonesVisible() const { return showAllHazardZones_; }

private:
    void CheckSpawnPoints(const Vector3& playerPos);
    void CheckPeriodicFallback(const Vector3& playerPos);

private:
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
