#pragma once
#include "Engine/Component/ScriptComponent.h"
#include <memory>
#include <string>

class SpriteObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// Clearシーン専用のディレクタースクリプト。
/// 暗闇の廃墟を突破してゴールゲートへ生還した余韻を描く希望ライト・緩やかな夜明け靄・
/// 上昇光粒＆控えめな祝砲スパーク・シネマティックカメラ・枠なし 2D クリア表示を管理します。
/// </summary>
class ClearDirectorScript : public ScriptComponent {
public:
    ClearDirectorScript();
    ~ClearDirectorScript() override;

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
    /// ゴールゲートを仰ぎ見る穏やかなシネマティックカメラを更新します。
    /// </summary>
    void UpdateCameraMotion();

    /// <summary>
    /// ゴールゲート門柱・頂上鉄塔・敷居からの上昇光粒および夜空の控えめな祝砲スパークを放出します。
    /// </summary>
    void EmitVictoryParticles();

    /// <summary>
    /// ゴールゲートの解放ライト（エメラルド／ゴールド）および希望の蒼白スポットライトを登録します。
    /// </summary>
    void SubmitSceneLights();

    /// <summary>
    /// ミニマル 2D クリア表示用の描画オブジェクトを初回のみ初期化します。
    /// </summary>
    void Init2DObjects();

    /// <summary>
    /// 枠組みのない空間直置きタイポグラフィでクリア見出し・操作案内およびフェード幕を描画します。
    /// </summary>
    void RenderVictoryHUD();

private:
    float elapsedSec_ = 0.0f;
    float orbitPhase_ = 0.0f;
    float sceneFadeInAlpha_ = 1.0f;
    int emitFrameCounter_ = 0;
    int nextSparkFrame_ = 0;
    bool isSceneActive_ = false;
    bool isTransitionRequested_ = false;
    bool is2DInitialized_ = false;
    std::string nextSceneName_ = "Title";
    std::string retrySceneName_ = "Game";

    // DirectX 2D ミニマルクリア表示パーツ（枠・箱・装飾線なし）
    std::unique_ptr<SpriteObject> sceneFadeSprite_;
    std::unique_ptr<TextObject2D> titleShadowObj_;
    std::unique_ptr<TextObject2D> titleTextObj_;
    std::unique_ptr<TextTextureGenerator> titleTextGen_;
    std::unique_ptr<TextObject2D> promptShadowObj_;
    std::unique_ptr<TextObject2D> promptTextObj_;
    std::unique_ptr<TextTextureGenerator> promptTextGen_;
};
