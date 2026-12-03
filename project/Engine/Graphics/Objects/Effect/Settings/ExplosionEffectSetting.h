#pragma once
#include "EffectSetting.h"
#include <numbers>

/// <summary>
/// 爆発（全方位に飛散する火花・破片）エフェクト設定
/// </summary>
class ExplosionEffectSetting : public EffectSetting {
public:
    ExplosionEffectSetting() {
        name = "Explosion";
        meshType = "cube";
        isBillboard = false;
        emitCountMin = 20;
        emitCountMax = 30;
        lifeTimeMin = 0.5f;
        lifeTimeMax = 1.2f;
        velocityMin = { -15.0f, -15.0f, -15.0f };
        velocityMax = {  15.0f,  15.0f,  15.0f };
        scaleMin = { 0.2f, 0.2f, 0.2f };
        scaleMax = { 0.6f, 0.6f, 0.6f };
        scaleEndMin = { 0.0f, 0.0f, 0.0f };
        scaleEndMax = { 0.1f, 0.1f, 0.1f };
        constexpr float kPi = std::numbers::pi_v<float>;
        rotationMin = { -kPi, -kPi, -kPi };
        rotationMax = {  kPi,  kPi,  kPi };
        colorStartMin = { 1.0f, 0.8f, 0.0f, 1.0f };
        colorStartMax = { 1.0f, 1.0f, 0.5f, 1.0f };
        colorEndMin = { 0.2f, 0.0f, 0.0f, 0.0f };
        colorEndMax = { 0.5f, 0.1f, 0.0f, 0.0f };
    }
};
