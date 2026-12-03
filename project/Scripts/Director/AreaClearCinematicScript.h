#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>

class PlayerControllerScript;
class SpriteObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// エリアクリア時の4幕シネマティック演出
/// （第1幕: カメラ背後回り込み → 第2幕: 自機ロケット上昇＆祝砲スパーク → 第3幕: 自機消滅＆AREA CLEAR降下バウンド → 第4幕: 黒暗転フェードアウト）
/// を担当するスクリプトコンポーネント
/// </summary>
class AreaClearCinematicScript : public ScriptComponent {
public:
    AreaClearCinematicScript();
    ~AreaClearCinematicScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// シーン上でアクティブな AreaClearCinematicScript のインスタンスを取得します。
    /// </summary>
    static AreaClearCinematicScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// ゴール到達時に呼び出し、4幕エリアクリア演出を開始します。
    /// </summary>
    void StartCinematic(
        PlayerControllerScript* playerScript,
        const Vector3& goalPlayerPos,
        const Vector3& goalPlayerDir,
        int currentArea,
        int maxAreas,
        float fallbackMoveSpeed);

    /// <summary>
    /// 演出を1フレーム進行させます。全幕完了（画面完全暗転）時に true を返します。
    /// </summary>
    bool UpdateCinematic();

    /// <summary>
    /// 次エリア遷移時に演出状態・フラッシュ・黒フェードをリセットします。
    /// </summary>
    void Reset();

    /// <summary>
    /// エリアクリア演出が現在再生中であるかを取得します。
    /// </summary>
    bool IsClearing() const { return isClearing_; }

    /// <summary>
    /// シネマティック演出中の現在カメラワールド座標を取得します。
    /// </summary>
    const Vector3& GetCameraPosition() const { return currentCamPos_; }

    /// <summary>
    /// シネマティック演出中の現在カメラ回転角（オイラー角・rad）を取得します。
    /// </summary>
    const Vector3& GetCameraRotation() const { return currentCamRot_; }

private:
    void Ensure2DObjects();

private:
    // 4幕シネマティック演出タイムライン＆挙動定数 (マジックナンバー排除)
    static constexpr int kAreaClearDuration = 245;             // 演出総フレーム数 (約4.1秒)
    static constexpr int kCameraPullBackDuration = 55;         // 第1幕: カメラ背後引き・回り込みフレーム数 (約0.9秒)
    static constexpr int kPlayerRocketStartFrame = 55;         // 第2幕: 自機打ち上げ開始フレーム
    static constexpr int kPlayerRocketDuration = 65;           // 第2幕: 自機打ち上げ所要フレーム数 (約1.1秒)
    static constexpr int kTextDropStartFrame = 125;            // 第3幕: 「AREA CLEAR」文字降下開始フレーム
    static constexpr int kTextDropDuration = 35;               // 第3幕: 文字降下・バウンド所要フレーム数
    static constexpr int kFadeOutStartFrame = 200;             // 第4幕: 黒フェードアウト開始フレーム

    static constexpr float kPlayerGroundYOffset = 0.72f;       // 自機接地高さオフセット (m)
    static constexpr float kPlayerFlyForwardDist = 16.0f;      // 上空打ち上げ時の前方前進距離 (m)
    static constexpr float kPlayerFlyMaxHeight = 28.0f;        // 上空打ち上げ到達高度 (m)
    static constexpr float kSendoffCamBackDist = 5.2f;         // 自機後方へのカメラ配置距離 (m)
    static constexpr float kSendoffCamHeight = 1.1f;           // 見送りカメラの基準高さ (m)
    static constexpr float kSendoffCamSideOffset = 0.6f;       // 右肩越しに自機を捉える横オフセット (m)
    static constexpr float kAreaClearSlowSpeedRatio = 0.20f;   // 第1幕スローモーション走行速度比率
    static constexpr float kSlowSpeedEndReduction = 0.50f;     // 第1幕終端への追加減速率
    static constexpr float kLookForwardInitialOffset = 1.5f;   // 第1幕開始時の前方注視オフセット (m)
    static constexpr float kLookPlayerBackHeight = 0.35f;      // 第1幕注視点の自機背中高さ補正 (m)

    // 祝砲・ブースターエフェクト定数
    static constexpr int kRocketSparkIntervalFrames = 6;       // 上昇中ブースタースパーク噴射間隔 (F)
    static constexpr float kRocketSparkOffsetY = 1.2f;         // ブースタースパーク足元オフセット (m)
    static constexpr int kRocketSparkCount = 600;              // ブースタースパーク粒子数
    static constexpr float kGoalSparkOffsetX = 4.5f;           // ゴール祝砲スパーク左右オフセット (m)
    static constexpr float kGoalSparkOffsetY = 2.5f;           // ゴール祝砲スパーク高さオフセット (m)
    static constexpr float kGoalSparkOffsetZ = 6.0f;           // ゴール祝砲スパーク前方オフセット (m)
    static constexpr int kGoalSparkCount = 1500;               // ゴール祝砲スパーク粒子数

    // フラッシュ・バナー・フェード定数
    static constexpr float kInitialFlashAlpha = 0.25f;         // ゴール通過時の祝福ゴールドフラッシュ初期アルファ
    static constexpr float kFlashFadeSpeed = 2.0f;             // ゴールドフラッシュ減衰速度 (/秒)
    static constexpr float kBlackFadeSpeed = 0.025f;           // 暗転フェード速度 (/frame)
    static constexpr float kMinVisibleAlpha = 0.005f;          // オーバーレイ描画を行う最小アルファ閾値
    static constexpr float kBannerDropStartY = -180.0f;        // バナー降下開始Y座標 (画面外上部)
    static constexpr float kBannerTargetYRatio = 0.38f;        // バナー着地目標Y比率 (画面高さの38%)
    static constexpr float kBannerWidth = 620.0f;              // エリアクリアバナー幅 (px)
    static constexpr float kBannerHeight = 130.0f;             // エリアクリアバナー高さ (px)
    static constexpr float kDropLandThreshold = 0.70f;         // 降下完了・バウンド開始比率
    static constexpr float kBounceDurationRatio = 0.30f;       // バウンド区間比率
    static constexpr float kBounceAmplitudePx = 18.0f;         // バウンド最大跳ね幅 (px)
    static constexpr float kMainTextFontSize = 44.0f;          // メインタイトル文字サイズ
    static constexpr int kMainTextAlignment = 2;               // メインタイトル文字揃え (0: 左, 1: 中央, 2: 右)
    static constexpr float kMainTextTopPadding = 16.0f;        // バナー上端からの余白 (px)
    static constexpr float kSubTextFontSize = 16.0f;           // サブテキスト文字サイズ
    static constexpr int kSubTextAlignment = 1;                // サブテキスト文字揃え (0: 左, 1: 中央, 2: 右)
    static constexpr float kSubTextBottomPadding = 16.0f;      // バナー下端からの余白 (px)
    static constexpr float kSubTextBlinkFreq = 12.0f;          // サブテキスト点滅周波数
    static constexpr float kSubTextBlinkBase = 0.65f;          // サブテキスト点滅基準アルファ
    static constexpr float kSubTextBlinkAmp = 0.35f;           // サブテキスト点滅振幅

    // 状態メンバ変数
    static AreaClearCinematicScript* sInstance_;
    PlayerControllerScript* playerScript_ = nullptr;
    bool isClearing_ = false;
    int timer_ = 0;
    int currentArea_ = 0;
    int maxAreas_ = 4;
    float fallbackMoveSpeed_ = 0.15f;
    float flashAlpha_ = 0.0f;
    float blackFadeAlpha_ = 0.0f;

    Vector3 goalPlayerPos_{};
    Vector3 goalPlayerDir_{};
    Vector3 sendoffCamPos_{};
    Vector3 initialCamPos_{};
    Vector3 currentCamPos_{};
    Vector3 currentCamRot_{};

    // DirectX 12 2D描画オブジェクト
    bool is2DInitialized_ = false;
    std::unique_ptr<SpriteObject> flashSprite_;
    std::unique_ptr<SpriteObject> bannerSprite_;
    std::unique_ptr<TextObject2D> mainTextObj_;
    std::unique_ptr<TextTextureGenerator> mainTextGen_;
    std::unique_ptr<TextObject2D> subTextObj_;
    std::unique_ptr<TextTextureGenerator> subTextGen_;
    std::unique_ptr<SpriteObject> blackFadeSprite_;
};
