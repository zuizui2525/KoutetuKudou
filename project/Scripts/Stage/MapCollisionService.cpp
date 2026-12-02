#include "Scripts/Stage/MapCollisionService.h"
#include "Scripts/Stage/MapAssetSerializer.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <vector>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kPositiveOne = 1.0f;
    constexpr float kNegativeOne = -1.0f;
    constexpr float kMinPushoutDistEpsilon = 1e-4f;

    // グリッド視線・BFS壁迂回ナビ定数
    constexpr float kLosSampleStepMeters = 0.8f;
    constexpr float kLosSampleHeightOffset = 1.0f;
    constexpr int kMinLosSamples = 1;
    constexpr int kMaxLosSamples = 128;
    constexpr int kMaxSnapSearchRadius = 4;
    constexpr int kDirectionCount = 8;
    constexpr int kMaxLookaheadWaypoints = 4;
    constexpr float kNavClearanceRadius = 0.85f;
    constexpr int kUnvisitedNode = -1;

    constexpr int kDirOffsetsX[kDirectionCount] = { 1, -1, 0, 0,  1,  1, -1, -1 };
    constexpr int kDirOffsetsZ[kDirectionCount] = { 0,  0, 1, -1, 1, -1,  1, -1 };

    bool IsWalkableTile(const MapGrid& grid, int gx, int gz) {
        if (gx < 0 || gx >= grid.width || gz < 0 || gz >= grid.height) {
            return false;
        }
        return grid.GetTile(gx, gz) != kTileBuilding;
    }

    bool SnapToNearestWalkableTile(const MapGrid& grid, int& ioGx, int& ioGz) {
        if (IsWalkableTile(grid, ioGx, ioGz)) {
            return true;
        }
        for (int radius = 1; radius <= kMaxSnapSearchRadius; ++radius) {
            for (int dz = -radius; dz <= radius; ++dz) {
                for (int dx = -radius; dx <= radius; ++dx) {
                    if (std::abs(dx) != radius && std::abs(dz) != radius) {
                        continue;
                    }
                    const int nx = ioGx + dx;
                    const int nz = ioGz + dz;
                    if (IsWalkableTile(grid, nx, nz)) {
                        ioGx = nx;
                        ioGz = nz;
                        return true;
                    }
                }
            }
        }
        return false;
    }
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

bool MapCollisionService::HasDirectLineOfSight(
    const MapGrid& grid,
    const Vector3& basePos,
    const Vector3& fromWorld,
    const Vector3& toWorld,
    float radius) {
    if (grid.tileSize <= kZero || grid.width <= 0 || grid.height <= 0) {
        return true;
    }

    const float dx = toWorld.x - fromWorld.x;
    const float dz = toWorld.z - fromWorld.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist <= kMinPushoutDistEpsilon) {
        return true;
    }

    const int steps = std::clamp(
        static_cast<int>(std::ceil(dist / kLosSampleStepMeters)),
        kMinLosSamples,
        kMaxLosSamples);
    const float sampleY = basePos.y + kLosSampleHeightOffset;

    for (int i = 1; i < steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const Vector3 samplePos = {
            fromWorld.x + dx * t,
            sampleY,
            fromWorld.z + dz * t
        };
        if (IsInsideGrid(grid, basePos, samplePos, radius)) {
            return false;
        }
    }
    return true;
}

bool MapCollisionService::ComputeNextPathWaypoint(
    const MapGrid& grid,
    const Vector3& basePos,
    const Vector3& fromWorld,
    const Vector3& toWorld,
    Vector3& outNextWorld) {
    const float tileSize = grid.tileSize;
    if (tileSize <= kZero || grid.width <= 0 || grid.height <= 0) {
        return false;
    }

    const float totalWidth = static_cast<float>(grid.width) * tileSize;
    const float totalHeight = static_cast<float>(grid.height) * tileSize;
    const float startX = basePos.x - totalWidth * kHalf;
    const float startZ = basePos.z - totalHeight * kHalf;

    auto toTileCoord = [&](const Vector3& pos, int& outGx, int& outGz) {
        outGx = std::clamp(static_cast<int>(std::floor((pos.x - startX) / tileSize)), 0, grid.width - 1);
        outGz = std::clamp(static_cast<int>(std::floor((pos.z - startZ) / tileSize)), 0, grid.height - 1);
    };

    auto toTileCenterWorld = [&](int gx, int gz) -> Vector3 {
        return {
            startX + (static_cast<float>(gx) + kHalf) * tileSize,
            fromWorld.y,
            startZ + (static_cast<float>(gz) + kHalf) * tileSize
        };
    };

    int startGx = 0;
    int startGz = 0;
    int goalGx = 0;
    int goalGz = 0;
    toTileCoord(fromWorld, startGx, startGz);
    toTileCoord(toWorld, goalGx, goalGz);

    if (!SnapToNearestWalkableTile(grid, startGx, startGz) ||
        !SnapToNearestWalkableTile(grid, goalGx, goalGz)) {
        return false;
    }

    if (startGx == goalGx && startGz == goalGz) {
        outNextWorld = toWorld;
        return true;
    }

    const int nodeCount = grid.width * grid.height;
    const int startIdx = startGz * grid.width + startGx;
    const int goalIdx = goalGz * grid.width + goalGx;

    std::vector<int> parent(static_cast<size_t>(nodeCount), kUnvisitedNode);
    std::queue<int> openQueue;
    parent[static_cast<size_t>(startIdx)] = startIdx;
    openQueue.push(startIdx);

    bool found = false;
    while (!openQueue.empty()) {
        const int curr = openQueue.front();
        openQueue.pop();

        if (curr == goalIdx) {
            found = true;
            break;
        }

        const int cx = curr % grid.width;
        const int cz = curr / grid.width;

        for (int dir = 0; dir < kDirectionCount; ++dir) {
            const int dx = kDirOffsetsX[dir];
            const int dz = kDirOffsetsZ[dir];
            const int nx = cx + dx;
            const int nz = cz + dz;
            if (!IsWalkableTile(grid, nx, nz)) {
                continue;
            }
            // 斜め移動時は隣接する縦横2タイル両方が通行可能であることを必須とし、ビル角への引っ掛かりを完全防止
            if (dx != 0 && dz != 0) {
                if (!IsWalkableTile(grid, cx + dx, cz) || !IsWalkableTile(grid, cx, cz + dz)) {
                    continue;
                }
            }

            const int nextIdx = nz * grid.width + nx;
            if (parent[static_cast<size_t>(nextIdx)] != kUnvisitedNode) {
                continue;
            }
            parent[static_cast<size_t>(nextIdx)] = curr;
            openQueue.push(nextIdx);
        }
    }

    if (!found) {
        return false;
    }

    // ゴールからスタートへ逆辿りして最短経路タイル列を復元
    std::vector<int> pathIndices;
    int trace = goalIdx;
    while (trace != startIdx && trace != kUnvisitedNode) {
        pathIndices.push_back(trace);
        trace = parent[static_cast<size_t>(trace)];
    }
    if (pathIndices.empty()) {
        outNextWorld = toWorld;
        return true;
    }
    std::reverse(pathIndices.begin(), pathIndices.end());

    // 先読みパス平滑化：直通視線が通る範囲で最も先のウェイポイントを選択し、滑らかにビル角を回り込む
    const int maxLookahead = (std::min)(static_cast<int>(pathIndices.size()), kMaxLookaheadWaypoints);
    for (int i = maxLookahead - 1; i >= 0; --i) {
        const int idx = pathIndices[static_cast<size_t>(i)];
        const Vector3 candidate = toTileCenterWorld(idx % grid.width, idx / grid.width);
        if (HasDirectLineOfSight(grid, basePos, fromWorld, candidate, kNavClearanceRadius)) {
            outNextWorld = candidate;
            return true;
        }
    }

    const int firstIdx = pathIndices.front();
    outNextWorld = toTileCenterWorld(firstIdx % grid.width, firstIdx / grid.width);
    return true;
}
