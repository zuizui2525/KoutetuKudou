#pragma once
#include "Engine/Component/ScriptComponent.h"
#include <memory>
#include <string>

class SpriteObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// Titleシーン専用のディレクタースクリプト。
/// ホラー廃墟大通りの暗闇ライティング（サーチライト・スタートゲート照明・敵視線ライト）、
/// 段階的遠景靄、ゲートパーティクル、シネマティックカメラ、およびミニマルな 2D タイトルロゴ描画を管理します。
/// </summary>
class TitleDirectorScript : public ScriptComponent {
public:
    TitleDirectorScript();
    ~TitleDirectorScript() override;

    void Start() override;
    void OnUpdate() override;
    void OnLateUpdate() override;
    void Draw() override;
    void Draw2D() override;
    void OnDestroy() override;
    void OnInspectorGUI() override;

private:
    /// <summary>
    /// シーン終了・破棄時に動的ライト・ポストプロセス・距離フェードを安全に解除します。
    /// </summary>
    void CleanupSceneEffects();

    /// <summary>
    /// タイトルカメラの穏やかな呼吸スウェイおよびゲート注視アングルを更新します。
    /// </summary>
    void UpdateCameraMotion();

    /// <summary>
    /// 正面スタートゲートの門柱・敷居・アーチ・頂上ビーコンからエメラルド光粒を放出します。
    /// </summary>
    void EmitTitleGateParticles();

    /// <summary>
    /// 探索サーチライト・スタートゲートポイントライト・奥の敵赤眼スポットライトを LightManager へ登録します。
    /// </summary>
    void SubmitSceneLights();

    /// <summary>
    /// 2D タイトルロゴ・プロンプト・フェード幕の描画オブジェクトを初回のみ初期化します。
    /// </summary>
    void Init2DObjects();

    /// <summary>
    /// 枠組みのない空間直置きタイポグラフィでタイトルロゴ・開始プロンプトおよびフェード幕を描画します。
    /// </summary>
    void RenderTitleHUD();

private:
    float elapsedSec_ = 0.0f;
    float orbitPhase_ = 0.0f;
    float sceneFadeInAlpha_ = 1.0f;
    int emitFrameCounter_ = 0;
    bool isSceneActive_ = false;
    bool isTransitionRequested_ = false;
    bool is2DInitialized_ = false;
    std::string nextSceneName_ = "Game";

    // DirectX 2D タイトル描画パーツ（枠・箱なしのミニマル構成）
    std::unique_ptr<SpriteObject> sceneFadeSprite_;
    std::unique_ptr<TextObject2D> titleLogoShadowObj_;
    std::unique_ptr<TextObject2D> titleLogoTextObj_;
    std::unique_ptr<TextTextureGenerator> titleLogoTextGen_;
    std::unique_ptr<TextObject2D> promptShadowObj_;
    std::unique_ptr<TextObject2D> promptTextObj_;
    std::unique_ptr<TextTextureGenerator> promptTextGen_;
};
