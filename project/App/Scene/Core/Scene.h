#pragma once
#include "App/Scene/Core/IScene.h"
#include "App/Scene/Core/SceneDirector.h"
#include <memory>
#include <string>
#include <vector>

class PostProcess;
class CameraManager;
class GameObject;

/// <summary>
/// Unity/Unreal Engine スタイルの標準シーンクラス
/// ワールド空間のオブジェクト群を管理し、専属の SceneDirector を統括する
/// </summary>
class Scene : public IScene {
public:
    explicit Scene(const std::string& sceneName);
    ~Scene() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Draw2D() override;
    void ImGuiControl() override;

    /// <summary>
    /// 新しい GameObject を生成してシーンへ登録し、生ポインタを返します。
    /// </summary>
    GameObject* CreateGameObject(const std::string& name = "GameObject");
    void AddGameObject(std::unique_ptr<GameObject> gameObject) override;
    void DestroyGameObject(GameObject* gameObject) override;
    std::unique_ptr<GameObject> DetachGameObject(GameObject* gameObject) override;

    /// <summary>
    /// シーンに所属するすべての GameObject 配列を取得します。
    /// </summary>
    const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const { return gameObjects_; }

    /// <summary>
    /// このシーンの識別名を取得します。
    /// </summary>
    const std::string& GetSceneName() const { return sceneName_; }

    /// <summary>
    /// シーン専属ディレクター（SceneDirector）を取得します。
    /// </summary>
    SceneDirector* GetDirector() const { return director_.get(); }

    /// <summary>
    /// シーン専属ディレクター（SceneDirector）を設定します。
    /// </summary>
    void SetDirector(std::unique_ptr<SceneDirector> director) { director_ = std::move(director); }

private:
    std::string sceneName_;

    // 基本システムリソース
    CameraManager* cameraMgr_ = nullptr;
    PostProcess* postProcess_ = nullptr;

    // シーン専属ディレクター
    std::unique_ptr<SceneDirector> director_;

    // シーン所属の GameObject 配列
    std::vector<std::unique_ptr<GameObject>> gameObjects_;

    // 動的追加・破棄の遅延キュー
    bool isUpdating_ = false;
    std::vector<std::unique_ptr<GameObject>> pendingAddObjects_;
    std::vector<GameObject*> pendingDestroyObjects_;
};

// 互換性のためのエイリアス
using GenericScene = Scene;
