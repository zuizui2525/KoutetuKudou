#include "Engine/Component/PrefabManager.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/GameObjectSerializer.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
    const std::string kPrefabsDir = "resources/Prefabs";
    const std::string kPrefabExtension = ".prefab";
    constexpr const char* kJsonExtension = ".json";
    constexpr const char* kGameObjectKey = "\"game_object\":";
    constexpr int kPrefabGameObjectIndentSpaces = 2;
}

PrefabManager& PrefabManager::GetInstance() {
    static PrefabManager instance;
    return instance;
}

const std::string& PrefabManager::GetPrefabsDirectory() {
    return kPrefabsDir;
}

void PrefabManager::ClearCache() {
    prefabCache_.clear();
}

std::string PrefabManager::ResolvePrefabPath(const std::string& nameOrPath) const {
    if (nameOrPath.ends_with(kPrefabExtension) || nameOrPath.ends_with(kJsonExtension)) {
        if (std::filesystem::exists(nameOrPath)) {
            return nameOrPath;
        }
    }

    std::filesystem::path p(nameOrPath);
    if (!p.has_extension()) {
        p.replace_extension(kPrefabExtension);
    }

    std::filesystem::path resolved = std::filesystem::path(kPrefabsDir) / p.filename();
    return resolved.string();
}

bool PrefabManager::SavePrefab(const std::string& filePath, GameObject* gameObject) {
    if (!gameObject) return false;

    std::filesystem::path path(filePath);
    if (path.extension() != kPrefabExtension) {
        path.replace_extension(kPrefabExtension);
    }

    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }

    const std::string serialized = SerializeGameObject(gameObject);

    std::ofstream ofs(path);
    if (!ofs.is_open()) return false;

    ofs << serialized;
    ofs.close();

    // キャッシュを更新
    prefabCache_[path.string()] = serialized;
    prefabCache_[path.stem().string()] = serialized;
    return true;
}

std::unique_ptr<GameObject> PrefabManager::Instantiate(
    const std::string& prefabNameOrPath,
    const Vector3& position,
    const Vector3& rotation
) {
    std::string jsonContent;

    // 1. メモリキャッシュを検索
    auto it = prefabCache_.find(prefabNameOrPath);
    if (it != prefabCache_.end()) {
        jsonContent = it->second;
    } else {
        // 2. ディスクから読み込み
        const std::string path = ResolvePrefabPath(prefabNameOrPath);
        if (!std::filesystem::exists(path)) {
            return nullptr;
        }

        std::ifstream ifs(path);
        if (!ifs.is_open()) return nullptr;

        std::stringstream buffer;
        buffer << ifs.rdbuf();
        jsonContent = buffer.str();

        // キャッシュに保存
        prefabCache_[path] = jsonContent;
        prefabCache_[prefabNameOrPath] = jsonContent;
        prefabCache_[std::filesystem::path(path).stem().string()] = jsonContent;
    }

    // 3. デシリアライズ（新規一意UUIDが自動採番される）
    auto go = DeserializeGameObject(jsonContent);
    if (!go) return nullptr;

    // 4. 指定された座標と回転を適用
    go->SetPosition(position);
    go->SetRotate(rotation);
    return go;
}

std::string PrefabManager::SerializeGameObject(GameObject* gameObject) const {
    if (!gameObject) return "";

    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"prefab_name\": \"" << gameObject->GetName() << "\",\n";
    oss << "  \"game_object\":\n";
    GameObjectSerializer::SerializeGameObject(oss, gameObject, false, kPrefabGameObjectIndentSpaces);
    oss << "\n}\n";
    return oss.str();
}

std::unique_ptr<GameObject> PrefabManager::DeserializeGameObject(const std::string& jsonContent) const {
    const size_t goPos = jsonContent.find(kGameObjectKey);
    const std::string goBlock = (goPos != std::string::npos) ? jsonContent.substr(goPos) : jsonContent;

    GameObjectSerializer::DeserializeOptions options{};
    options.generateNewUuid = true;
    options.autoPlayAudioOnLoad = true;
    options.defaultObjectName = "Prefab_Object";
    return GameObjectSerializer::DeserializeGameObject(goBlock, options);
}
