#pragma once

#include "Engine/Math/MathStructs.h"
#include <string>

/// <summary>
/// マップアセット（JSON）に保存・読み込みされるステージギミック配置データの定義。
/// すべての座標はマップ中心を原点 (0, 0, 0) とするローカル座標系で表現されます。
/// </summary>

// ============================================================
// 敵スポーン地点ギミック定数
// ============================================================

inline constexpr const char* kDefaultSpawnPrefabName = "Enemy";
inline constexpr const char* kFastSpawnPrefabName = "FastEnemy";
inline constexpr const char* kShooterSpawnPrefabName = "Shooter";
inline constexpr const char* kHeavySpawnPrefabName = "HeavyEnemy";
inline constexpr const char* kBomberSpawnPrefabName = "BomberEnemy";
inline constexpr const char* kBossSpawnPrefabName = "BossEnemy";
inline constexpr int kDefaultSpawnEnemyCount = 1;
inline constexpr int kMinSpawnEnemyCount = 1;
inline constexpr int kMaxSpawnEnemyCount = 5;
inline constexpr float kDefaultSpawnRadius = 4.0f;
inline constexpr float kMinSpawnRadius = 1.0f;
inline constexpr float kMaxSpawnRadius = 30.0f;
inline constexpr float kDefaultSpawnSpreadRadius = 3.0f;
inline constexpr float kMinSpawnSpreadRadius = 0.0f;
inline constexpr float kDefaultSpawnTriggerMargin = 0.5f;
inline constexpr float kMinSpawnTriggerMargin = 0.0f;
inline constexpr float kMaxSpawnTriggerMargin = 10.0f;
inline constexpr float kDefaultSpawnTriggerAhead = 25.0f;

// 敵アーキタイプ種別定数（EnemyMovementScript::EnemyType に対応）
inline constexpr int kEnemyArchetypeParallelChaser = 0;
inline constexpr int kEnemyArchetypeAmbush = 1;
inline constexpr int kEnemyArchetypeFlyBy = 2;
inline constexpr int kEnemyArchetypeRushSurround = 3;
inline constexpr int kEnemyArchetypeHeavyPursuer = 4;
inline constexpr int kEnemyArchetypeBomber = 5;
inline constexpr int kEnemyArchetypeMin = 0;
inline constexpr int kEnemyArchetypeMax = 5;

// ============================================================
// 拘束停止円トラップギミック定数
// ============================================================

inline constexpr float kDefaultTrapRadius = 4.5f;
inline constexpr float kMinTrapRadius = 1.5f;
inline constexpr float kMaxTrapRadius = 15.0f;
inline constexpr int kDefaultTrapRushCount = 3;
inline constexpr int kMinTrapRushCount = 1;
inline constexpr int kMaxTrapRushCount = 8;
inline constexpr float kDefaultTrapDurationPerEnemySec = 2.0f;
inline constexpr float kMinTrapDurationPerEnemySec = 0.5f;
inline constexpr float kMaxTrapDurationPerEnemySec = 5.0f;
inline constexpr float kDefaultTrapDurationSec = 6.0f;
inline constexpr float kMinTrapDurationSec = 1.0f;
inline constexpr float kMaxTrapDurationSec = 20.0f;

/// <summary>
/// マップJSON内に保存される敵スポーン地点の配置定義
/// </summary>
struct EnemySpawnGimmickData {
    Vector3 localPos = { 0.0f, 0.0f, 0.0f };
    std::string prefabName = kDefaultSpawnPrefabName;
    int count = kDefaultSpawnEnemyCount;
    float spawnRadius = kDefaultSpawnRadius;
    float spreadRadius = kDefaultSpawnSpreadRadius;
    bool isBoss = false;
    bool useCircleTrigger = true;
    float triggerMarginRadius = kDefaultSpawnTriggerMargin;
    float triggerLocalZ = 0.0f;
    int enemyType = kEnemyArchetypeParallelChaser;
};

/// <summary>
/// マップJSON内に保存される拘束停止円／ラッシュトラップの配置定義
/// </summary>
struct RestraintTrapGimmickData {
    Vector3 localPos = { 0.0f, 0.0f, 0.0f };
    float trapRadius = kDefaultTrapRadius;
    bool triggerRush = true;
    int rushEnemyCount = kDefaultTrapRushCount;
    bool autoCalcDuration = true;
    float durationPerEnemySec = kDefaultTrapDurationPerEnemySec;
    float restraintDurationSec = kDefaultTrapDurationSec;
};
