#pragma once

#include "Scripts/Stage/MapData.h"
#include <string>

/// <summary>
/// マップアセットJSON（ビル群・敵スポーン・拘束トラップ）の保存・読み込み・パースを
/// 一元管理する純粋CPUシリアライザ（DirectX 12 / 描画リソース非依存）。
/// </summary>
class MapAssetSerializer {
public:
    /// <summary>
    /// MapGrid の内容（マップ基本設定・ビル座標・敵スポーン・拘束トラップ）を
    /// 整形済みJSON文字列へシリアライズします。
    /// </summary>
    static std::string SerializeToJson(const MapGrid& grid);

    /// <summary>
    /// JSON文字列からマップ設定・ビル座標・ギミック配列をパースし、MapGrid へ展開します。
    /// ギミック配列が存在しない旧形式および旧 "tiles" 形式との後方互換性を維持します。
    /// </summary>
    static bool ParseFromJson(const std::string& jsonString, MapGrid& outGrid);

    /// <summary>
    /// MapGrid を指定パスへJSONファイルとして保存します（拡張子補完・親ディレクトリ自動生成）。
    /// </summary>
    static bool SaveToFile(const std::string& filePath, const MapGrid& grid, std::string* outResolvedPath = nullptr);

    /// <summary>
    /// JSONファイルを読み込み、MapGrid へ展開します。
    /// 拡張子補完および resources/Maps/ 配下のフォールバック探索を行います。
    /// </summary>
    static bool LoadFromFile(const std::string& filePath, MapGrid& outGrid, std::string& outResolvedPath);
};
