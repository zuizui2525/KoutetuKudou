#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapGimmickData.h"
#include <string>
#include <vector>

class GameObject;

/// <summary>
/// 個々の敵スポーン地点の出現設定・トリガー侵入判定・敵プレハブ生成を管理するスクリプト。
/// （3Dハザードゾーン可視化は同一オブジェクト上の EnemySpawnZoneVisualScript が担当）
/// </summary>
class EnemySpawnPointScript : public ScriptComponent {
public:
    /// <summary>
    /// 敵種類に応じたビジュアルカラーセット（3Dゾーン＆2Dミニマップ共用）
    /// </summary>
    struct HazardZoneColorTheme {
        Vector4 ringEditor;     // エディタ時地面外周リング色
        Vector4 cylinderEditor; // エディタ時立体警戒円柱色
        Vector4 discEditor;     // エディタ時地面塗りつぶし円盤色
        Vector4 ringPlay;       // ゲーム中地面外周リング色
        Vector4 discPlay;       // ゲーム中地面塗りつぶし円盤色
        Vector4 textColor;      // 頭上・強調ラベル色
    };

    EnemySpawnPointScript();
    ~EnemySpawnPointScript() override = default;

    void Awake() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 自機の座標がスポーン円の感知範囲（またはトリガーライン）に達しているか判定し、
    /// 条件を満たしていれば SpawnEnemies() を実行します。
    /// </summary>
    bool CheckAndTrigger(const Vector3& playerPos, int currentArea);
    bool CheckAndTrigger(float playerPosZ, int currentArea);

    /// <summary>
    /// 可視化および衝突判定で使用する有効半径 (m) を取得します。
    /// </summary>
    float GetEffectiveRadius() const { return spawnRadius_; }

    /// <summary>
    /// 指定されたプレハブを自身の座標周囲に指定数（count_）生成します。
    /// </summary>
    std::vector<GameObject*> SpawnEnemies();

    /// <summary>
    /// エリア切り替え時やリスタート時に、出現済みフラグおよび可視化フェードをリセットします。
    /// </summary>
    void ResetTrigger();

    // ゲッター / セッター
    const std::string& GetPrefabName() const { return prefabName_; }
    void SetPrefabName(const std::string& name) { prefabName_ = name; }

    float GetTriggerZ() const { return triggerZ_; }
    void SetTriggerZ(float z) { triggerZ_ = z; }

    int GetCount() const { return count_; }
    void SetCount(int count) { count_ = count; }

    float GetSpreadRadius() const { return spreadRadius_; }
    void SetSpreadRadius(float radius) { spreadRadius_ = radius; }

    float GetSpawnRadius() const { return spawnRadius_; }
    void SetSpawnRadius(float radius) { spawnRadius_ = radius; }

    int GetTargetArea() const { return targetArea_; }
    void SetTargetArea(int area) { targetArea_ = area; }

    bool HasTriggered() const { return hasTriggered_; }

    bool IsBoss() const { return isBoss_; }
    void SetBoss(bool boss);

    bool IsShowHazardZone() const;
    void SetShowHazardZone(bool show);

    bool IsUseCircleRadiusTrigger() const { return useCircleRadiusTrigger_; }
    void SetUseCircleRadiusTrigger(bool use) { useCircleRadiusTrigger_ = use; }

    float GetTriggerMarginRadius() const { return triggerMarginRadius_; }
    void SetTriggerMarginRadius(float margin) { triggerMarginRadius_ = margin; }

    int GetEnemyType() const { return enemyType_; }
    void SetEnemyType(int type);

    /// <summary>
    /// 現在の敵数とボス設定に応じた定性的テキスト（少・普・多、または [★BOSS]）を取得します。
    /// </summary>
    std::string GetSpawnCountLevelText() const;

    /// <summary>
    /// 現在のプレハブ名・ボス属性に応じたカラーテーマを取得します。
    /// </summary>
    HazardZoneColorTheme GetVisualColorTheme() const;

private:
    static constexpr int kMinSpawnCount = 1;
    static constexpr int kMaxSpawnCount = 5;
    static constexpr int kFewCountThreshold = 1;
    static constexpr int kMediumCountThreshold = 3;
    static constexpr int kBossAreaIndex = 3;
    static constexpr int kMinAreaIndex = 0;
    static constexpr int kMaxAreaIndex = 3;

    static constexpr float kMinSpawnRadius = 1.0f;
    static constexpr float kMaxSpawnRadius = 30.0f;
    static constexpr float kDefaultSpawnRadius = 4.0f;
    static constexpr float kMinSpreadRadius = 0.0f;
    static constexpr float kDefaultSpreadRadius = 3.0f;
    static constexpr float kDefaultTriggerDistanceAhead = 25.0f;
    static constexpr float kDefaultTriggerMarginRadius = 0.5f;
    static constexpr float kSpreadRadiusMaxRatio = 0.75f;

    static inline const std::string kDefaultEnemyPrefab = "Enemy";
    static inline const std::string kBossEnemyPrefab = "BossEnemy";

    std::string prefabName_ = kDefaultEnemyPrefab;
    float triggerZ_ = 0.0f;
    int count_ = 1;
    float spawnRadius_ = kDefaultSpawnRadius;
    float spreadRadius_ = kDefaultSpreadRadius;
    int targetArea_ = 0;
    bool isBoss_ = false;
    bool hasTriggered_ = false;
    bool autoSyncTriggerZWithPosition_ = true;
    bool useCircleRadiusTrigger_ = true;
    float triggerMarginRadius_ = kDefaultTriggerMarginRadius;
    int enemyType_ = kEnemyArchetypeParallelChaser;
};
