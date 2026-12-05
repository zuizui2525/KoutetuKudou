#include "App/Load/ResourceLoader.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include "Engine/Graphics/Objects/3d/Model/ModelManager.h"
#include "Engine/Base/Log/Log.h"
#include <chrono>
#include <format>

namespace {
    // 起動時に事前ロードするエンジンの必須基盤アセット
    constexpr const char* kWhiteTexPath = "resources/Textures/white.png";
    constexpr const char* kLegacyWhiteKey = "white";

    constexpr const char* kSkyboxTexPath = "resources/Textures/skybox.dds";
    constexpr const char* kLegacySkyboxKey = "skyboxTex";

    constexpr const char* kCircleTexPath = "resources/Textures/circle.png";
    constexpr const char* kLegacyCircleKey = "circle";

    constexpr const char* kGradationLineTexPath = "resources/Textures/gradationLine.png";
    constexpr const char* kLegacyGradationLineKey = "gradationLine";

    constexpr const char* kReticleTexPath = "resources/Textures/reticle.png";
    constexpr const char* kLegacyReticleKey = "reticle";

    constexpr const char* kCubeModelPath = "resources/obj/cube/cube.obj";
    constexpr const char* kLegacyCubeKey = "cube";

    constexpr const char* kSkydomeModelPath = "resources/obj/skydome/skydome.obj";
    constexpr const char* kLegacySkydomeKey = "skydome";

    constexpr const char* kGunModelPath = "resources/obj/gun/gun.obj";
    constexpr const char* kLegacyGunKey = "gun";

    // ホラー背景・キャラクターテクスチャ（シーン読込時のフレーム落ち・白フォールバック防止のため事前ロード）
    constexpr const char* kHorrorTexturePaths[] = {
        "resources/Textures/Horror/horror_building_atlas.png",
        "resources/Textures/Horror/horror_road_asphalt.png",
        "resources/Textures/Horror/horror_night_sky.png",
        "resources/Textures/Horror/horror_gate_atlas.png",
        "resources/Textures/Horror/horror_enemy_armor.png"
    };

    constexpr const char* kStartGateModelPath = "resources/obj/horror/gates/start_gate.obj";
    constexpr const char* kGoalGateModelPath = "resources/obj/horror/gates/goal_gate.obj";

    constexpr int kBaseTextureCount = 5;
    constexpr int kHorrorTextureCount = static_cast<int>(sizeof(kHorrorTexturePaths) / sizeof(kHorrorTexturePaths[0]));
    constexpr int kEssentialTextureCount = kBaseTextureCount + kHorrorTextureCount;
    constexpr int kEssentialModelCount = 5;
}

void ResourceLoader::LoadAll() {
    Log::Write(L" ├─ [リソース最小限事前ロード開始] エンジン必須アセットの読み込みを開始します。");
    auto start = std::chrono::steady_clock::now();

    LoadTextures();
    LoadModels();

    auto end = std::chrono::steady_clock::now();
    float elapsed = std::chrono::duration<float>(end - start).count();

    Log::Write(std::format(L" ├─ [リソース最小限事前ロード完了] 必須テクスチャ: {}枚 | 必須モデル: {}個 | 所要時間: {:.4f}秒 (他アセットは動的オンデマンドロード)",
        kEssentialTextureCount, kEssentialModelCount, elapsed));
}

void ResourceLoader::LoadTextures() {
    TextureManager* texMgr = TextureResource::GetTextureManager();
    if (!texMgr) return;

    // エンジン基盤テクスチャ（フォールバック用・スカイボックス・標準パーティクル円形）を事前ロード
    texMgr->LoadTexture(kWhiteTexPath, kWhiteTexPath);
    texMgr->LoadTexture(kLegacyWhiteKey, kWhiteTexPath);

    texMgr->LoadTexture(kSkyboxTexPath, kSkyboxTexPath);
    texMgr->LoadTexture(kLegacySkyboxKey, kSkyboxTexPath);

    texMgr->LoadTexture(kCircleTexPath, kCircleTexPath);
    texMgr->LoadTexture(kLegacyCircleKey, kCircleTexPath);

    // 遷移直後・戦闘開始直後の同期ロードスパイクを防ぐため、常駐エフェクト＆照準テクスチャも事前ロード
    texMgr->LoadTexture(kGradationLineTexPath, kGradationLineTexPath);
    texMgr->LoadTexture(kLegacyGradationLineKey, kGradationLineTexPath);

    texMgr->LoadTexture(kReticleTexPath, kReticleTexPath);
    texMgr->LoadTexture(kLegacyReticleKey, kReticleTexPath);

    for (const char* horrorTexPath : kHorrorTexturePaths) {
        texMgr->LoadTexture(horrorTexPath, horrorTexPath);
    }
}

void ResourceLoader::LoadModels() {
    ModelManager* modelMgr = ModelResource::GetModelManager();
    if (!modelMgr) return;

    // 基本形状のデフォルトモデルのみ事前ロード
    modelMgr->LoadModel(kCubeModelPath, kCubeModelPath);
    modelMgr->LoadModel(kLegacyCubeKey, kCubeModelPath);

    // 天球モデルの事前ロード
    modelMgr->LoadModel(kSkydomeModelPath, kSkydomeModelPath);
    modelMgr->LoadModel(kLegacySkydomeKey, kSkydomeModelPath);

    // プレイヤー手持ち武器（Gun）モデルの事前ロード
    modelMgr->LoadModel(kGunModelPath, kGunModelPath);
    modelMgr->LoadModel(kLegacyGunKey, kGunModelPath);

    // スタート／ゴール 3Dゲートモデルの事前ロード
    modelMgr->LoadModel(kStartGateModelPath, kStartGateModelPath);
    modelMgr->LoadModel(kGoalGateModelPath, kGoalGateModelPath);
}
