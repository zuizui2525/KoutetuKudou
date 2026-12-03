#pragma once
#include "Engine/Component/ScriptComponent.h"
#include <string>

/// <summary>
/// GameOverシーン専用のディレクタースクリプト。
/// 赤色クリアカラー・ビネット・TVノイズのポストプロセス演出および SPACE／クリックによるタイトル遷移を管理します。
/// </summary>
class GameOverDirectorScript : public ScriptComponent {
public:
    GameOverDirectorScript();
    ~GameOverDirectorScript() override;

    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

private:
    std::string nextSceneName_ = "Title";
    float tvNoiseStrength_ = 0.1f;
};
