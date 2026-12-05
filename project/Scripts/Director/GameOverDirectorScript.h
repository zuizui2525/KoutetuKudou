#pragma once
#include "Engine/Component/ScriptComponent.h"
#include <memory>
#include <string>

class SpriteObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// GameOverシーン専用のディレクタースクリプト。
/// 暗闇廃墟で大破した傾き視点カメラ、不規則に明滅する故障フラッシュライト、
/// 包囲敵の赤・紫視線スポットライト、深紅暗闇靄＆脈動 TV ノイズ、
/// 故障スパーク、および枠なし 2D 敗北表示（R 即リトライ／タイトル復帰）を管理します。
/// </summary>
class GameOverDirectorScript : public ScriptComponent {
public:
    GameOverDirectorScript();
    ~GameOverDirectorScript() override;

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
    /// 路上に倒れた大破機体の傾きカメラと微細なノイズ揺れを更新します。
    /// </summary>
    void UpdateCameraMotion();

    /// <summary>
    /// 手前大破箇所からの断続的なショートスパークおよび微かな残光ウィスプを放出します。
    /// </summary>
    void EmitWreckageParticles();

    /// <summary>
    /// 明滅故障フラッシュライト・赤色警告灯・包囲敵 4 体の視線スポットライトを登録します。
    /// </summary>
    void SubmitSceneLights();

    /// <summary>
    /// ミニマル 2D ゲームオーバー表示用の描画オブジェクトを初回のみ初期化します。
    /// </summary>
    void Init2DObjects();

    /// <summary>
    /// 枠組みのない空間直置きタイポグラフィで敗北見出し・操作案内およびフェード幕を描画します。
    /// </summary>
    void RenderGameOverHUD();

private:
    float elapsedSec_ = 0.0f;
    float sceneFadeInAlpha_ = 1.0f;
    float tvNoiseStrength_ = 0.09f;
    int emitFrameCounter_ = 0;
    int nextSparkFrame_ = 0;
    bool isSceneActive_ = false;
    bool isTransitionRequested_ = false;
    bool is2DInitialized_ = false;
    std::string nextSceneName_ = "Title";
    std::string retrySceneName_ = "Game";

    // DirectX 2D ミニマル敗北表示パーツ（枠・箱・装飾線なし）
    std::unique_ptr<SpriteObject> sceneFadeSprite_;
    std::unique_ptr<TextObject2D> titleShadowObj_;
    std::unique_ptr<TextObject2D> titleTextObj_;
    std::unique_ptr<TextTextureGenerator> titleTextGen_;
    std::unique_ptr<TextObject2D> promptShadowObj_;
    std::unique_ptr<TextObject2D> promptTextObj_;
    std::unique_ptr<TextTextureGenerator> promptTextGen_;
};
