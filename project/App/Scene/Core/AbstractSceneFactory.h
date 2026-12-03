#pragma once
#include <memory>
#include <string>
#include "App/Scene/Core/IScene.h"

/// <summary>
/// シーン生成のための抽象ファクトリインターフェース。
/// SceneManager が具象シーンクラスへ直接依存せずにシーンを生成できるようにします。
/// </summary>
class AbstractSceneFactory {
public:
    virtual ~AbstractSceneFactory() = default;

    /// <summary>
    /// 指定された識別子（シーン名）に対応するシーンインスタンスを生成します。
    /// </summary>
    /// <param name="sceneName">生成したいシーン名</param>
    /// <returns>生成されたシーンのユニークポインタ</returns>
    virtual std::unique_ptr<IScene> CreateScene(const std::string& sceneName) = 0;
};
