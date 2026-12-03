#pragma once
#include "Engine/Component/ScriptComponent.h"
#include <memory>
#include <string>

class Skybox;

/// <summary>
/// Titleシーン専用のディレクタースクリプト。
/// 輪郭線・ビネットのポストプロセス有効化、背景 Skybox の描画、および SPACE／クリックによる本編遷移を管理します。
/// </summary>
class TitleDirectorScript : public ScriptComponent {
public:
    TitleDirectorScript();
    ~TitleDirectorScript() override;

    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void OnInspectorGUI() override;

private:
    std::unique_ptr<Skybox> skybox_;
    std::string nextSceneName_ = "Game";
};
