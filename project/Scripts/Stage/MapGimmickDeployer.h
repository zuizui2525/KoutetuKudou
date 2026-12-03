#pragma once
#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapData.h"
#include <cstddef>
#include <string>
#include <vector>

/// <summary>
/// マップアセット（MapGrid）に定義された敵スポーン地点および拘束トラップを
/// ランタイムシーン上へ実体化・UUID追跡・安全な再構築破棄・EnemySpawnManager 再同期を行う専用ヘルパー。
/// </summary>
class MapGimmickDeployer {
public:
    MapGimmickDeployer() = default;
    ~MapGimmickDeployer() = default;

    /// <summary>
    /// MapGrid のギミック定義から敵スポーン／拘束トラップ GameObject をシーンへ再展開します。
    /// </summary>
    void DeployFromMapGrid(const MapGrid& mapGrid, const Vector3& mapWorldOrigin, int areaIndex);

    /// <summary>
    /// 本デプロイヤが展開した全ギミック GameObject を UUID 照合により安全に破棄します。
    /// </summary>
    void ClearDeployed();

    /// <summary>
    /// 破棄処理を行わず追跡 UUID リストのみ初期化します（デストラクタ用）。
    /// </summary>
    void ResetTracking() { spawnedGimmickUuids_.clear(); }

    /// <summary>
    /// 現在シーンへ展開・追跡中のギミック GameObject 数を取得します。
    /// </summary>
    size_t GetDeployedCount() const { return spawnedGimmickUuids_.size(); }

private:
    void NotifySpawnManagerRefresh() const;

private:
    std::vector<std::string> spawnedGimmickUuids_;
};
