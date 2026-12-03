#include "Scripts/Stage/MapAssetSerializer.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <locale>
#include <sstream>

namespace {
    constexpr float kZero = 0.0f;
    constexpr int kInvalidGridCoord = -1;
    constexpr int kMinLegacyTileId = 1;
    constexpr size_t kTrueLiteralLength = 4;
    constexpr size_t kFalseLiteralLength = 5;
    const std::string kJsonExtension = ".json";
    const std::string kDefaultMapDirectory = "resources/Maps/";
    const std::string kBoolTrueLiteral = "true";
    const std::string kBoolFalseLiteral = "false";

    std::string EnsureJsonExtension(const std::string& rawPath) {
        if (rawPath.size() >= kJsonExtension.size() &&
            rawPath.substr(rawPath.size() - kJsonExtension.size()) == kJsonExtension) {
            return rawPath;
        }
        return rawPath + kJsonExtension;
    }

    std::string EscapeJsonString(const std::string& input) {
        std::string result;
        result.reserve(input.size());
        for (char c : input) {
            if (c == '\\') {
                result += "\\\\";
            } else if (c == '"') {
                result += "\\\"";
            } else if (c == '\n') {
                result += "\\n";
            } else if (c == '\r') {
                result += "\\r";
            } else if (c == '\t') {
                result += "\\t";
            } else {
                result.push_back(c);
            }
        }
        return result;
    }

    // 文字列リテラルおよびネストを考慮して対応する閉じ括弧の位置を安全に探索する
    size_t FindMatchingDelimiter(const std::string& str, size_t openPos, char openChar, char closeChar) {
        if (openPos >= str.size() || str[openPos] != openChar) {
            return std::string::npos;
        }

        int depth = 0;
        bool inString = false;
        bool escaped = false;

        for (size_t i = openPos; i < str.size(); ++i) {
            char c = str[i];
            if (inString) {
                if (escaped) {
                    escaped = false;
                } else if (c == '\\') {
                    escaped = true;
                } else if (c == '"') {
                    inString = false;
                }
                continue;
            }

            if (c == '"') {
                inString = true;
                continue;
            }
            if (c == openChar) {
                ++depth;
            } else if (c == closeChar) {
                --depth;
                if (depth == 0) {
                    return i;
                }
            }
        }
        return std::string::npos;
    }

    bool FindArrayRangeByKey(const std::string& jsonString, const std::string& key, size_t& outStart, size_t& outEnd) {
        std::string quotedKey = "\"" + key + "\"";
        size_t keyPos = jsonString.find(quotedKey);
        if (keyPos == std::string::npos) return false;

        size_t colonPos = jsonString.find(':', keyPos + quotedKey.size());
        if (colonPos == std::string::npos) return false;

        size_t arrStart = jsonString.find('[', colonPos + 1);
        if (arrStart == std::string::npos) return false;

        size_t arrEnd = FindMatchingDelimiter(jsonString, arrStart, '[', ']');
        if (arrEnd == std::string::npos || arrEnd <= arrStart) return false;

        outStart = arrStart;
        outEnd = arrEnd;
        return true;
    }

    size_t FindValueStart(const std::string& block, const std::string& key) {
        std::string searchKey = "\"" + key + "\"";
        size_t pos = block.find(searchKey);
        if (pos == std::string::npos) return std::string::npos;

        size_t colonPos = block.find(':', pos + searchKey.size());
        if (colonPos == std::string::npos) return std::string::npos;

        size_t valStart = colonPos + 1;
        while (valStart < block.size() &&
               (block[valStart] == ' ' || block[valStart] == '\t' || block[valStart] == '\r' || block[valStart] == '\n')) {
            ++valStart;
        }
        return (valStart < block.size()) ? valStart : std::string::npos;
    }

    int ExtractInt(const std::string& block, const std::string& key, int defaultVal) {
        size_t valStart = FindValueStart(block, key);
        if (valStart == std::string::npos) return defaultVal;
        try {
            return std::stoi(block.substr(valStart));
        } catch (...) {
            return defaultVal;
        }
    }

    float ExtractFloat(const std::string& block, const std::string& key, float defaultVal) {
        size_t valStart = FindValueStart(block, key);
        if (valStart == std::string::npos) return defaultVal;
        try {
            return std::stof(block.substr(valStart));
        } catch (...) {
            return defaultVal;
        }
    }

    bool ExtractBool(const std::string& block, const std::string& key, bool defaultVal) {
        size_t valStart = FindValueStart(block, key);
        if (valStart == std::string::npos) return defaultVal;

        if (block.compare(valStart, kTrueLiteralLength, kBoolTrueLiteral) == 0 || block[valStart] == '1') {
            return true;
        }
        if (block.compare(valStart, kFalseLiteralLength, kBoolFalseLiteral) == 0 || block[valStart] == '0') {
            return false;
        }
        return defaultVal;
    }

    std::string ExtractString(const std::string& block, const std::string& key, const std::string& defaultVal) {
        size_t valStart = FindValueStart(block, key);
        if (valStart == std::string::npos || block[valStart] != '"') return defaultVal;

        std::string result;
        bool escaped = false;
        for (size_t i = valStart + 1; i < block.size(); ++i) {
            char c = block[i];
            if (escaped) {
                if (c == 'n') {
                    result.push_back('\n');
                } else if (c == 'r') {
                    result.push_back('\r');
                } else if (c == 't') {
                    result.push_back('\t');
                } else {
                    result.push_back(c);
                }
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                return result;
            } else {
                result.push_back(c);
            }
        }
        return defaultVal;
    }

    void ParseBuildingsArray(const std::string& jsonString, MapGrid& outGrid) {
        size_t arrStart = 0;
        size_t arrEnd = 0;
        if (FindArrayRangeByKey(jsonString, "buildings", arrStart, arrEnd)) {
            size_t cur = arrStart + 1;
            while (cur < arrEnd) {
                size_t objStart = jsonString.find('{', cur);
                if (objStart == std::string::npos || objStart >= arrEnd) break;
                size_t objEnd = FindMatchingDelimiter(jsonString, objStart, '{', '}');
                if (objEnd == std::string::npos || objEnd > arrEnd) break;

                std::string block = jsonString.substr(objStart, objEnd - objStart + 1);
                int gx = ExtractInt(block, "x", kInvalidGridCoord);
                int gz = ExtractInt(block, "z", kInvalidGridCoord);
                if (gx >= 0 && gx < outGrid.width && gz >= 0 && gz < outGrid.height) {
                    outGrid.SetTile(gx, gz, kTileBuilding);
                }
                cur = objEnd + 1;
            }
            return;
        }

        // 旧フォーマット（"tiles" 配列）後方互換
        if (FindArrayRangeByKey(jsonString, "tiles", arrStart, arrEnd)) {
            size_t cur = arrStart + 1;
            while (cur < arrEnd) {
                size_t objStart = jsonString.find('{', cur);
                if (objStart == std::string::npos || objStart >= arrEnd) break;
                size_t objEnd = FindMatchingDelimiter(jsonString, objStart, '{', '}');
                if (objEnd == std::string::npos || objEnd > arrEnd) break;

                std::string block = jsonString.substr(objStart, objEnd - objStart + 1);
                int gx = ExtractInt(block, "x", kInvalidGridCoord);
                int gz = ExtractInt(block, "z", kInvalidGridCoord);
                int id = ExtractInt(block, "id", kTileEmpty);
                if (gx >= 0 && gx < outGrid.width && gz >= 0 && gz < outGrid.height && id >= kMinLegacyTileId) {
                    outGrid.SetTile(gx, gz, kTileBuilding);
                }
                cur = objEnd + 1;
            }
        }
    }

    void ParseEnemySpawnsArray(const std::string& jsonString, MapGrid& outGrid) {
        size_t arrStart = 0;
        size_t arrEnd = 0;
        if (!FindArrayRangeByKey(jsonString, "enemySpawns", arrStart, arrEnd)) {
            return;
        }

        size_t cur = arrStart + 1;
        while (cur < arrEnd) {
            size_t objStart = jsonString.find('{', cur);
            if (objStart == std::string::npos || objStart >= arrEnd) break;
            size_t objEnd = FindMatchingDelimiter(jsonString, objStart, '{', '}');
            if (objEnd == std::string::npos || objEnd > arrEnd) break;

            std::string block = jsonString.substr(objStart, objEnd - objStart + 1);
            EnemySpawnGimmickData data{};
            data.localPos.x = ExtractFloat(block, "x", kZero);
            data.localPos.y = ExtractFloat(block, "y", kZero);
            data.localPos.z = ExtractFloat(block, "z", kZero);
            data.prefabName = ExtractString(block, "prefab", kDefaultSpawnPrefabName);
            if (data.prefabName.empty()) {
                data.prefabName = kDefaultSpawnPrefabName;
            }
            data.count = std::clamp(ExtractInt(block, "count", kDefaultSpawnEnemyCount), kMinSpawnEnemyCount, kMaxSpawnEnemyCount);
            data.spawnRadius = std::clamp(ExtractFloat(block, "spawnRadius", kDefaultSpawnRadius), kMinSpawnRadius, kMaxSpawnRadius);
            data.spreadRadius = std::clamp(
                ExtractFloat(block, "spreadRadius", kDefaultSpawnSpreadRadius), kMinSpawnSpreadRadius, data.spawnRadius);
            data.isBoss = ExtractBool(block, "isBoss", data.prefabName == kBossSpawnPrefabName);
            data.useCircleTrigger = ExtractBool(block, "useCircleTrigger", true);
            data.triggerMarginRadius = std::clamp(
                ExtractFloat(block, "triggerMarginRadius", kDefaultSpawnTriggerMargin), kMinSpawnTriggerMargin, kMaxSpawnTriggerMargin);
            data.triggerLocalZ = ExtractFloat(block, "triggerLocalZ", data.localPos.z - kDefaultSpawnTriggerAhead);
            data.enemyType = std::clamp(
                ExtractInt(block, "enemyType", kEnemyArchetypeParallelChaser), kEnemyArchetypeMin, kEnemyArchetypeMax);

            outGrid.enemySpawns.push_back(std::move(data));
            cur = objEnd + 1;
        }
    }

    void ParseRestraintTrapsArray(const std::string& jsonString, MapGrid& outGrid) {
        size_t arrStart = 0;
        size_t arrEnd = 0;
        if (!FindArrayRangeByKey(jsonString, "restraintTraps", arrStart, arrEnd)) {
            return;
        }

        size_t cur = arrStart + 1;
        while (cur < arrEnd) {
            size_t objStart = jsonString.find('{', cur);
            if (objStart == std::string::npos || objStart >= arrEnd) break;
            size_t objEnd = FindMatchingDelimiter(jsonString, objStart, '{', '}');
            if (objEnd == std::string::npos || objEnd > arrEnd) break;

            std::string block = jsonString.substr(objStart, objEnd - objStart + 1);
            RestraintTrapGimmickData data{};
            data.localPos.x = ExtractFloat(block, "x", kZero);
            data.localPos.y = ExtractFloat(block, "y", kZero);
            data.localPos.z = ExtractFloat(block, "z", kZero);
            data.trapRadius = std::clamp(ExtractFloat(block, "radius", kDefaultTrapRadius), kMinTrapRadius, kMaxTrapRadius);
            data.triggerRush = ExtractBool(block, "triggerRush", true);
            data.rushEnemyCount = std::clamp(
                ExtractInt(block, "rushEnemyCount", kDefaultTrapRushCount), kMinTrapRushCount, kMaxTrapRushCount);
            data.autoCalcDuration = ExtractBool(block, "autoCalcDuration", true);
            data.durationPerEnemySec = std::clamp(
                ExtractFloat(block, "durationPerEnemySec", kDefaultTrapDurationPerEnemySec),
                kMinTrapDurationPerEnemySec, kMaxTrapDurationPerEnemySec);
            data.restraintDurationSec = std::clamp(
                ExtractFloat(block, "restraintDurationSec", kDefaultTrapDurationSec),
                kMinTrapDurationSec, kMaxTrapDurationSec);

            outGrid.restraintTraps.push_back(data);
            cur = objEnd + 1;
        }
    }
}

std::string MapAssetSerializer::SerializeToJson(const MapGrid& grid) {
    std::ostringstream oss;
    oss.imbue(std::locale::classic());

    auto bldgs = grid.GetBuildingCoords();

    oss << "{\n";
    oss << "  \"map\": {\n";
    oss << "    \"width\": " << grid.width << ",\n";
    oss << "    \"height\": " << grid.height << ",\n";
    oss << "    \"tileSize\": " << grid.tileSize << ",\n";
    oss << "    \"buildingHeight\": " << grid.buildingHeight << "\n";
    oss << "  },\n";

    oss << "  \"buildings\": [\n";
    for (size_t i = 0; i < bldgs.size(); ++i) {
        if (i > 0) {
            oss << ",\n";
        }
        oss << "    { \"x\": " << bldgs[i].x << ", \"z\": " << bldgs[i].z << " }";
    }
    oss << "\n  ],\n";

    oss << "  \"enemySpawns\": [\n";
    for (size_t i = 0; i < grid.enemySpawns.size(); ++i) {
        const auto& sp = grid.enemySpawns[i];
        if (i > 0) {
            oss << ",\n";
        }
        oss << "    { "
            << "\"x\": " << sp.localPos.x << ", "
            << "\"y\": " << sp.localPos.y << ", "
            << "\"z\": " << sp.localPos.z << ", "
            << "\"prefab\": \"" << EscapeJsonString(sp.prefabName) << "\", "
            << "\"count\": " << sp.count << ", "
            << "\"spawnRadius\": " << sp.spawnRadius << ", "
            << "\"spreadRadius\": " << sp.spreadRadius << ", "
            << "\"isBoss\": " << (sp.isBoss ? kBoolTrueLiteral : kBoolFalseLiteral) << ", "
            << "\"useCircleTrigger\": " << (sp.useCircleTrigger ? kBoolTrueLiteral : kBoolFalseLiteral) << ", "
            << "\"triggerMarginRadius\": " << sp.triggerMarginRadius << ", "
            << "\"triggerLocalZ\": " << sp.triggerLocalZ << ", "
            << "\"enemyType\": " << sp.enemyType
            << " }";
    }
    oss << "\n  ],\n";

    oss << "  \"restraintTraps\": [\n";
    for (size_t i = 0; i < grid.restraintTraps.size(); ++i) {
        const auto& trap = grid.restraintTraps[i];
        if (i > 0) {
            oss << ",\n";
        }
        oss << "    { "
            << "\"x\": " << trap.localPos.x << ", "
            << "\"y\": " << trap.localPos.y << ", "
            << "\"z\": " << trap.localPos.z << ", "
            << "\"radius\": " << trap.trapRadius << ", "
            << "\"triggerRush\": " << (trap.triggerRush ? kBoolTrueLiteral : kBoolFalseLiteral) << ", "
            << "\"rushEnemyCount\": " << trap.rushEnemyCount << ", "
            << "\"autoCalcDuration\": " << (trap.autoCalcDuration ? kBoolTrueLiteral : kBoolFalseLiteral) << ", "
            << "\"durationPerEnemySec\": " << trap.durationPerEnemySec << ", "
            << "\"restraintDurationSec\": " << trap.restraintDurationSec
            << " }";
    }
    oss << "\n  ]\n";
    oss << "}\n";

    return oss.str();
}

bool MapAssetSerializer::ParseFromJson(const std::string& jsonString, MapGrid& outGrid) {
    if (jsonString.empty()) return false;

    int w = kDefaultGridWidth;
    int h = kDefaultGridHeight;
    float tSize = kDefaultTileSize;
    float bHeight = kDefaultBuildingHeight;

    size_t mapPos = jsonString.find("\"map\"");
    if (mapPos != std::string::npos) {
        size_t mapStart = jsonString.find('{', mapPos);
        size_t mapEnd = FindMatchingDelimiter(jsonString, mapStart, '{', '}');
        if (mapStart != std::string::npos && mapEnd != std::string::npos) {
            std::string mapBlock = jsonString.substr(mapStart, mapEnd - mapStart + 1);
            w = ExtractInt(mapBlock, "width", kDefaultGridWidth);
            h = ExtractInt(mapBlock, "height", kDefaultGridHeight);
            tSize = ExtractFloat(mapBlock, "tileSize", kDefaultTileSize);
            bHeight = ExtractFloat(mapBlock, "buildingHeight", kDefaultBuildingHeight);
        }
    }

    w = (std::max)(kMinGridDimension, (std::min)(kMaxGridDimension, w));
    h = (std::max)(kMinGridDimension, (std::min)(kMaxGridDimension, h));
    tSize = (tSize <= kZero) ? kDefaultTileSize : tSize;
    bHeight = (bHeight <= kZero) ? kDefaultBuildingHeight : bHeight;

    outGrid.tileSize = tSize;
    outGrid.buildingHeight = bHeight;
    outGrid.Reset(w, h);

    ParseBuildingsArray(jsonString, outGrid);
    ParseEnemySpawnsArray(jsonString, outGrid);
    ParseRestraintTrapsArray(jsonString, outGrid);

    return true;
}

bool MapAssetSerializer::SaveToFile(const std::string& filePath, const MapGrid& grid, std::string* outResolvedPath) {
    if (filePath.empty()) return false;

    std::string path = EnsureJsonExtension(filePath);
    std::filesystem::path p(path);
    if (p.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(p.parent_path(), ec);
    }

    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        return false;
    }

    ofs << SerializeToJson(grid);
    ofs.close();

    if (outResolvedPath) {
        *outResolvedPath = path;
    }
    return true;
}

bool MapAssetSerializer::LoadFromFile(const std::string& filePath, MapGrid& outGrid, std::string& outResolvedPath) {
    if (filePath.empty()) return false;

    std::string path = EnsureJsonExtension(filePath);
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        std::string altPath = kDefaultMapDirectory + path;
        ifs.open(altPath);
        if (!ifs.is_open()) {
            return false;
        }
        path = altPath;
    }

    std::stringstream buffer;
    buffer << ifs.rdbuf();
    std::string jsonStr = buffer.str();
    ifs.close();

    if (!ParseFromJson(jsonStr, outGrid)) {
        return false;
    }

    outResolvedPath = path;
    return true;
}
