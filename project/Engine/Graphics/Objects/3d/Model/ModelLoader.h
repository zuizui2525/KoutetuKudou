#pragma once
#include "Engine/Graphics/RenderStructs.h"
#include <string>

/// <summary>
/// Assimp を用いて外部 3D モデル（.obj / .gltf 等）およびマテリアルファイルを読み込むローダークラス
/// </summary>
class ModelLoader {
public:
    /// <summary>
    /// マテリアルテンプレートファイル（.mtl）を読み込みます。
    /// </summary>
    /// <param name="directoryPath">ファイルが存在するディレクトリパス</param>
    /// <param name="filename">ファイル名</param>
    /// <returns>読み込んだマテリアルデータ</returns>
    static MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);

    /// <summary>
    /// 外部 3D モデルファイル（.obj / .gltf 等）を読み込んで頂点・インデックス・ノード・スキンクラスタを構築します。
    /// </summary>
    /// <param name="filename">ファイル名またはパス</param>
    /// <returns>読み込んだモデルデータ</returns>
    static ModelData LoadObjFile(const std::string& filename);
};
