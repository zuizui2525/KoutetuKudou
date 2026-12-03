#pragma once
#include <memory>
#include <string>
#include "App/Scene/Core/IScene.h"
#include "App/Scene/Core/AbstractSceneFactory.h"
#include "Engine/Graphics/Objects/3d/Frustum/CameraFrustumObject.h"
#include "Engine/Graphics/Objects/3d/LightGizmo/LightGizmoObject.h"

class PostProcess;

/// <summary>
/// シーンのライフサイクル・画面遷移・プレハブ実体化を統括するシングルトンマネージャ。
/// AbstractSceneFactory 経由でシーンを生成し、具象シーンクラスへの直接依存を排除しています。
/// </summary>
class SceneManager {
public:
    /// <summary>
    /// SceneManager のシングルトンインスタンスを取得します。
    /// </summary>
    static SceneManager* GetInstance();

    /// <summary>
    /// デバッグ用ギズモモデルやトランジション管理等の初期セットアップを実行します。
    /// </summary>
    void Initialize();

    /// <summary>
    /// 現在のシーンおよび保留中のシーン遷移を更新します。
    /// </summary>
    void Update();

    /// <summary>
    /// 現在のシーンの3D描画およびエディタ用ギズモ描画を実行します。
    /// </summary>
    void Draw();

    /// <summary>
    /// 現在のシーンの2D/UI描画を実行します。
    /// </summary>
    void Draw2D();

    /// <summary>
    /// 現在のシーンのImGuiデバッグUIを描画します。
    /// </summary>
    void ImGuiControl();

    /// <summary>
    /// 予約されたシーン遷移（nextSceneName_）が存在する場合に即座に実行します（ポーズ中でも実行可能）。
    /// </summary>
    /// <returns>シーン遷移が実行された場合は true</returns>
    bool ProcessPendingSceneChange();

    /// <summary>
    /// シーン遷移およびシーン内演出で使用する PostProcess 参照を設定します。
    /// </summary>
    void SetPostProcess(PostProcess* postProcess);

    /// <summary>
    /// 現在設定されている PostProcess 参照を取得します。
    /// </summary>
    PostProcess* GetPostProcess() const { return postProcess_; }

    /// <summary>
    /// 次のシーンへの遷移を要求します（トランジション演出対応）。
    /// </summary>
    /// <param name="sceneName">遷移先シーン名</param>
    /// <param name="useTransition">画面切り替えトランジションを適用するかどうか</param>
    void ChangeScene(const std::string& sceneName, bool useTransition = true);

    /// <summary>
    /// トランジション演出を挟まず即座に指定シーンへ切り替えます。
    /// </summary>
    void ChangeSceneImmediate(const std::string& sceneName);

    /// <summary>
    /// デバッグビルド時の起動シーン名を取得します（設定ファイルから読込、未設定時はデフォルト）。
    /// </summary>
    std::string GetDebugStartupSceneName();

    /// <summary>
    /// デバッグビルド時の起動シーン名を設定ファイルへ保存します。
    /// </summary>
    void SetDebugStartupSceneName(const std::string& sceneName);

    /// <summary>
    /// リリースビルド時の本番開始シーン名を取得します（設定ファイルから読込、未設定時はデフォルト）。
    /// </summary>
    std::string GetReleaseStartupSceneName();

    /// <summary>
    /// リリースビルド時の本番開始シーン名を設定ファイルへ保存します。
    /// </summary>
    void SetReleaseStartupSceneName(const std::string& sceneName);

    /// <summary>
    /// シーン生成に使用するファクトリ（AbstractSceneFactory）を設定します（アプリ起動時に1回設定）。
    /// </summary>
    void SetSceneFactory(AbstractSceneFactory* factory) {
        sceneFactory_ = factory;
    }

    /// <summary>
    /// 現在ロードされているシーンおよびデバッグ表示リソースを破棄します。
    /// </summary>
    void ClearCurrentScene();

    /// <summary>
    /// 現在実行中のシーン名を取得します。
    /// </summary>
    const std::string& GetCurrentSceneName() const { return currentSceneName_; }

    /// <summary>
    /// 現在実行中のシーンインターフェースを取得します。
    /// </summary>
    IScene* GetCurrentScene() const { return currentScene_.get(); }

    /// <summary>
    /// プレハブから新しい GameObject を動的に実体化し、現在のシーンへ追加します。
    /// </summary>
    /// <param name="prefabName">プレハブ名（例: "Bullet", "Enemy"）</param>
    /// <param name="position">初期配置座標</param>
    /// <param name="rotation">初期回転角</param>
    /// <returns>生成された GameObject の生ポインタ（失敗時は nullptr）</returns>
    GameObject* Instantiate(
        const std::string& prefabName,
        const Vector3& position = { 0.0f, 0.0f, 0.0f },
        const Vector3& rotation = { 0.0f, 0.0f, 0.0f }
    );

    /// <summary>
    /// 指定された GameObject を安全に現在のシーンから破棄予約します。
    /// </summary>
    /// <param name="obj">破棄対象の GameObject</param>
    void Destroy(GameObject* obj);

private:
    SceneManager() = default;
    ~SceneManager() = default;
    SceneManager(const SceneManager&) = delete;
    SceneManager& operator=(const SceneManager&) = delete;

    // 現在使用中の工場へのポインタ
    AbstractSceneFactory* sceneFactory_ = nullptr;

    std::unique_ptr<IScene> currentScene_ = nullptr;
    std::unique_ptr<IScene> nextScene_ = nullptr;
    std::string currentSceneName_ = "None";
    std::string nextSceneName_ = "";

    PostProcess* postProcess_ = nullptr;

    // デバッグ用表示モデル（リーク対策としてメンバ変数で管理）
    std::unique_ptr<CameraFrustumObject> dbgCameraModel_ = nullptr;
    std::unique_ptr<LightGizmoObject> dbgLightModel_ = nullptr;
};
