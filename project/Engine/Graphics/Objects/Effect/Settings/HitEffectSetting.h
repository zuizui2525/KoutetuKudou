#pragma once
#include "EffectSetting.h"
#include <numbers>

/// <summary>
/// 被弾・ヒット時の火花エフェクト設定
/// </summary>
class HitEffectSetting : public EffectSetting {
public:
    HitEffectSetting() {
        name = "Hit";
        textureName = "circle";
        scaleMin = { 0.05f, 1.0f, 1.0f };
        scaleMax = { 0.05f, 1.0f, 1.0f };
        constexpr float kPi = std::numbers::pi_v<float>;
        rotationMin = { 0.0f, 0.0f, -kPi };
        rotationMax = { 0.0f, 0.0f,  kPi };
        velocityMin = { 0.0f, 0.0f, 0.0f };
        velocityMax = { 0.0f, 0.0f, 0.0f };
        lifeTimeMin = 1.0f;
        lifeTimeMax = 1.0f;
        emitCountMin = 8;
        emitCountMax = 8;
    }
};
