#include "App/Scene/Core/SceneSerializer.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/GameObjectSerializer.h"
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Component/Components/MeshRendererComponent.h"
#include "Engine/Component/Components/BoxColliderComponent.h"
#include "Engine/Component/Components/AudioSourceComponent.h"
#include "Engine/Component/Components/GPUParticleComponent.h"
#include "Engine/Component/Components/TextRenderer2DComponent.h"
#include "Engine/Component/Components/TextRenderer3DComponent.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace {
    constexpr int kSceneGameObjectIndentSpaces = 4;
}

std::string SceneSerializer::SerializeToString(
    const std::string& sceneName,
    const std::vector<std::unique_ptr<GameObject>>& gameObjects) {
    std::vector<GameObject*> rawList;
    rawList.reserve(gameObjects.size());
    for (const auto& go : gameObjects) {
        if (go) {
            rawList.push_back(go.get());
        }
    }
    return SerializeToString(sceneName, rawList);
}

std::string SceneSerializer::SerializeToString(
    const std::string& sceneName,
    const std::vector<GameObject*>& gameObjects) {

    // ランタイム自動展開オブジェクト（IsTransient）や nullptr を事前に除外し、JSON末尾カンマ崩れを防止
    std::vector<GameObject*> serializableObjects;
    serializableObjects.reserve(gameObjects.size());
    for (GameObject* go : gameObjects) {
        if (go && !go->IsTransient()) {
            serializableObjects.push_back(go);
        }
    }

    std::ostringstream oss;
    oss << "{\n";
    oss << "  \"scene_name\": \"" << sceneName << "\",\n";
    oss << "  \"game_objects\": [\n";

    for (size_t i = 0; i < serializableObjects.size(); ++i) {
        GameObjectSerializer::SerializeGameObject(oss, serializableObjects[i], true, kSceneGameObjectIndentSpaces);
        if (i + 1 < serializableObjects.size()) {
            oss << ",";
        }
        oss << "\n";
    }

    oss << "  ]\n";
    oss << "}\n";
    return oss.str();
}

bool SceneSerializer::SaveScene(
    const std::string& filePath,
    const std::string& sceneName,
    const std::vector<std::unique_ptr<GameObject>>& gameObjects) {
    std::vector<GameObject*> rawList;
    rawList.reserve(gameObjects.size());
    for (const auto& go : gameObjects) {
        if (go) {
            rawList.push_back(go.get());
        }
    }
    return SaveScene(filePath, sceneName, rawList);
}

bool SceneSerializer::SaveScene(
    const std::string& filePath,
    const std::string& sceneName,
    const std::vector<GameObject*>& gameObjects) {

    std::filesystem::path path(filePath);
    if (path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }

    std::ofstream ofs(filePath);
    if (!ofs.is_open()) return false;

    ofs << SerializeToString(sceneName, gameObjects);
    return true;
}

bool SceneSerializer::LoadScene(
    const std::string& filePath,
    std::string& outSceneName,
    std::vector<std::unique_ptr<GameObject>>& outGameObjects) {

    if (!std::filesystem::exists(filePath)) return false;

    std::ifstream ifs(filePath);
    if (!ifs.is_open()) return false;

    std::stringstream ss;
    ss << ifs.rdbuf();
    return DeserializeFromString(ss.str(), outSceneName, outGameObjects);
}

bool SceneSerializer::DeserializeFromString(
    const std::string& json,
    std::string& outSceneName,
    std::vector<std::unique_ptr<GameObject>>& outGameObjects) {

    // 1. シーン名の抽出
    outSceneName = GameObjectSerializer::ExtractString(json, "scene_name", "Untitled");

    // 2. GameObjectブロックの抽出と復元
    const auto goBlocks = GameObjectSerializer::ExtractObjectsFromArray(json, "game_objects");
    outGameObjects.clear();
    outGameObjects.reserve(goBlocks.size());

    GameObjectSerializer::DeserializeOptions options{};
    options.generateNewUuid = false;
    options.autoPlayAudioOnLoad = false;
    options.defaultObjectName = "GameObject";

    for (const auto& goBlock : goBlocks) {
        if (auto go = GameObjectSerializer::DeserializeGameObject(goBlock, options)) {
            outGameObjects.push_back(std::move(go));
        }
    }

    // 3. 2パス目: スクリプト間・コンポーネント間の参照解決 (ResolveReferences)
    std::unordered_map<std::string, GameObject*> uuidMap;
    for (const auto& obj : outGameObjects) {
        if (obj) {
            uuidMap[obj->GetUUID()] = obj.get();
        }
    }

    for (const auto& obj : outGameObjects) {
        if (!obj) continue;
        for (const auto& comp : obj->GetComponents()) {
            if (auto* sc = dynamic_cast<ScriptComponent*>(comp.get())) {
                sc->ResolveReferences(uuidMap);
            }
        }
    }

    return true;
}

bool SceneSerializer::RunSelfTest() {
    constexpr Vector3 kTestPos = { 1.0f, 2.0f, 3.0f };
    constexpr Vector3 kTestRot = { 0.1f, 0.2f, 0.3f };
    constexpr Vector3 kTestScale = { 2.0f, 2.0f, 2.0f };
    constexpr Vector4 kTestMeshColor = { 1.0f, 0.5f, 0.2f, 1.0f };
    constexpr Vector3 kTestColliderSize = { 2.0f, 2.0f, 2.0f };
    constexpr float kTestAudioVolume = 0.75f;
    constexpr size_t kExpectedObjectCount = 1;
    constexpr size_t kExpectedComponentCount = 6;
    constexpr float kEpsilon = 0.001f;

    std::vector<std::unique_ptr<GameObject>> testObjects;
    auto go = std::make_unique<GameObject>("TestEntity");
    go->SetPosition(kTestPos);
    go->SetRotate(kTestRot);
    go->SetScale(kTestScale);

    auto* mr = go->AddComponent<MeshRendererComponent>();
    mr->SetMeshType(MeshRendererComponent::MeshType::Cube);
    mr->SetColor(kTestMeshColor);

    auto* bc = go->AddComponent<BoxColliderComponent>();
    bc->SetSize(kTestColliderSize);

    auto* as = go->AddComponent<AudioSourceComponent>();
    as->SetFilePath("resources/sounds/test.wav");
    as->SetVolume(kTestAudioVolume);

    auto* pe = go->AddComponent<GPUParticleComponent>();
    pe->SetEffectName("Hit");

    auto* tr2 = go->AddComponent<TextRenderer2DComponent>();
    tr2->SetText("SelfTest2D");
    tr2->SetScreenSpace(true);

    auto* tr3 = go->AddComponent<TextRenderer3DComponent>();
    tr3->SetText("SelfTest3D");
    tr3->SetBillboardMode(TextObject3D::BillboardMode::YAxisOnly);

    testObjects.push_back(std::move(go));

    const std::string testPath = "resources/Scenes/test_scene.json";
    if (!SaveScene(testPath, "TestScene", testObjects)) {
        return false;
    }

    testObjects.clear();

    std::string loadedSceneName;
    std::vector<std::unique_ptr<GameObject>> loadedObjects;
    if (!LoadScene(testPath, loadedSceneName, loadedObjects)) {
        return false;
    }

    bool isPassed = true;
    if (loadedSceneName != "TestScene") {
        isPassed = false;
    }
    if (loadedObjects.size() != kExpectedObjectCount) {
        isPassed = false;
    }
    if (isPassed && loadedObjects[0]->GetName() != "TestEntity") {
        isPassed = false;
    }
    if (isPassed && std::abs(loadedObjects[0]->GetPosition().x - kTestPos.x) > kEpsilon) {
        isPassed = false;
    }
    if (isPassed && std::abs(loadedObjects[0]->GetPosition().y - kTestPos.y) > kEpsilon) {
        isPassed = false;
    }
    if (isPassed && std::abs(loadedObjects[0]->GetPosition().z - kTestPos.z) > kEpsilon) {
        isPassed = false;
    }
    if (isPassed && loadedObjects[0]->GetComponents().size() != kExpectedComponentCount) {
        isPassed = false;
    }
    if (isPassed && !loadedObjects[0]->HasComponent<MeshRendererComponent>()) {
        isPassed = false;
    }
    if (isPassed && !loadedObjects[0]->HasComponent<BoxColliderComponent>()) {
        isPassed = false;
    }
    if (isPassed && !loadedObjects[0]->HasComponent<AudioSourceComponent>()) {
        isPassed = false;
    }
    if (isPassed && !loadedObjects[0]->HasComponent<GPUParticleComponent>()) {
        isPassed = false;
    }
    if (isPassed && !loadedObjects[0]->HasComponent<TextRenderer2DComponent>()) {
        isPassed = false;
    }
    if (isPassed && !loadedObjects[0]->HasComponent<TextRenderer3DComponent>()) {
        isPassed = false;
    }

    if (isPassed) {
        auto* loadedTr2 = loadedObjects[0]->GetComponent<TextRenderer2DComponent>();
        if (!loadedTr2 || loadedTr2->GetText() != "SelfTest2D" || !loadedTr2->IsScreenSpace()) {
            isPassed = false;
        }
        auto* loadedTr3 = loadedObjects[0]->GetComponent<TextRenderer3DComponent>();
        if (!loadedTr3 || loadedTr3->GetText() != "SelfTest3D" ||
            loadedTr3->GetBillboardMode() != TextObject3D::BillboardMode::YAxisOnly) {
            isPassed = false;
        }
    }

    std::error_code ec;
    std::filesystem::remove(testPath, ec);
    return isPassed;
}
