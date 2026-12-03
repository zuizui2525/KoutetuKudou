#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapGimmickData.h"
#include <cstdint>

class GameObject;

/// <summary>
/// 拘束停止円トラップ（RestraintTrapScript）発動時の360度包囲エネミーラッシュ連続湧き、
/// 建物回避＆射線確保スポーン座標探索、および転送出現エフェクトを担当するスクリプト
/// </summary>
class RestraintRushSpawnerScript : public ScriptComponent {
public:
    static constexpr int kDefaultRushEnemyCount = kDefaultTrapRushCount;
    static constexpr int kMinRushEnemyCount = kMinTrapRushCount;
    static constexpr int kMaxRushEnemyCount = kMaxTrapRushCount;

    RestraintRushSpawnerScript();
    ~RestraintRushSpawnerScript() override = default;

    void Awake() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// ラッシュ進行カウンタおよび基準方位角を初期状態へリセットします。
    /// </summary>
    void ResetRush();

    /// <summary>
    /// 拘束トラップ発動時に呼び出し、プレイヤーの進行方位を基準に1体目のラッシュ敵を即座に出現させます。
    /// </summary>
    void BeginRush(GameObject* playerObj);

    /// <summary>
    /// 拘束発動中の毎フレームに呼び出し、指定間隔で残りの包囲ラッシュ敵を順次出現させます。
    /// </summary>
    void UpdateRushWave(GameObject* playerObj);

    /// <summary>
    /// 拘束発動時の連動エネミーラッシュが有効であるかを取得します。
    /// </summary>
    bool IsRushEnabled() const { return triggerRushOnActivate_; }

    /// <summary>
    /// 拘束発動時の連動エネミーラッシュの有効/無効を設定します。
    /// </summary>
    void SetRushEnabled(bool enable) { triggerRushOnActivate_ = enable; }

    /// <summary>
    /// 拘束連動ラッシュで出現する敵の総体数を取得します。
    /// </summary>
    int GetRushEnemyCount() const { return rushEnemyCount_; }

    /// <summary>
    /// 拘束連動ラッシュで出現する敵の総体数を設定します（最小〜最大範囲へクランプ）。
    /// </summary>
    void SetRushEnemyCount(int count);

    /// <summary>
    /// 現在の拘束中にすでに生成済みのラッシュ敵体数を取得します。
    /// </summary>
    int GetRushSpawnedCount() const { return rushSpawnedCount_; }

private:
    /// <summary>
    /// 指定ウェーブ番号のラッシュ敵を1体、死角・前方の安全な道路座標へ出現させます。
    /// </summary>
    void SpawnSingleRushEnemy(int waveIndex, GameObject* playerObj);

    /// <summary>
    /// 建物に埋まらず自機から射線が通る安全な360度包囲スポーン座標を探索します。
    /// </summary>
    bool FindSafeRushSpawnPosition(
        const Vector3& playerPos,
        float desiredAngleRad,
        Vector3& outPos,
        float& outAngleRad) const;

private:
    static constexpr int kRushSpawnIntervalFrames = 33;
    static constexpr int kRushEnemyHp = 10;
    static constexpr float kRushSpawnDistanceFar = 12.0f;
    static constexpr float kRushSpawnDistanceNear = 8.5f;
    static constexpr float kRushEnemyGroundY = 0.68f;
    static constexpr float kRushBuildingSafeMargin = 1.6f;
    static constexpr float kRushLosCheckRadius = 0.4f;
    static constexpr int kRushLosSampleSteps = 6;
    static constexpr uint32_t kRushSpawnSparkCount = 35;

    bool triggerRushOnActivate_ = true;
    int rushEnemyCount_ = kDefaultRushEnemyCount;
    int rushSpawnedCount_ = 0;
    int rushSpawnCooldown_ = 0;
    float rushBaseForwardYaw_ = 0.0f;
};
