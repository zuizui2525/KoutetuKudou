#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>
#include <memory>
#include <string>

class ModelObject;
class CubeObject;
class ConeObject;
class FlatRingObject;
class GPUParticleObject;

/// <summary>
/// 一人称視点の手持ち銃3Dモデル、リコイル・空撃ち・リロード姿勢＆3Dマガジン交換アニメーション、
/// および3Dジェット火炎＆銃口専用GPU硝煙パーティクルを制御するスクリプトコンポーネント
/// </summary>
class PlayerGunViewModelScript : public ScriptComponent {
public:
    PlayerGunViewModelScript();
    ~PlayerGunViewModelScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 現在手持ち銃モデルが可視状態であるかを取得します。
    /// </summary>
    bool IsGunVisible() const { return isGunVisible_; }

    /// <summary>
    /// 現在の銃口（マズル先端・リコイル反映済み）の3Dワールド座標を取得します（マズルフラッシュ・硝煙用）。
    /// </summary>
    Vector3 GetMuzzleWorldPosition() const;

    /// <summary>
    /// リコイル跳ね上がりを含まない安定した銃口基準の3Dワールド座標を取得します（弾丸射出起点用）。
    /// </summary>
    Vector3 GetStableMuzzleWorldPosition() const;

    /// <summary>
    /// 射撃や幽霊成仏などのキックバック反動演出をトリガーします。
    /// </summary>
    /// <param name="intensity">反動強度 (0.0〜1.0、既存値より大きい方を採用)</param>
    void TriggerRecoil(float intensity = kFullRecoilIntensity);

    /// <summary>
    /// 弾切れ・リロード中クリック時の空撃ち微振動をトリガーします。
    /// </summary>
    void TriggerDryFireKick();

    /// <summary>
    /// 射撃時の3D円錐ジェット火炎点灯および銃口専用GPU硝煙ガスバーストを発生させます。
    /// </summary>
    /// <param name="forwardDir">射撃前方方向（正規化ベクトル）</param>
    /// <param name="inheritedVelocity">自機移動慣性ベクトル</param>
    void TriggerMuzzleFlash(const Vector3& forwardDir, const Vector3& inheritedVelocity);

    /// <summary>
    /// ビル群や床の不透明描画完了後に呼び出し、半透明のマズル硝煙GPUパーティクルを正しい描画順で描画します。
    /// </summary>
    void DrawMuzzleSmoke3D();

private:
    void EnsureGunModel();
    void UpdateGunTransform();
    void UpdateMagazineTransform(const Vector3& gunWorldPos, const Vector3& gunWorldRot, int reloadTimer, int reloadDuration);
    void UpdateMuzzleFlashTransform(const Vector3& gunWorldRot);
    Vector3 ComputeMuzzleWorldPosition(bool includeRecoil) const;
    void ResetVisualSettings();

private:
    // 手持ち銃モデル関連定数
    static inline const std::string kGunModelKey = "gun";
    static constexpr Vector4 kGunDefaultColor = { 0.12f, 0.12f, 0.14f, 1.0f };  // マットブラック塗装
    static constexpr Vector3 kGunDefaultOffset = { 0.22f, -0.22f, 0.42f };      // カメラローカル手前右下の構え位置
    static constexpr Vector3 kGunDefaultRotation = { 0.0f, 0.0f, -0.04f };      // 手首のロール傾き（Pitch/Yawはレティクル追従）
    static constexpr Vector3 kGunDefaultScale = { 0.48f, 0.48f, 0.48f };        // 一人称ビューモデル用の標準スケール
    static constexpr Vector3 kDefaultGunMuzzleOffset = { 0.0f, 0.35f, 1.20f };  // gun.objモデル空間における銃口先端位置
    static constexpr float kDefaultPlayerMuzzleHeight = 1.0f;                   // カメラ未初期化時のフォールバック高さ
    static constexpr float kFullRecoilIntensity = 1.0f;
    static constexpr float kGunRecoilKickbackZ = -0.06f;  // 射撃反動での後退量 (m)
    static constexpr float kGunRecoilPitch = -0.10f;      // 射撃反動での銃口跳ね上がり角 (rad)
    static constexpr float kGunRecoilRecovery = 0.20f;    // 反動回復速度 (Lerp係数)
    static constexpr float kDryFireKickbackZ = -0.015f;
    static constexpr float kDryFireKickPitch = 0.025f;
    static constexpr float kDryFireRecovery = 0.25f;
    static constexpr float kProgressZeroThreshold = 0.001f;

    // リロード姿勢＆3Dマガジン交換アニメーション定数
    static constexpr float kReloadDownOffsetY = -0.14f;
    static constexpr float kReloadTiltPitch = -0.22f;
    static constexpr float kReloadTiltRoll = 0.35f;
    static constexpr float kReloadTapStartT = 0.48f;
    static constexpr float kReloadTapEndT = 0.65f;
    static constexpr float kReloadTapKnockAmp = 0.02f;
    static constexpr Vector3 kMagazineSize = { 0.032f, 0.14f, 0.065f };        // スチールマガジン寸法 (幅, 高さ, 奥行き: m)
    static constexpr Vector4 kMagazineColor = { 0.08f, 0.08f, 0.10f, 1.0f };   // ダークガンメタルスチール
    static constexpr Vector3 kMagRelativeOffset = { 0.0f, -0.09f, -0.03f };    // 銃グリップ底部の基準マガジン位置
    static constexpr float kMagDropDist = 0.55f;                               // 旧マガジンの落下距離 (m)
    static constexpr float kMagInsertStartDist = 0.32f;                        // 新マガジンの挿入開始距離 (m)
    static constexpr float kMagDropEndT = 0.38f;                               // 旧マガジン落下フェーズ終了比率
    static constexpr float kMagInsertStartT = 0.42f;                           // 新マガジン挿入フェーズ開始比率
    static constexpr float kMagInsertEndT = 0.68f;                             // 新マガジン挿入フェーズ終了比率

    // 吸引中の銃微振動定数
    static constexpr float kVacuumGunVibrationAmp = 0.0035f;
    static constexpr float kVacuumGunVibrationFreq = 4.0f;
    static constexpr float kVacuumVerticalVibRatio = 0.5f;

    // マズルフラッシュ＆GPU硝煙ガス定数
    static constexpr int kMuzzleFlashDuration = 1;                                    // 火炎点灯フレーム数 (瞬間スナップ点灯)
    static constexpr float kDefaultMuzzleFlameLength = 0.07f;                         // 前方ジェット火炎の全長 (m)
    static constexpr float kDefaultMuzzleFlameRadius = 0.016f;                        // 火炎コーンの底面半径 (m)
    static constexpr float kDefaultMuzzleCoreRatio = 0.60f;                           // 高温インナーコアのスケール比率
    static constexpr float kDefaultMuzzleFlashForwardOffset = 0.005f;                 // 銃口密着前方オフセット (m)
    static constexpr float kMuzzleDiscScaleRatio = 1.15f;                             // 白熱ディスク半径倍率
    static constexpr Vector4 kDefaultFlameOuterColor = { 1.0f, 0.46f, 0.04f, 0.95f }; // 鮮烈な炎オレンジ
    static constexpr Vector4 kDefaultFlameCoreColor  = { 1.0f, 0.96f, 0.45f, 1.0f };  // 超高輝度ホワイトイエロー高温核
    static constexpr Vector4 kDefaultCoreDiscColor   = { 1.0f, 1.0f, 0.90f, 1.0f };   // 銃口リム白熱発光
    static constexpr Vector4 kDefaultSmokeStartColor = { 0.35f, 0.20f, 0.12f, 0.35f };// 半透明硝煙開始色
    static constexpr Vector4 kDefaultSmokeEndColor   = { 0.12f, 0.12f, 0.14f, 0.00f };// チャコール黒煙消滅色
    static constexpr uint32_t kDefaultMuzzleFlashGpuParticleCount = 6;                // 射撃時の専用GPU硝煙ガス粒子数
    static constexpr uint32_t kDefaultMuzzleMaxParticles = 512;                       // 銃口専用GPUパーティクルバッファ数
    static constexpr float kDefaultMuzzleSmokeForwardOffset = 0.010f;                 // 銃口直近の先端オフセット (m)
    static constexpr float kDefaultMuzzleSmokeSpeed = 1.2f;                           // 前方硝煙ガス噴出初速 (m/s)
    static constexpr float kDefaultMuzzleSmokeSpread = 0.12f;                         // 横拡散 (m/s)
    static constexpr float kDefaultMuzzleSmokeLifeMax = 0.08f;                        // 最大煙寿命 (秒)
    static constexpr float kDefaultMuzzleSmokeScaleStart = 0.006f;                    // 発生時サイズ
    static constexpr float kDefaultMuzzleSmokeScaleEnd = 0.018f;                      // 拡散時サイズ
    static constexpr float kSmokeLifeMinRatio = 0.55f;
    static constexpr float kSmokeMinSpeedRatio = 0.70f;
    static constexpr float kSmokeMaxSpeedRatio = 1.30f;
    static constexpr float kSmokeGravity = -0.5f;
    static constexpr float kSmokeKillAtY = -999.0f;
    static constexpr int kSmokeBlendNormal = 0;

    // 3D描画モデル＆エフェクトオブジェクト
    std::unique_ptr<ModelObject> gunModel_;
    std::unique_ptr<CubeObject> magazineModel_;
    std::unique_ptr<ConeObject> muzzleFlameOuter_;
    std::unique_ptr<ConeObject> muzzleFlameCore_;
    std::unique_ptr<FlatRingObject> muzzleCoreDisc_;
    std::unique_ptr<GPUParticleObject> muzzleGpuParticle_;

    // 銃Transform＆姿勢設定
    Vector3 gunOffset_ = kGunDefaultOffset;
    Vector3 gunRotation_ = kGunDefaultRotation;
    Vector3 gunScale_ = kGunDefaultScale;
    Vector4 gunColor_ = kGunDefaultColor;
    Vector3 gunMuzzleOffset_ = kDefaultGunMuzzleOffset;
    float gunRecoilProgress_ = 0.0f;
    float dryFireShakeProgress_ = 0.0f;
    bool isGunVisible_ = true;

    // マズル火炎＆硝煙設定
    float muzzleFlameLength_ = kDefaultMuzzleFlameLength;
    float muzzleFlameRadius_ = kDefaultMuzzleFlameRadius;
    float muzzleCoreRatio_ = kDefaultMuzzleCoreRatio;
    float muzzleFlashForwardOffset_ = kDefaultMuzzleFlashForwardOffset;
    float muzzleSmokeForwardOffset_ = kDefaultMuzzleSmokeForwardOffset;
    float muzzleSmokeSpeed_ = kDefaultMuzzleSmokeSpeed;
    float muzzleSmokeSpread_ = kDefaultMuzzleSmokeSpread;
    float muzzleSmokeScaleStart_ = kDefaultMuzzleSmokeScaleStart;
    float muzzleSmokeScaleEnd_ = kDefaultMuzzleSmokeScaleEnd;
    float muzzleSmokeLifeMax_ = kDefaultMuzzleSmokeLifeMax;
    int muzzleFlashTimer_ = 0;
    bool isMuzzleFlashTriggeredThisFrame_ = false;
    float muzzleFlashRotation_ = 0.0f;
    uint32_t muzzleFlashGpuCount_ = kDefaultMuzzleFlashGpuParticleCount;

    // カラーパレット
    Vector4 flameOuterColor_ = kDefaultFlameOuterColor;
    Vector4 flameCoreColor_ = kDefaultFlameCoreColor;
    Vector4 coreDiscColor_ = kDefaultCoreDiscColor;
    Vector4 smokeStartColor_ = kDefaultSmokeStartColor;
    Vector4 smokeEndColor_ = kDefaultSmokeEndColor;
};
