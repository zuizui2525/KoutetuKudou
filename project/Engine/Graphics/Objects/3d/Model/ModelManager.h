#pragma once
#include <unordered_map>
#include <string>
#include <memory>
#include <d3d12.h>
#include "Engine/Graphics/RenderStructs.h"

class TextureManager;

/// <summary>
/// 外部 3D モデルアセット（ModelData）のロード・GPUバッファ生成・キャッシュ管理を行うクラス
/// </summary>
class ModelManager {
public:
    ModelManager() = default;
    ~ModelManager();

    /// <summary>デバイスと TextureManager 参照を取得して初期化します。</summary>
    void Initialize();
    /// <summary>指定キー名でモデルを読み込みキャッシュ登録します（同名登録済みならスキップ）。</summary>
    void LoadModel(const std::string& name, const std::string& filename);
    /// <summary>ファイルパスそのものをキーとしてモデルを読み込み、登録キーを返します。</summary>
    std::string LoadModelByPath(const std::string& filename);
    /// <summary>指定キー名のモデルが登録済みかどうかを返します。</summary>
    bool HasModel(const std::string& name) const;
    /// <summary>指定キー名に対応する ModelData の共有ポインタを取得します。</summary>
    std::shared_ptr<ModelData> GetModelData(const std::string& name) const;
    /// <summary>キャッシュされている全モデルデータを解放します。</summary>
    void Clear();

private:
    ID3D12Device* device_ = nullptr;
    TextureManager* texMgr_ = nullptr;
    std::unordered_map<std::string, std::shared_ptr<ModelData>> models_;
};
