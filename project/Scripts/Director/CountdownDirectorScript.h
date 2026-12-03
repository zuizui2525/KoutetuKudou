#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Audio/AudioStructs.h"
#include <memory>
#include <string>

class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// 発進前カウントダウン演出（3, 2, 1, START!!）、パルス拡縮・フェード2D描画、
/// および発進・通知関連SE（ビープ音・スタート信号音・エンジンブースト音）を担当するスクリプトコンポーネント
/// </summary>
class CountdownDirectorScript : public ScriptComponent {
public:
    CountdownDirectorScript();
    ~CountdownDirectorScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// シーン上でアクティブな CountdownDirectorScript のインスタンスを取得します。
    /// </summary>
    static CountdownDirectorScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// 発進前カウントダウン演出を開始します。
    /// </summary>
    void StartCountdown();

    /// <summary>
    /// カウントダウン演出をリセットし非アクティブ化します。
    /// </summary>
    void Reset();

    /// <summary>
    /// カウントダウンを1フレーム進行させます。完了時に true を返します。
    /// </summary>
    bool UpdateCountdown();

    /// <summary>
    /// カウントダウン演出が現在アクティブであるかを取得します。
    /// </summary>
    bool IsActive() const { return isActive_; }

    /// <summary>
    /// カウントダウン演出の残り時間（秒）を取得します。
    /// </summary>
    float GetRemainingTime() const { return countdownTimer_; }

    /// <summary>
    /// カウントダウン用ビープ音SEを再生します（初回呼び出し時に自動ロード）。
    /// </summary>
    void PlayBeepSe(float volume = kDefaultBeepVolume);

    /// <summary>
    /// 発進シグナル音SEを再生します（初回呼び出し時に自動ロード）。
    /// </summary>
    void PlayStartSignalSe(float volume = kDefaultStartSignalVolume);

    /// <summary>
    /// エンジンブースト発進音SEを再生します（初回呼び出し時に自動ロード）。
    /// </summary>
    void PlayEngineBoostSe(float volume = kDefaultEngineBoostVolume);

private:
    void EnsureSoundsLoaded();
    void Ensure2DObjects();

private:
    // カウントダウン演出・タイミング定数 (マジックナンバー排除)
    static constexpr float kCountdownDuration = 3.5f;         // カウントダウン総秒数
    static constexpr float kStartThreshold = 0.8f;            // 「START!!」表示区間秒数
    static constexpr float kFadeThreshold = 0.18f;            // 秒数終盤のフェードアウト区間秒数
    static constexpr float kDeltaTime = 1.0f / 60.0f;         // 1フレーム時間 (秒)
    static constexpr float kPulseMaxScale = 1.35f;            // 数字パルス最大拡大率
    static constexpr float kPulseDecayRate = 7.0f;            // パルス減衰速度
    static constexpr float kFlashInitialAlpha = 0.85f;        // START!!時の発進白フラッシュ初期アルファ
    static constexpr int kInitialCountdownSec = -1;           // 未発火状態を示す秒数センチネル
    static constexpr int kStartCountdownSec = 0;              // START!!発火済みを示す秒数センチネル

    // 2Dテキストレイアウト・装飾定数
    static constexpr float kNumberFontSize = 130.0f;          // カウント数字（3, 2, 1）フォントサイズ
    static constexpr float kStartFontSize = 95.0f;            // 「START!!」フォントサイズ
    static constexpr float kSubFontSize = 22.0f;              // サブテキストフォントサイズ
    static constexpr float kMainOutlineWidth = 6.0f;          // メインテキスト縁取り幅
    static constexpr float kSubOutlineWidth = 3.5f;           // サブテキスト縁取り幅
    static constexpr int kTextAlignCenter = 1;                // テキスト中央揃え指定 (0: 左, 1: 中央, 2: 右)
    static constexpr float kMainTextCenterYRatio = 0.58f;     // メインテキスト中央配置Y補正比率
    static constexpr float kSubTextGapY = 8.0f;               // メインテキストとサブテキストの間隔 (px)

    // 効果音 (SE) 定数
    static inline const std::string kSeCountdownBeepPath = "resources/Sounds/countdown_beep.wav";
    static inline const std::string kSeStartSignalPath = "resources/Sounds/start_signal.wav";
    static inline const std::string kSeEngineBoostPath = "resources/Sounds/engine_boost.wav";
    static constexpr float kDefaultBeepVolume = 0.80f;
    static constexpr float kDefaultStartSignalVolume = 0.95f;
    static constexpr float kDefaultEngineBoostVolume = 0.85f;

    // 状態メンバ変数
    static CountdownDirectorScript* sInstance_;
    bool isActive_ = false;
    float countdownTimer_ = 0.0f;
    int lastCountdownSec_ = kInitialCountdownSec;
    float pulseTimer_ = 0.0f;

    // 効果音 (SE) データ
    SoundData seCountdownBeep_{};
    SoundData seStartSignal_{};
    SoundData seEngineBoost_{};
    bool isSeLoaded_ = false;

    // DirectX 12 2Dテキスト描画オブジェクト
    bool is2DInitialized_ = false;
    std::unique_ptr<TextObject2D> mainTextObj_;
    std::unique_ptr<TextTextureGenerator> mainTextGen_;
    std::unique_ptr<TextObject2D> subTextObj_;
    std::unique_ptr<TextTextureGenerator> subTextGen_;
    std::string lastRenderedMainText_;
    std::string lastRenderedSubText_;
    float cachedMainTextWidth_ = 0.0f;
    float cachedMainTextHeight_ = 0.0f;
    float cachedSubTextWidth_ = 0.0f;
    float cachedSubTextHeight_ = 0.0f;
};
