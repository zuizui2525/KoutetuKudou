#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Audio/AudioStructs.h"
#include <string>

class PlayerControllerScript;
class PlayerUpgradeScript;
class PlayerHealthScript;
class PlayerGunViewModelScript;

/// <summary>
/// 自機の射撃入力・残弾管理・リロード・動的ゼロイン照準・弾丸発射・武器SEを担当するスクリプトコンポーネント
/// </summary>
class PlayerWeaponScript : public ScriptComponent {
public:
    PlayerWeaponScript();
    ~PlayerWeaponScript() override = default;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 現在の残弾数を取得します。
    /// </summary>
    int GetAmmo() const { return ammo_; }

    /// <summary>
    /// マガジンの最大装弾数を取得します。
    /// </summary>
    int GetMaxAmmo() const { return maxAmmo_; }

    /// <summary>
    /// 現在リロード中（弾丸装填待機中）であるかを取得します。
    /// </summary>
    /// <returns>リロード中の場合 true</returns>
    bool IsReloading() const { return reloadTimer_ > 0; }

    /// <summary>
    /// 現在のリロード残りフレーム数を取得します。
    /// </summary>
    int GetReloadTimer() const { return reloadTimer_; }

    /// <summary>
    /// リロード完了までに要する総フレーム数を取得します。
    /// </summary>
    int GetReloadDuration() const { return reloadDuration_; }

    /// <summary>
    /// 現在射撃中（減速適用中）であるかを取得します。
    /// </summary>
    bool IsShooting() const { return isShooting_; }

    /// <summary>
    /// 現在の画面中央レティクルが指す3D空間上の着弾目標地点（動的ゼロイン）を取得します。
    /// </summary>
    Vector3 GetAimTargetPosition() const;

    /// <summary>
    /// アップグレード「ラピッドファイア」による連射間隔短縮と弾速上昇を適用します。
    /// </summary>
    void ApplyRapidFireUpgrade(int rapidFireLevel, int minShotIntervalFrames, float bulletSpeedBoost);

    /// <summary>
    /// アップグレード「拡張マガジン」による最大装弾数の加算および即時フル装填を適用します。
    /// </summary>
    void ApplyExtendedMagUpgrade(int bonusAmmo);

    /// <summary>
    /// アップグレード「クイックリロード」によるリロード所要時間の短縮を適用します。
    /// </summary>
    void ApplyQuickReloadUpgrade(float reloadTimeFactor, int minReloadDurationFrames);

private:
    /// <summary>
    /// マウス入力（左クリックまたは長押し連射）を監視し、射撃間隔や弾数制限を満たしている場合に Fire() を呼び出します。
    /// </summary>
    void HandleShooting();

    /// <summary>
    /// リロードキー（Rキー）の入力を監視し、リロードタイマーを開始します。
    /// </summary>
    void HandleReload();

    /// <summary>
    /// リロードを開始し、メカニカル装填音の再生とリロードタイマーを設定します。
    /// </summary>
    void StartReload();

    /// <summary>
    /// 画面中央のレティクル（照準）へ向けて銃口から弾丸（Bulletプレハブ）を射出し、
    /// 射撃反動のカメラシェイク・銃モデル反動・マズルフラッシュ・効果音を発生させます。
    /// </summary>
    void Fire();

    PlayerControllerScript* GetControllerScript() const;
    PlayerUpgradeScript* GetUpgradeScript() const;
    PlayerHealthScript* GetHealthScript() const;
    PlayerGunViewModelScript* GetGunViewModelScript() const;

private:
    // 残弾・リロード・連射定数 (マジックナンバー排除)
    static constexpr int kDefaultMaxAmmo = 50;             // 標準装弾数
    static constexpr int kDefaultReloadTime = 75;          // リロード待機（フレーム数: 約1.25秒）
    static constexpr int kDefaultShotInterval = 3;         // 連射間隔（フレーム数）
    static constexpr int kShotInputBufferFrames = 4;       // ラピッドトリガー高速連打の取りこぼしを防ぐ先行入力バッファ (約66ms)
    static constexpr float kDefaultBulletSpeed = 0.80f;    // 標準弾速（120F寿命で実効射程96mを確保）
    static constexpr int kPlayerBulletMaxLifeTime = 120;   // 自機弾の最大生存フレーム数（遠距離ボマー・スナイパーへ確実に到達）
    static constexpr int kShootingSlowdownHoldFrames = 6;  // 連射フレーム間で速度がガタつかない減速保持フレーム数
    static constexpr int kShotMouseKey = 0;                // 左クリック
    static constexpr float kShootShakeIntensity = 0.022f;  // 連射時の照準視認ズレを抑えた反動カメラシェイク振幅
    static constexpr float kShootShakeDuration = 0.06f;    // 射撃時の反動カメラシェイク持続時間
    static constexpr int kMinAmmoLimit = 1;
    static constexpr int kMaxAmmoLimit = 100;

    // 効果音 (SE) 定数
    static inline const std::string kSeShootPath = "resources/Sounds/shoot.wav";
    static inline const std::string kSeDryFirePath = "resources/Sounds/dryfire.wav";
    static inline const std::string kSeReloadPath = "resources/Sounds/reload.wav";
    static constexpr float kShootVolume = 0.75f;
    static constexpr float kDryFireVolume = 0.65f;
    static constexpr float kReloadVolume = 0.80f;

    // 動的ゼロイン照準・自機弾パラメータ定数
    static constexpr Vector4 kPlayerBulletColor = { 1.0f, 0.96f, 0.40f, 1.0f };        // VALORANT風ロングレーザー白熱イエロー光
    static constexpr Vector4 kPiercingBulletColor = { 0.35f, 0.96f, 1.0f, 1.0f };      // 貫通プラズマシアン
    static constexpr Vector4 kHighPowerBulletColor = { 1.0f, 0.42f, 0.16f, 1.0f };     // 高火力クリムゾンゴールド
    static constexpr Vector4 kHyperHybridBulletColor = { 1.0f, 0.50f, 1.0f, 1.0f };    // 貫通＋高火力ハイパーマゼンタ
    static constexpr int kHighPowerDamageThreshold = 2;
    static constexpr int kHyperHybridDamageThreshold = 3;
    static constexpr float kDefaultZeroInDistance = 15.0f;                             // 空撃ち時の自然な標準収束距離 (m)
    static constexpr float kMinAimConvergenceDist = 0.8f;                              // 至近距離の敵でも正確に収束する最小距離 (m)
    static constexpr float kCloseRangeDirectRayDist = 2.6f;                            // 銃口オフセットによる斜め抜けを防ぐ至近距離カメラ発射切替距離 (m)
    static constexpr float kMaxAimRaycastDist = 100.0f;                                // レティクル中央視線レイの最大計測距離 (m)
    static constexpr float kAimRayBuildingStep = 0.5f;                                 // 建物との距離計測レイマーチ刻み幅 (m)
    static constexpr float kAimRayEnemyPadding = 0.25f;                                // 実AABB非交差時のフォールバック用AABB拡張マージン (m)
    static constexpr Vector2 kDefaultAimCorrection = { 0.0f, 0.0f };                   // レティクル視線と完全一致（視差バイアス不要）
    static constexpr float kBulletCameraForwardOffset = 0.5f;                          // レティクル視線発射時のカメラ前方スポーン距離 (m)
    static constexpr Vector3 kDefaultBulletVisualScale = { 0.055f, 0.055f, 5.2f };     // VALORANT風ロングレーザートレーサー（太さ5.5cm, 長さ5.2m）
    static constexpr float kDefaultBulletCollisionRadius = 0.30f;                      // 自機弾の快適な当たり判定半径 (m)
    static constexpr Vector4 kDefaultBulletSparkStart = { 1.0f, 0.52f, 0.05f, 1.0f };  // 鮮烈ブライトオレンジ火花
    static constexpr Vector4 kDefaultBulletSparkEnd   = { 0.85f, 0.18f, 0.02f, 0.00f };// ディープバーントオレンジ（冷却消滅）

    // 強化反映・フォールバック定数
    static constexpr float kMultiShotSpreadRad = 0.045f;        // マルチショット1発あたりの水平拡散角 (rad ≈ 2.6度)
    static constexpr float kHighPowerBeamThicknessStep = 0.14f; // 攻撃力Lvごとのレーザー太さ強調率
    static constexpr int kFallbackBulletDamage = 1;             // UpgradeScript未アタッチ時のフォールバック威力
    static constexpr int kFallbackMultiShotCount = 1;           // UpgradeScript未アタッチ時のフォールバック同時発射数
    static constexpr int kFallbackBulletPierceCount = 0;        // UpgradeScript未アタッチ時のフォールバック貫通数

    // メンバ変数（残弾・リロード・連射状態）
    int maxAmmo_ = kDefaultMaxAmmo;
    int ammo_ = kDefaultMaxAmmo;
    bool infiniteAmmo_ = false; // デバッグ用: 残弾無限
    int reloadDuration_ = kDefaultReloadTime;
    int reloadTimer_ = 0;
    int shotInterval_ = kDefaultShotInterval;
    int shotIntervalTimer_ = 0;
    int shotInputBufferTimer_ = 0;
    float bulletSpeed_ = kDefaultBulletSpeed;
    int shootingSlowdownTimer_ = 0;
    bool isShooting_ = false;

    // 照準補正・自機弾パラメータ
    Vector2 aimCorrection_ = kDefaultAimCorrection;
    float zeroInDistance_ = kDefaultZeroInDistance;
    Vector4 bulletSparkStartColor_ = kDefaultBulletSparkStart;
    Vector4 bulletSparkEndColor_ = kDefaultBulletSparkEnd;
    Vector3 bulletVisualScale_ = kDefaultBulletVisualScale;
    float bulletCollisionRadius_ = kDefaultBulletCollisionRadius;

    // 射撃・空撃ち・リロード効果音 (SE)
    SoundData seShoot_{};
    bool isSeShootLoaded_ = false;
    SoundData seDryFire_{};
    bool isSeDryFireLoaded_ = false;
    SoundData seReload_{};
    bool isSeReloadLoaded_ = false;
};
