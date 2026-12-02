#pragma once
#include "Scripts/Stage/MapData.h"
#include "Engine/Math/MathStructs.h"
#include <string>

/// <summary>
/// ビルグリッドに対するワールド境界算出、O(1) 内包判定・最小脱出ベクトル（MTV）押し戻し計算を提供する純粋サービス。
/// （DirectX 12 / 描画リソースへの依存を持たない。JSON読込・パースは MapAssetSerializer へ委譲）
/// </summary>
class MapCollisionService {
public:
    /// <summary>
    /// JSONファイルを読み込み、MapGrid へ展開します（MapAssetSerializer::LoadFromFile への互換窓口）。
    /// </summary>
    static bool LoadFromFile(const std::string& filePath, MapGrid& outGrid, std::string& outResolvedPath);

    /// <summary>
    /// JSON文字列から MapGrid へ展開します（MapAssetSerializer::ParseFromJson への互換窓口）。
    /// </summary>
    static bool ParseJson(const std::string& jsonString, MapGrid& outGrid);

    /// <summary>
    /// マップグリッド全体のワールド空間最小座標（Min）を算出します。
    /// </summary>
    static Vector3 ComputeWorldMin(const MapGrid& grid, const Vector3& basePos);

    /// <summary>
    /// マップグリッド全体のワールド空間最大座標（Max）を算出します。
    /// </summary>
    static Vector3 ComputeWorldMax(const MapGrid& grid, const Vector3& basePos);

    /// <summary>
    /// 指定された3Dワールド座標が、対象グリッド内のビル（またはマージン半径内）に含まれるかを判定します。
    /// </summary>
    static bool IsInsideGrid(const MapGrid& grid, const Vector3& basePos, const Vector3& worldPos, float radius = 0.0f);

    /// <summary>
    /// 指定されたワールド座標が対象グリッド内のビルと干渉している場合、道路方向への押し返しベクトルを算出します。
    /// </summary>
    static Vector3 ComputeGridPushout(const MapGrid& grid, const Vector3& basePos, const Vector3& worldPos, float radius);

    /// <summary>
    /// 2点間のXZ水平線分上にビル遮蔽が無い（直通可能である）かを高速サンプリング判定します。
    /// </summary>
    static bool HasDirectLineOfSight(
        const MapGrid& grid,
        const Vector3& basePos,
        const Vector3& fromWorld,
        const Vector3& toWorld,
        float radius = 0.0f);

    /// <summary>
    /// 26×30 ビルグリッド上の8方向角抜け防止BFS最短経路を探索し、
    /// 壁を迂回して次に向かうべき安全な通路ウェイポイント座標を算出します。
    /// </summary>
    static bool ComputeNextPathWaypoint(
        const MapGrid& grid,
        const Vector3& basePos,
        const Vector3& fromWorld,
        const Vector3& toWorld,
        Vector3& outNextWorld);
};
