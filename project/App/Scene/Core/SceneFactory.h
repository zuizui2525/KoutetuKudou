#pragma once
#include "App/Scene/Core/AbstractSceneFactory.h"

/// <summary>
/// シーン名から具象シーンインスタンスを生成する標準ファクトリクラス
/// </summary>
class SceneFactory : public AbstractSceneFactory {
public:
    std::unique_ptr<IScene> CreateScene(const std::string& sceneName) override;
};
