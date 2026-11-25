#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>
#include <memory>

class FlatRingObject;
class Ring2DObject;
class PlayerControllerScript;
class PlayerHealthScript;
class PlayerUpgradeScript;
class PlayerWeaponScript;
class PlayerGunViewModelScript;

/// <summary>
/// 右クリック長押しによる幽霊吸引（Ghost Vacuum）、連続吸収コンボ、
/// 3D吸引ボルテックスリングおよび2Dサクションレティクルリング描画を担当するスクリプトコンポーネント
/// </summary>
class PlayerGhostVacuumScript : public ScriptComponent {
public:
    PlayerGhostVacuumScript();
    ~PlayerGhostVacuumScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 現在右クリック長押しによる幽霊吸引（Ghost Vacuum）を実行中かを取得します。
    /// </summary>
    bool IsVacuuming() const { return isVacuuming_; }

    /// <summary>
    /// 現在1体以上の幽霊を吸引捕捉中であるかを取得します。
    /// </summary>
    bool IsCapturingGhost() const { return isCapturingGhost_; }

    /// <summary>
    /// 吸引ボルテックスアニメーションの現在位相（0.0〜1.0）を取得します。
    /// </summary>
    float GetVacuumAnimPhase() const { return vacuumAnimPhase_; }

    /// <summary>
    /// これまでに吸引・成仏させた幽霊の累計数を取得します。
    /// </summary>
    int GetAbsorbedGhostCount() const { return absorbedGhostCount_; }

    /// <summary>
    /// ビル群や床の不透明描画完了後（GamePhaseControllerScript::Draw）に呼び出し、
    /// 半透明3D吸引ボルテックスリングを深度バッファと正しく合成して描画します。
    /// </summary>
    void DrawVacuumVortex3D();

private:
    /// <summary>
    /// 幽霊吸引（Ghost Vacuum）用3D/2Dビジュアルオブジェクトを遅延初期化します。
    /// </summary>
    void EnsureVacuumVisuals();

    /// <summary>
    /// 右クリック入力の監視、範囲内幽霊の捕捉・吸引・成仏処理、および3Dボルテックスの更新を行います。
    /// </summary>
    void HandleGhostVacuum();

    PlayerControllerScript* GetControllerScript() const;
    PlayerHealthScript* GetHealthScript() const;
    PlayerUpgradeScript* GetUpgradeScript() const;
    PlayerWeaponScript* GetWeaponScript() const;
    PlayerGunViewModelScript* GetGunViewModelScript() const;

private:
    // 幽霊吸引（Ghost Vacuum）定数 (マジックナンバー排除)
    static constexpr int kVacuumMouseKey = 1;                   // マウス右クリック
    static constexpr float kVacuumMaxRange = 18.0f;             // 吸引ビームの最大有効射程 (m)
    static constexpr float kVacuumNearAutoCatchDist = 7.5f;     // カメラ前方付近に取り憑いている全幽霊を漏れなく捕捉する距離 (m)
    static constexpr float kVacuumConeCosThreshold = 0.55f;     // 前方照準コーン角度閾値 (cos ≈ 56度)
    static constexpr float kVacuumChargePerFrame = 0.030f;      // 1フレームあたり吸引ゲージ蓄積量 (約0.55秒ホールドで成仏)
    static constexpr float kAlreadyLockedProgressMin = 0.01f;   // 既に吸引ロック済みとみなす進行度閾値
    static constexpr float kMinVacuumConeCos = 0.50f;           // 吸引コーン角コサイン下限 (最大60度コーン)
    static constexpr int kVacuumVortexRingCount = 3;            // 銃口前方に展開する3D吸引ボルテックスリング数
    static constexpr uint32_t kVacuumRingDivideCount = 24;      // 3D吸引リングの分割数
    static constexpr float kVacuumRingBaseOuterR = 1.0f;        // 3D吸引リングの基準外径 (m)
    static constexpr float kVacuumRingBaseInnerR = 0.82f;       // 3D吸引リングの基準内径 (m)
    static constexpr float kVacuumVortexMaxDist = 0.90f;        // 3D吸引リングの出現前方距離 (m)
    static constexpr float kVacuumVortexMinDist = 0.04f;        // 3D吸引リングの銃口収束距離 (m)
    static constexpr float kVacuumVortexMaxScale = 0.24f;       // 3D吸引リングの出現時半径スケール (m)
    static constexpr float kVacuumVortexMinScale = 0.025f;      // 3D吸引リングの銃口収束時スケール (m)
    static constexpr float kVacuumAnimSpeed = 0.045f;           // 吸引ボルテックスの収束サイクル速度 (/frame)
    static constexpr float kVacuumReticleBaseRadius = 42.0f;    // 2Dレティクル外周サクションリング基準半径 (px)
    static constexpr float kVacuumReticlePulseAmp = 10.0f;      // 2Dサクションリングの収縮パルス幅 (px)
    static constexpr float kVacuumReticleThickness = 2.8f;      // 2Dサクションリングの線の太さ (px)
    static constexpr float kMinReticleInnerRadius = 1.0f;       // 2Dサクションリング最小内径 (px)
    static constexpr float kExorciseShakeIntensity = 0.08f;     // 幽霊成仏瞬間の爽快カメラシェイク振幅
    static constexpr float kExorciseShakeDuration = 0.14f;      // 幽霊成仏瞬間のカメラシェイク時間 (秒)
    static constexpr float kExorciseRecoilBoost = 0.55f;        // 幽霊成仏瞬間の銃キックバック反動量
    static constexpr int kAbsorbComboWindowFrames = 90;         // 複数幽霊の連続吸収を合算ポップアップする猶予フレーム数 (約1.5秒)

    // フォールバック定数
    static constexpr float kFallbackVacuumSpeedMul = 1.0f;      // UpgradeScript未アタッチ時のフォールバック吸引速度倍率
    static constexpr float kFallbackVacuumRangeBonus = 0.0f;    // UpgradeScript未アタッチ時のフォールバック射程加算
    static constexpr float kFallbackVacuumConeBonus = 0.0f;     // UpgradeScript未アタッチ時のフォールバックコーン角加算
    static constexpr float kFallbackAimDistance = 15.0f;        // WeaponScript未アタッチ時の吸引方向フォールバック距離 (m)

    // 状態メンバ変数
    bool isVacuuming_ = false;                                  // 右クリック吸引ホールド中フラグ
    bool isCapturingGhost_ = false;                             // 現在1体以上の幽霊を吸引捕捉中か
    float vacuumAnimPhase_ = 0.0f;                              // 吸引ボルテックスアニメーション位相 (0.0〜1.0)
    int absorbedGhostCount_ = 0;                                // 累計成仏・吸収霊魂カウント
    int absorbComboCount_ = 0;                                  // 連続吸収コンボ体数（ポップアップ合算表示用）
    int absorbComboExp_ = 0;                                    // 連続吸収コンボ合計EXP（ポップアップ合算表示用）
    int absorbComboTimer_ = 0;                                  // 連続吸収コンボ維持タイマー

    // DirectX 12 3D/2D描画オブジェクト
    std::unique_ptr<FlatRingObject> vacuumVortexRings_[kVacuumVortexRingCount]; // 銃口3D吸引ボルテックスリング
    std::unique_ptr<Ring2DObject> vacuumReticleRing_;           // 2Dレティクル外周サクションリング
};
