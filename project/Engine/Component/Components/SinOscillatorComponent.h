#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include <string>

/// <summary>
/// Sin波に基づいて位置、回転、またはスケールを周期的に往復・浮遊させるコンポーネント
/// タイトルロゴの浮遊や、メカニカルな往復運動にアタッチして使用
/// </summary>
class SinOscillatorComponent : public IComponent {
public:
    /// <summary>
    /// サイン波振動を適用する対象 Transform プロパティ種別
    /// </summary>
    enum class TargetType {
        Position, // 位置の往復
        Rotation, // 回転の往復
        Scale     // スケールの脈動
    };

    SinOscillatorComponent() = default;
    ~SinOscillatorComponent() override = default;

    void Initialize() override;
    void Update() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "SinOscillator"; }

    /// <summary>振動を適用する対象プロパティ種別を取得します。</summary>
    TargetType GetTargetType() const { return targetType_; }
    /// <summary>振動を適用する対象プロパティ種別を設定します。</summary>
    void SetTargetType(TargetType type) { targetType_ = type; }

    /// <summary>各軸の振動振幅を取得します。</summary>
    const Vector3& GetAmplitude() const { return amplitude_; }
    /// <summary>各軸の振動振幅を設定します。</summary>
    void SetAmplitude(const Vector3& amplitude) { amplitude_ = amplitude; }

    /// <summary>振動の角周波数（rad/s）を取得します。</summary>
    float GetFrequency() const { return frequency_; }
    /// <summary>振動の角周波数（rad/s）を設定します。</summary>
    void SetFrequency(float frequency) { frequency_ = frequency; }

    /// <summary>振動の初期位相（rad）を取得します。</summary>
    float GetPhase() const { return phase_; }
    /// <summary>振動の初期位相（rad）を設定します。</summary>
    void SetPhase(float phase) { phase_ = phase; }

    /// <summary>振動の中心となる基準値を取得します。</summary>
    const Vector3& GetBaseValue() const { return baseValue_; }
    /// <summary>振動の中心となる基準値を明示的に設定します。</summary>
    void SetBaseValue(const Vector3& base) { baseValue_ = base; isBaseCaptured_ = true; }

    /// <summary>現在のオーナー Transform 値を振動の基準値として再取得します。</summary>
    void CaptureBaseValue();

private:
    TargetType targetType_ = TargetType::Position;
    Vector3 amplitude_ = { 0.0f, 10.0f, 0.0f }; // 振幅 (デフォルト: Y軸方向に10px/unit)
    float frequency_ = 2.0f;                    // 周波数 (rad/s)
    float phase_ = 0.0f;                        // 初期位相 (rad)

    Vector3 baseValue_ = { 0.0f, 0.0f, 0.0f };  // 振動の基準値
    bool isBaseCaptured_ = false;               // 基準値が取得されたか
    float timer_ = 0.0f;                        // 経過タイマー
};
