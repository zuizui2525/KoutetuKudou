#include "Scripts/Stage/MapCollisionService.h"
#include "Scripts/Stage/MapAssetSerializer.h"
#include <algorithm>
#include <cmath>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kPositiveOne = 1.0f;
    constexpr float kNegativeOne = -1.0f;
    constexpr float kMinPushoutDistEpsilon = 1e-4f;
}

bool MapCollisionService::LoadFromFile(const std::string& filePath, MapGrid& outGrid, std::string& outResolvedPath) {
    return MapAssetSerializer::LoadFromFile(filePath, outGrid, outResolvedPath);
}

bool MapCollisionService::ParseJson(const std::string& jsonString, MapGrid& outGrid) {
    return MapAssetSerializer::ParseFromJson(jsonString, outGrid);
}

Vector3 MapCollisionService::ComputeWorldMin(const MapGrid& grid, const Vector3& basePos) {
    const float totalWidth = static_cast<float>(grid.width) * grid.tileSize;
    const float totalHeight = static_cast<float>(grid.height) * grid.tileSize;
    return { basePos.x - totalWidth * kHalf, basePos.y, basePos.z - totalHeight * kHalf };
}

Vector3 MapCollisionService::ComputeWorldMax(const MapGrid& grid, const Vector3& basePos) {
    const float totalWidth = static_cast<float>(grid.width) * grid.tileSize;
    const float totalHeight = static_cast<float>(grid.height) * grid.tileSize;
    return { basePos.x + totalWidth * kHalf, basePos.y + grid.buildingHeight, basePos.z + totalHeight * kHalf };
}

bool MapCollisionService::IsInsideGrid(const MapGrid& grid, const Vector3& basePos, const Vector3& worldPos, float radius) {
    const float tileSize = grid.tileSize;
    if (tileSize <= kZero) return false;

    const float totalWidth = static_cast<float>(grid.width) * tileSize;
    const float totalHeight = static_cast<float>(grid.height) * tileSize;
    const float startX = basePos.x - totalWidth * kHalf;
    const float startZ = basePos.z - totalHeight * kHalf;

    // 高さ方向（Y軸）の判定
    const float minY = basePos.y;
    const float maxY = basePos.y + grid.buildingHeight;
    if (worldPos.y < minY - radius || worldPos.y > maxY + radius) {
        return false;
    }

    const float localX = worldPos.x - startX;
    const float localZ = worldPos.z - startZ;

    if (radius <= kZero) {
        if (localX < kZero || localX >= totalWidth || localZ < kZero || localZ >= totalHeight) {
            return false;
        }
        int gx = static_cast<int>(std::floor(localX / tileSize));
        int gz = static_cast<int>(std::floor(localZ / tileSize));
        return (gx >= 0 && gx < grid.width && gz >= 0 && gz < grid.height && grid.GetTile(gx, gz) == kTileBuilding);
    }

    int minGx = (std::max)(0, static_cast<int>(std::floor((localX - radius) / tileSize)));
    int maxGx = (std::min)(grid.width - 1, static_cast<int>(std::floor((localX + radius) / tileSize)));
    int minGz = (std::max)(0, static_cast<int>(std::floor((localZ - radius) / tileSize)));
    int maxGz = (std::min)(grid.height - 1, static_cast<int>(std::floor((localZ + radius) / tileSize)));

    const float radiusSq = radius * radius;
    for (int gz = minGz; gz <= maxGz; ++gz) {
        for (int gx = minGx; gx <= maxGx; ++gx) {
            if (grid.GetTile(gx, gz) != kTileBuilding) continue;

            float bMinX = startX + static_cast<float>(gx) * tileSize;
            float bMaxX = bMinX + tileSize;
            float bMinZ = startZ + static_cast<float>(gz) * tileSize;
            float bMaxZ = bMinZ + tileSize;

            float closestX = std::clamp(worldPos.x, bMinX, bMaxX);
            float closestZ = std::clamp(worldPos.z, bMinZ, bMaxZ);

            float dx = worldPos.x - closestX;
            float dz = worldPos.z - closestZ;
            if (dx * dx + dz * dz < radiusSq) {
                return true;
            }
        }
    }
    return false;
}

Vector3 MapCollisionService::ComputeGridPushout(const MapGrid& grid, const Vector3& basePos, const Vector3& worldPos, float radius) {
    Vector3 totalPushout = { kZero, kZero, kZero };
    const float tileSize = grid.tileSize;
    if (radius <= kZero || tileSize <= kZero) return totalPushout;

    if (worldPos.y < basePos.y - radius || worldPos.y > basePos.y + grid.buildingHeight + radius) {
        return totalPushout;
    }

    const float totalWidth = static_cast<float>(grid.width) * tileSize;
    const float totalHeight = static_cast<float>(grid.height) * tileSize;
    const float startX = basePos.x - totalWidth * kHalf;
    const float startZ = basePos.z - totalHeight * kHalf;

    const float localX = worldPos.x - startX;
    const float localZ = worldPos.z - startZ;

    int minGx = (std::max)(0, static_cast<int>(std::floor((localX - radius) / tileSize)));
    int maxGx = (std::min)(grid.width - 1, static_cast<int>(std::floor((localX + radius) / tileSize)));
    int minGz = (std::max)(0, static_cast<int>(std::floor((localZ - radius) / tileSize)));
    int maxGz = (std::min)(grid.height - 1, static_cast<int>(std::floor((localZ + radius) / tileSize)));

    const float radiusSq = radius * radius;
    for (int gz = minGz; gz <= maxGz; ++gz) {
        for (int gx = minGx; gx <= maxGx; ++gx) {
            if (grid.GetTile(gx, gz) != kTileBuilding) continue;

            float bMinX = startX + static_cast<float>(gx) * tileSize;
            float bMaxX = bMinX + tileSize;
            float bMinZ = startZ + static_cast<float>(gz) * tileSize;
            float bMaxZ = bMinZ + tileSize;

            float closestX = std::clamp(worldPos.x, bMinX, bMaxX);
            float closestZ = std::clamp(worldPos.z, bMinZ, bMaxZ);

            float dx = worldPos.x - closestX;
            float dz = worldPos.z - closestZ;
            float distSq = dx * dx + dz * dz;

            if (distSq < radiusSq) {
                float dist = std::sqrt(distSq);
                if (dist > kMinPushoutDistEpsilon) {
                    float penetration = radius - dist;
                    totalPushout.x += (dx / dist) * penetration;
                    totalPushout.z += (dz / dist) * penetration;
                } else {
                    // AABB内部埋没時: 最短脱出面（MTV）を算出し外壁＋半径分押し出す
                    const float distToLeft = worldPos.x - bMinX;
                    const float distToRight = bMaxX - worldPos.x;
                    const float distToBack = worldPos.z - bMinZ;
                    const float distToFront = bMaxZ - worldPos.z;

                    float minDist = distToLeft;
                    Vector3 pushDir = { kNegativeOne, kZero, kZero };
                    float escapeDist = distToLeft;

                    if (distToRight < minDist) {
                        minDist = distToRight;
                        pushDir = { kPositiveOne, kZero, kZero };
                        escapeDist = distToRight;
                    }
                    if (distToBack < minDist) {
                        minDist = distToBack;
                        pushDir = { kZero, kZero, kNegativeOne };
                        escapeDist = distToBack;
                    }
                    if (distToFront < minDist) {
                        minDist = distToFront;
                        pushDir = { kZero, kZero, kPositiveOne };
                        escapeDist = distToFront;
                    }

                    totalPushout.x += pushDir.x * (escapeDist + radius);
                    totalPushout.z += pushDir.z * (escapeDist + radius);
                }
            }
        }
    }

    return totalPushout;
}
