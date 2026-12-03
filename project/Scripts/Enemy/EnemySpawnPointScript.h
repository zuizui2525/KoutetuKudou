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
    /// 自機の3D座標がスポーン円の感知範囲（またはトリガーライン）に達しているか判定し、
    /// 条件を満たしていれば SpawnEnemies() を実行します。
    /// </summary>
    bool CheckAndTrigger(const Vector3& playerPos, int currentArea);

    /// <summary>
    /// 自機のZ座標のみを用いてトリガーライン到達を判定し、条件を満たしていれば SpawnEnemies() を実行します。
    /// </summary>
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

    /// <summary>
    /// 生成対象となる敵プレハブ名を取得します。
    /// </summary>
    const std::string& GetPrefabName() const { return prefabName_; }

    /// <summary>
    /// 生成対象となる敵プレハブ名を設定します。
    /// </summary>
    void SetPrefabName(const std::string& name) { prefabName_ = name; }

    /// <summary>
    /// Zライン方式トリガー時の発動Z座標を取得します。
    /// </summary>
    float GetTriggerZ() const { return triggerZ_; }

    /// <summary>
    /// Zライン方式トリガー時の発動Z座標を設定します。
    /// </summary>
    void SetTriggerZ(float z) { triggerZ_ = z; }

    /// <summary>
    /// このスポーン地点から一度に出現する敵の体数を取得します。
    /// </summary>
    int GetCount() const { return count_; }

    /// <summary>
    /// このスポーン地点から一度に出現する敵の体数を設定します。
    /// </summary>
    void SetCount(int count) { count_ = count; }

    /// <summary>
    /// 複数体同時出現時の周囲ばらつき半径（m）を取得します。
    /// </summary>
    float GetSpreadRadius() const { return spreadRadius_; }

    /// <summary>
    /// 複数体同時出現時の周囲ばらつき半径（m）を設定します。
    /// </summary>
    void SetSpreadRadius(float radius) { spreadRadius_ = radius; }

    /// <summary>
    /// 円形トリガーの感知半径（m）を取得します。
    /// </summary>
    float GetSpawnRadius() const { return spawnRadius_; }

    /// <summary>
    /// 円形トリガーの感知半径（m）を設定します。
    /// </summary>
    void SetSpawnRadius(float radius) { spawnRadius_ = radius; }

    /// <summary>
    /// このスポーン地点が所属する対象エリア番号（0〜3）を取得します。
    /// </summary>
    int GetTargetArea() const { return targetArea_; }

    /// <summary>
    /// このスポーン地点が所属する対象エリア番号（0〜3）を設定します。
    /// </summary>
    void SetTargetArea(int area) { targetArea_ = area; }

    /// <summary>
    /// すでに敵を出現済み（トリガー発火済み）であるかを取得します。
    /// </summary>
    bool HasTriggered() const { return hasTriggered_; }

    /// <summary>
    /// ボス敵スポーン地点であるかを取得します。
    /// </summary>
    bool IsBoss() const { return isBoss_; }

    /// <summary>
    /// ボス敵属性を設定し、プレハブ名と対象エリアを同期します。
    /// </summary>
    void SetBoss(bool boss);

    /// <summary>
    /// 3Dハザードゾーン可視化が有効であるかを取得します。
    /// </summary>
    bool IsShowHazardZone() const;

    /// <summary>
    /// 3Dハザードゾーン可視化の有効/無効を設定します。
    /// </summary>
    void SetShowHazardZone(bool show);

    /// <summary>
    /// 円形範囲侵入によるトリガー判定を使用しているかを取得します。
    /// </summary>
    bool IsUseCircleRadiusTrigger() const { return useCircleRadiusTrigger_; }

    /// <summary>
    /// 円形範囲侵入トリガーを使用するか（false の場合はZライン判定）を設定します。
    /// </summary>
    void SetUseCircleRadiusTrigger(bool use) { useCircleRadiusTrigger_ = use; }

    /// <summary>
    /// 円形トリガー判定に加算する余裕マージン半径（m）を取得します。
    /// </summary>
    float GetTriggerMarginRadius() const { return triggerMarginRadius_; }

    /// <summary>
    /// 円形トリガー判定に加算する余裕マージン半径（m）を設定します。
    /// </summary>
    void SetTriggerMarginRadius(float margin) { triggerMarginRadius_ = margin; }

    /// <summary>
    /// 生成する敵の移動アーキタイプ種別ID（MapGimmickData.h 定義）を取得します。
    /// </summary>
    int GetEnemyType() const { return enemyType_; }

    /// <summary>
    /// 生成する敵の移動アーキタイプ種別IDを設定し、対応プレハブ名へ同期します。
    /// </summary>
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
    static constexpr int kMinSpawnCount = ::kMinSpawnEnemyCount;
    static constexpr int kMaxSpawnCount = ::kMaxSpawnEnemyCount;
    static constexpr int kFewCountThreshold = 1;
    static constexpr int kMediumCountThreshold = 3;
    static constexpr int kBossAreaIndex = 3;
    static constexpr int kMinAreaIndex = 0;
    static constexpr int kMaxAreaIndex = 3;

    static constexpr float kMinSpawnRadius = ::kMinSpawnRadius;
    static constexpr float kMaxSpawnRadius = ::kMaxSpawnRadius;
    static constexpr float kDefaultSpawnRadius = ::kDefaultSpawnRadius;
    static constexpr float kMinSpreadRadius = ::kMinSpawnSpreadRadius;
    static constexpr float kDefaultSpreadRadius = ::kDefaultSpawnSpreadRadius;
    static constexpr float kDefaultTriggerDistanceAhead = ::kDefaultSpawnTriggerAhead;
    static constexpr float kDefaultTriggerMarginRadius = ::kDefaultSpawnTriggerMargin;
    static constexpr float kSpreadRadiusMaxRatio = 0.75f;

    static inline const std::string kDefaultEnemyPrefab = kDefaultSpawnPrefabName;
    static inline const std::string kBossEnemyPrefab = kBossSpawnPrefabName;

    std::string prefabName_ = kDefaultEnemyPrefab;
    float triggerZ_ = 0.0f;
    int count_ = kDefaultSpawnEnemyCount;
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
