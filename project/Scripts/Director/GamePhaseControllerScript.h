#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <string>

class RouteManagerScript;
class DrawRouteCameraScript;
class DrawRouteHudScript;
class CountdownDirectorScript;
class CombatHudScript;
class UpgradeHudScript;
class AreaClearCinematicScript;
class PlayerControllerScript;
class PlayerGhostVacuumScript;
class PlayerHealthScript;
class PlayerUpgradeScript;
class PlayerGunViewModelScript;
class EnemySpawnManagerScript;

/// <summary>
/// ゲーム全体の進行フェーズ（DrawRoute ⇔ Countdown ⇔ Play）、エリア切り替え、
/// 拘束状態・建物突入ダメージ、およびシーン遷移を統括するコアディレクタースクリプト
/// </summary>
class GamePhaseControllerScript : public ScriptComponent {
public:
    /// <summary>
    /// ゲーム本編の進行フェーズ種別
    /// </summary>
    enum class Phase {
        DrawRoute, // ルート手書きフェーズ
        Countdown, // 発進前カウントダウン演出フェーズ
        Play       // 走行戦闘フェーズ
    };

    GamePhaseControllerScript();
    ~GamePhaseControllerScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// ルート手書きフェーズ（DrawRoute）へ遷移します。
    /// カメラを見下ろし視点へ切り替え、照準UIを非表示にしてルート入力を待機します。
    /// </summary>
    void TransitionToDraw();

    /// <summary>
    /// カウントダウン演出フェーズ（Countdown）へ遷移します。
    /// 自機をスタート位置に配置してルートを確定し、CountdownDirectorScript による発進前カウントダウン（3・2・1・START!!）を開始します。
    /// </summary>
    void TransitionToCountdown();

    /// <summary>
    /// 走行・戦闘フェーズ（Play）へ遷移します。
    /// 発進SEを再生し、照準UIを表示して自動等速前進を開始します。
    /// </summary>
    void TransitionToPlay();

    /// <summary>
    /// 現在のゲーム進行フェーズを取得します。
    /// </summary>
    Phase GetCurrentPhase() const { return currentPhase_; }

    /// <summary>
    /// 現在のエリア番号（0始まり）を取得します。
    /// </summary>
    int GetCurrentArea() const { return currentArea_; }

    /// <summary>
    /// ステージの総エリア数を取得します。
    /// </summary>
    int GetMaxAreas() const { return kMaxAreas; }

    /// <summary>
    /// 現エリアでのルート走行距離（m）を取得します。
    /// </summary>
    float GetCurrentDistance() const { return currentDistance_; }

    /// <summary>
    /// シーン上でアクティブな GamePhaseControllerScript のインスタンスを取得します。
    /// </summary>
    static GamePhaseControllerScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// 自機の基準自動前進速度（m/frame）を取得します。
    /// </summary>
    float GetPlayerMoveSpeed() const { return playerMoveSpeed_; }

    /// <summary>
    /// 自機の基準自動前進速度（m/frame）を設定します。
    /// </summary>
    void SetPlayerMoveSpeed(float speed) { playerMoveSpeed_ = speed; }

    /// <summary>
    /// 拘束停止円トラップ発動時に呼び出し、指定秒数あいだ自機の自動走行を強制停止します。
    /// </summary>
    /// <param name="durationSeconds">拘束停止時間 (秒)</param>
    /// <param name="isRushActive">拘束連動エネミーラッシュが発生する場合は true</param>
    void TriggerRestraint(float durationSeconds, bool isRushActive = false);

    /// <summary>
    /// 現在の拘束停止状態を強制解除します。
    /// </summary>
    void ClearRestraint();

    /// <summary>
    /// 現在拘束停止トラップにより自機が停止中であるかを取得します。
    /// </summary>
    bool IsRestrained() const { return isRestrained_; }

    /// <summary>
    /// 現在の拘束中に連動エネミーラッシュが発生しているかを取得します。
    /// </summary>
    bool IsRestraintRushActive() const { return isRestraintRushActive_; }

    /// <summary>
    /// 拘束停止の残り時間（秒）を取得します。
    /// </summary>
    float GetRestraintRemainingSeconds() const;

    /// <summary>
    /// 拘束停止の残り割合（0.0〜1.0）を取得します。
    /// </summary>
    float GetRestraintRemainingRatio() const;

    /// <summary>
    /// 拘束警告UIのパルス演出用タイマー値を取得します。
    /// </summary>
    float GetRestraintPulseTimer() const { return restraintPulseTimer_; }

    /// <summary>
    /// 建物突入時の視界悪化スモーク用アルファ値（0.0〜kBuildingBlindMaxAlpha）を取得します。
    /// </summary>
    float GetBuildingBlindAlpha() const { return buildingBlindAlpha_; }

    /// <summary>
    /// 新エリア開始時の暗転黒フェードイン用アルファ値（0.0〜1.0）を取得します。
    /// </summary>
    float GetDrawPhaseFadeAlpha() const { return drawPhaseFadeAlpha_; }

    /// <summary>
    /// 現在レベルアップ時の3択アップグレード選択中（戦闘ポーズ中）であるかを取得します。
    /// </summary>
    bool IsLevelUpChoosing() const;

    /// <summary>
    /// レティクル（照準UI）の表示/非表示状態を切り替えます。
    /// </summary>
    /// <param name="visible">表示する場合 true</param>
    void SetReticleVisible(bool visible);

private:
    /// <summary>
    /// ディレクター配下およびプレイヤー関連コンポーネントの参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// ルート手書きフェーズ中のフェードイン更新および入力委譲を処理します。
    /// </summary>
    void UpdateDrawRoutePhase();

    /// <summary>
    /// 発進前カウントダウン演出フェーズの更新を CountdownDirectorScript へ委譲します。
    /// </summary>
    void UpdateCountdownPhase();

    /// <summary>
    /// 走行・戦闘フェーズ中の自機等速前進、拘束・建物突入判定、およびゴール到達判定を処理します。
    /// </summary>
    void UpdatePlayPhase();

    /// <summary>
    /// 現在のエリアのゴール到達時に、全エリア走破ならクリアシーンへ、未完了なら次エリアへ移行します。
    /// </summary>
    void HandleAreaClear();

    /// <summary>
    /// シーン上の残存するすべての敵キャラクターおよび弾丸オブジェクトを安全に削除します。
    /// </summary>
    void ClearAllEnemies();

private:
    // ゲーム進行・自機移動定数
    static constexpr int kMaxAreas = 4;
    static constexpr float kPlayerGroundYOffset = 0.72f;
    static constexpr float kDefaultPlayerMoveSpeed = 0.15f;
    static constexpr float kMinPlayerMoveSpeed = 0.01f;
    static constexpr float kMaxPlayerMoveSpeed = 2.0f;
    static constexpr float kBlackFadeSpeed = 0.025f;
    static constexpr float kFadeInSpeedMul = 1.5f;
    static inline const std::string kClearSceneName = "Clear";
    static inline const std::string kGameOverSceneName = "GameOver";
    static inline const std::string kReticleObjectName = "ReticleUI";

    // 建物突入時の視界悪化・継続ダメージ定数
    static constexpr float kBuildingBlindMaxAlpha = 0.88f;
    static constexpr float kBuildingBlindFadeInSpeed = 0.12f;
    static constexpr float kBuildingBlindFadeOutSpeed = 0.06f;
    static constexpr int kBuildingDamageInterval = 18;
    static constexpr int kBuildingDamageAmount = 1;
    static constexpr float kBuildingCollisionShakeIntensity = 0.08f;
    static constexpr float kBuildingCollisionShakeDuration = 0.15f;

    // 拘束停止トラップ制御定数
    static constexpr float kRestraintTargetFps = 60.0f;
    static constexpr float kRestraintLockShakeIntensity = 0.22f;
    static constexpr float kRestraintLockShakeDuration = 0.25f;
    static constexpr float kRestraintPulseSpeed = 0.14f;

    // 進行状態
    Phase currentPhase_ = Phase::DrawRoute;
    int currentArea_ = 0;
    float currentDistance_ = 0.0f;
    float playerMoveSpeed_ = kDefaultPlayerMoveSpeed;
    bool isSceneChanging_ = false;
    float drawPhaseFadeAlpha_ = 0.0f;

    // 建物突入ダメージ・スモーク状態
    float buildingBlindAlpha_ = 0.0f;
    int buildingDamageTimer_ = 0;

    // 拘束停止状態
    bool isRestrained_ = false;
    bool isRestraintRushActive_ = false;
    int restraintTimerFrames_ = 0;
    int restraintDurationFrames_ = 0;
    float restraintPulseTimer_ = 0.0f;

    // 依存コンポーネント参照
    RouteManagerScript* routeMgr_ = nullptr;
    DrawRouteCameraScript* drawRouteCam_ = nullptr;
    DrawRouteHudScript* drawRouteHud_ = nullptr;
    CountdownDirectorScript* countdownDirector_ = nullptr;
    CombatHudScript* combatHud_ = nullptr;
    UpgradeHudScript* upgradeHud_ = nullptr;
    AreaClearCinematicScript* areaClearCinematic_ = nullptr;
    PlayerControllerScript* playerScript_ = nullptr;
    PlayerGhostVacuumScript* playerGhostVacuumScript_ = nullptr;
    PlayerHealthScript* playerHealthScript_ = nullptr;
    PlayerUpgradeScript* playerUpgradeScript_ = nullptr;
    PlayerGunViewModelScript* playerGunViewModelScript_ = nullptr;
    EnemySpawnManagerScript* spawnMgr_ = nullptr;

    static inline GamePhaseControllerScript* sInstance_ = nullptr;
};
