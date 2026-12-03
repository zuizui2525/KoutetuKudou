#pragma once
#include <memory>
#include "Engine/Component/GameObject.h"

/// <summary>
/// すべてのシーンクラスが実装する基底インターフェース
/// </summary>
class IScene {
public:
    virtual ~IScene() = default;

    /// <summary>
    /// シーンの初期化（リソース読込やオブジェクト構築）を実行します。
    /// </summary>
    virtual void Initialize() = 0;

    /// <summary>
    /// 毎フレームのシーン更新処理を実行します。
    /// </summary>
    virtual void Update() = 0;

    /// <summary>
    /// 毎フレームの3D描画コマンドを発行します。
    /// </summary>
    virtual void Draw() = 0;

    /// <summary>
    /// 毎フレームの2D/UI描画コマンドを発行します（ポストプロセス適用後の最終描画）。
    /// </summary>
    virtual void Draw2D() {}

    /// <summary>
    /// シーン固有のデバッグUI（ImGui）を描画します。
    /// </summary>
    virtual void ImGuiControl() = 0;

    /// <summary>
    /// シーンへ GameObject の所有権を追加登録します（Undo/Redo・動的生成用）。
    /// </summary>
    virtual void AddGameObject(std::unique_ptr<GameObject> gameObject) {}

    /// <summary>
    /// 指定された GameObject をシーンから破棄（または破棄予約）します。
    /// </summary>
    virtual void DestroyGameObject(GameObject* gameObject) {}

    /// <summary>
    /// 指定された GameObject を破棄せず所有権を切り離して返却します（Undo/Redo用）。
    /// </summary>
    virtual std::unique_ptr<GameObject> DetachGameObject(GameObject* gameObject) { return nullptr; }
};
