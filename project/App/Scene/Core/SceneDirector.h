#pragma once
#include <vector>
#include <memory>
#include <string>
#include <typeinfo>

#include "Engine/Component/ScriptComponent.h"

class Scene;

/// <summary>
/// シーン専属の司令塔（Director）クラス
/// ゲームルール、フェーズ管理、スポーン等の機能スクリプトを束ねて統括する
/// （Sceneクラスの神クラス化を防止するための責務分離クラス）
/// </summary>
class SceneDirector {
public:
    explicit SceneDirector(Scene* ownerScene);
    virtual ~SceneDirector();

    /// <summary>
    /// 登録済み全ディレクタースクリプトの Awake / Start を実行します。
    /// </summary>
    void Initialize();

    /// <summary>
    /// 登録済み全ディレクタースクリプトの OnUpdate および遅延追加・削除キューを処理します。
    /// </summary>
    void Update();

    /// <summary>
    /// シーン内全 GameObject の更新完了後に、全ディレクタースクリプトの OnLateUpdate を実行します。
    /// </summary>
    void LateUpdate();

    /// <summary>
    /// 登録済み全ディレクタースクリプトの3D描画（Draw）を実行します。
    /// </summary>
    void Draw();

    /// <summary>
    /// 登録済み全ディレクタースクリプトの2D描画（Draw2D）を実行します。
    /// </summary>
    void Draw2D();

    /// <summary>
    /// 登録済み全ディレクタースクリプトのインスペクターUIを描画します。
    /// </summary>
    void DrawInspector();

    /// <summary>
    /// ディレクター配下へ管理スクリプトを追加します（更新中は遅延追加キューへ積まれます）。
    /// </summary>
    /// <param name="script">追加する管理スクリプト</param>
    /// <param name="callLifecycle">追加時に即座に Awake / Start を実行するか（シーン初期構築時は false で遅延一括初期化）</param>
    void AddScript(std::unique_ptr<ScriptComponent> script, bool callLifecycle = true);

    /// <summary>
    /// 指定インデックスの管理スクリプトを削除します（更新中は遅延削除キューへ積まれます）。
    /// </summary>
    void RemoveScriptByIndex(size_t index);

    /// <summary>
    /// 登録されているすべての管理スクリプト一覧を取得します。
    /// </summary>
    const std::vector<std::unique_ptr<ScriptComponent>>& GetScripts() const { return scripts_; }

    /// <summary>
    /// 指定した型の管理スクリプトを検索して取得します（見つからない場合は nullptr）。
    /// </summary>
    template <typename T>
    T* GetScript() const {
        for (const auto& script : scripts_) {
            if (auto* casted = dynamic_cast<T*>(script.get())) {
                return casted;
            }
        }
        return nullptr;
    }

    /// <summary>
    /// このディレクターが所属する親シーンを取得します。
    /// </summary>
    Scene* GetOwnerScene() const { return ownerScene_; }

private:
    Scene* ownerScene_ = nullptr;
    std::vector<std::unique_ptr<ScriptComponent>> scripts_;
    bool isUpdating_ = false;
    std::vector<std::unique_ptr<ScriptComponent>> pendingAddScripts_;
    std::vector<size_t> pendingRemoveIndices_;
};
