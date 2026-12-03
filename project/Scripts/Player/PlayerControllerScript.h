#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"

class PlayerHealthScript;
class PlayerWeaponScript;

/// <summary>
/// 自機キャラクターの走行状態・実効移動速度・移動慣性を管理するコア制御スクリプトコンポーネント
/// </summary>
class PlayerControllerScript : public ScriptComponent {
public:
    PlayerControllerScript();
    ~PlayerControllerScript() override = default;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// レール走行上の進行方向ベクトルを設定します。射撃時の前方フォールバック方向としても利用されます。
    /// </summary>
    /// <param name="dir">進行方向（正規化ベクトル）</param>
    void SetDirection(const Vector3& dir) { direction_ = dir; }

    /// <summary>
    /// レール走行上の現在進行方向ベクトルを取得します。
    /// </summary>
    const Vector3& GetDirection() const { return direction_; }

    /// <summary>
    /// 走行フェーズ中かどうかの自動前進フラグを設定します。
    /// 走行中のみ射撃・リロード・幽霊吸引の入力が受け付けられます。
    /// </summary>
    /// <param name="autoMove">走行中の場合 true</param>
    void SetAutoMoving(bool autoMove) { isAutoMoving_ = autoMove; }

    /// <summary>
    /// 現在自動前進（走行フェーズ）中であるかを取得します。
    /// </summary>
    bool IsAutoMoving() const { return isAutoMoving_; }

    /// <summary>
    /// 自機のルート走行速度を取得します。
    /// </summary>
    float GetMoveSpeed() const { return moveSpeed_; }

    /// <summary>
    /// リロード中の完全停止（速度0）および射撃中の減速（通常の3分の1）を反映した現在の実効レール走行速度を取得します。
    /// </summary>
    float GetEffectiveMoveSpeed() const;

    /// <summary>
    /// 自機のルート走行速度を設定します。
    /// </summary>
    void SetMoveSpeed(float speed) { moveSpeed_ = speed; }

    /// <summary>
    /// 自機の1フレームあたりの移動差分ベクトル（ワールド速度）を取得します。
    /// </summary>
    const Vector3& GetVelocity() const { return currentVelocity_; }

    /// <summary>
    /// マズル硝煙エフェクト等への自機移動慣性同期の有効/無効を設定します。
    /// </summary>
    void SetEnableInertia(bool enable) { enableInertia_ = enable; }

    /// <summary>
    /// マズル硝煙エフェクト等への自機移動慣性同期が有効であるかを取得します。
    /// </summary>
    bool IsEnableInertia() const { return enableInertia_; }

private:
    PlayerHealthScript* GetHealthScript() const;
    PlayerWeaponScript* GetWeaponScript() const;

private:
    // 自機本体・走行速度定数 (マジックナンバー排除)
    static constexpr float kPlayerBaseScale = 0.72f;                   // マップ縮尺に美しく調和する自機基本スケール (m)
    static constexpr float kDefaultMoveSpeed = 0.15f;                  // 標準ルート走行速度
    static constexpr float kMinMoveSpeed = 0.01f;                      // 最小走行速度
    static constexpr float kMaxMoveSpeed = 2.0f;                       // 最大走行速度
    static constexpr float kReloadingMoveSpeed = 0.0f;                 // リロード中のレール移動速度（完全停止）
    static constexpr float kShootingMoveSpeedMultiplier = 1.0f / 3.0f; // 射撃中のレール移動速度倍率（通常の3分の1）
    static constexpr float kMinShootingSpeedMultiplier = 0.05f;        // 射撃中速度倍率の最小値
    static constexpr float kMaxShootingSpeedMultiplier = 1.0f;         // 射撃中速度倍率の最大値

    // 走行・慣性メンバ変数
    float moveSpeed_ = kDefaultMoveSpeed;
    float shootingMoveSpeedMultiplier_ = kShootingMoveSpeedMultiplier;
    bool isAutoMoving_ = false;
    Vector3 direction_ = { 0.0f, 0.0f, 1.0f };
    Vector3 currentVelocity_ = { 0.0f, 0.0f, 0.0f }; // 1フレームあたりの実移動速度ベクトル
    Vector3 prevPos_ = { 0.0f, 0.0f, 0.0f };
    bool hasPrevPos_ = false;
    bool enableInertia_ = true; // マズル硝煙等への自機移動慣性同期フラグ
};
