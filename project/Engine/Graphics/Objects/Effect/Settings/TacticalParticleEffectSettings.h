#pragma once
#include "EffectSetting.h"
#include <numbers>
#include <string>

/// <summary>
/// 手書きルート線・確定ルートストリーム用の発光ダストパーティクル設定
/// </summary>
class RoutePathEffectSetting : public EffectSetting {
public:
    static inline const std::string kEffectName = "RoutePath";

    RoutePathEffectSetting() {
        constexpr uint32_t kEmitCount = 1;
        constexpr uint32_t kMaxParticles = 2400;
        constexpr float kLifeTimeMin = 0.32f;
        constexpr float kLifeTimeMax = 0.55f;
        constexpr float kSpawnJitterXZ = 0.06f;
        constexpr float kSpawnJitterY = 0.02f;
        constexpr float kDriftXZ = 0.14f;
        constexpr float kRiseVelMin = 0.10f;
        constexpr float kRiseVelMax = 0.34f;
        constexpr float kStartScaleMin = 0.16f;
        constexpr float kStartScaleMax = 0.24f;
        constexpr float kEndScaleMin = 0.02f;
        constexpr float kEndScaleMax = 0.04f;
        constexpr Vector4 kDefaultStartColor = { 0.15f, 0.88f, 1.0f, 0.90f };
        constexpr Vector4 kDefaultEndColor = { 0.10f, 0.55f, 1.0f, 0.0f };

        name = kEffectName;
        textureName = "circle";
        isBillboard = true;
        isEmitter = false;
        emitCountMin = kEmitCount;
        emitCountMax = kEmitCount;
        maxParticles = kMaxParticles;
        lifeTimeMin = kLifeTimeMin;
        lifeTimeMax = kLifeTimeMax;

        spawnAreaMin = { -kSpawnJitterXZ, 0.0f, -kSpawnJitterXZ };
        spawnAreaMax = { kSpawnJitterXZ, kSpawnJitterY, kSpawnJitterXZ };
        velocityMin = { -kDriftXZ, kRiseVelMin, -kDriftXZ };
        velocityMax = { kDriftXZ, kRiseVelMax, kDriftXZ };
        acceleration = { 0.0f, 0.0f, 0.0f };

        scaleMin = { kStartScaleMin, kStartScaleMin, kStartScaleMin };
        scaleMax = { kStartScaleMax, kStartScaleMax, kStartScaleMax };
        scaleEndMin = { kEndScaleMin, kEndScaleMin, kEndScaleMin };
        scaleEndMax = { kEndScaleMax, kEndScaleMax, kEndScaleMax };

        colorStartMin = kDefaultStartColor;
        colorStartMax = kDefaultStartColor;
        colorEndMin = kDefaultEndColor;
        colorEndMax = kDefaultEndColor;

        useEaseOutAlpha = true;
        useEaseInScale = true;
    }
};

/// <summary>
/// ルート手書き先端・ゴール到達スナップ時の軽快なスパークパーティクル設定
/// </summary>
class RouteSparkEffectSetting : public EffectSetting {
public:
    static inline const std::string kEffectName = "RouteSpark";

    RouteSparkEffectSetting() {
        constexpr uint32_t kEmitCount = 4;
        constexpr uint32_t kMaxParticles = 600;
        constexpr float kLifeTimeMin = 0.22f;
        constexpr float kLifeTimeMax = 0.44f;
        constexpr float kSpreadVelXZ = 2.4f;
        constexpr float kSpreadVelYMin = 1.2f;
        constexpr float kSpreadVelYMax = 3.8f;
        constexpr float kGravityY = -4.5f;
        constexpr float kStartScaleMin = 0.08f;
        constexpr float kStartScaleMax = 0.14f;
        constexpr float kEndScaleMin = 0.01f;
        constexpr float kEndScaleMax = 0.02f;
        constexpr Vector4 kDefaultStartColor = { 1.0f, 0.88f, 0.35f, 1.0f };
        constexpr Vector4 kDefaultEndColor = { 1.0f, 0.40f, 0.05f, 0.0f };

        name = kEffectName;
        textureName = "circle";
        isBillboard = true;
        isEmitter = false;
        emitCountMin = kEmitCount;
        emitCountMax = kEmitCount;
        maxParticles = kMaxParticles;
        lifeTimeMin = kLifeTimeMin;
        lifeTimeMax = kLifeTimeMax;

        spawnAreaMin = { 0.0f, 0.0f, 0.0f };
        spawnAreaMax = { 0.0f, 0.0f, 0.0f };
        velocityMin = { -kSpreadVelXZ, kSpreadVelYMin, -kSpreadVelXZ };
        velocityMax = { kSpreadVelXZ, kSpreadVelYMax, kSpreadVelXZ };
        acceleration = { 0.0f, kGravityY, 0.0f };

        scaleMin = { kStartScaleMin, kStartScaleMin, kStartScaleMin };
        scaleMax = { kStartScaleMax, kStartScaleMax, kStartScaleMax };
        scaleEndMin = { kEndScaleMin, kEndScaleMin, kEndScaleMin };
        scaleEndMax = { kEndScaleMax, kEndScaleMax, kEndScaleMax };

        colorStartMin = kDefaultStartColor;
        colorStartMax = kDefaultStartColor;
        colorEndMin = kDefaultEndColor;
        colorEndMax = kDefaultEndColor;

        useEaseOutAlpha = true;
    }
};

/// <summary>
/// スタート／ゴール円・敵スポーン円・拘束トラップ円の境界輪郭を描くパーティクル設定
/// </summary>
class ZonePerimeterEffectSetting : public EffectSetting {
public:
    static inline const std::string kEffectName = "ZonePerimeter";

    ZonePerimeterEffectSetting() {
        constexpr uint32_t kEmitCount = 1;
        constexpr uint32_t kMaxParticles = 5000;
        constexpr float kLifeTimeMin = 0.35f;
        constexpr float kLifeTimeMax = 0.55f;
        constexpr float kSpawnJitterXZ = 0.05f;
        constexpr float kSpawnJitterY = 0.03f;
        constexpr float kDriftXZ = 0.12f;
        constexpr float kRiseVelMin = 0.08f;
        constexpr float kRiseVelMax = 0.28f;
        constexpr float kStartScaleMin = 0.18f;
        constexpr float kStartScaleMax = 0.28f;
        constexpr float kEndScaleMin = 0.03f;
        constexpr float kEndScaleMax = 0.06f;
        constexpr Vector4 kDefaultStartColor = { 1.0f, 0.55f, 0.15f, 0.90f };
        constexpr Vector4 kDefaultEndColor = { 1.0f, 0.25f, 0.05f, 0.0f };

        name = kEffectName;
        textureName = "circle";
        isBillboard = true;
        isEmitter = false;
        emitCountMin = kEmitCount;
        emitCountMax = kEmitCount;
        maxParticles = kMaxParticles;
        lifeTimeMin = kLifeTimeMin;
        lifeTimeMax = kLifeTimeMax;

        spawnAreaMin = { -kSpawnJitterXZ, 0.0f, -kSpawnJitterXZ };
        spawnAreaMax = { kSpawnJitterXZ, kSpawnJitterY, kSpawnJitterXZ };
        velocityMin = { -kDriftXZ, kRiseVelMin, -kDriftXZ };
        velocityMax = { kDriftXZ, kRiseVelMax, kDriftXZ };
        acceleration = { 0.0f, 0.0f, 0.0f };

        scaleMin = { kStartScaleMin, kStartScaleMin, kStartScaleMin };
        scaleMax = { kStartScaleMax, kStartScaleMax, kStartScaleMax };
        scaleEndMin = { kEndScaleMin, kEndScaleMin, kEndScaleMin };
        scaleEndMax = { kEndScaleMax, kEndScaleMax, kEndScaleMax };

        colorStartMin = kDefaultStartColor;
        colorStartMax = kDefaultStartColor;
        colorEndMin = kDefaultEndColor;
        colorEndMax = kDefaultEndColor;

        useEaseOutAlpha = true;
        useEaseInScale = true;
    }
};

/// <summary>
/// ゾーンから立ち昇る霊気ウィスプ・ホバー光の柱・拘束エネルギー檻用のパーティクル設定
/// </summary>
class ZoneWispEffectSetting : public EffectSetting {
public:
    static inline const std::string kEffectName = "ZoneWisp";

    ZoneWispEffectSetting() {
        constexpr uint32_t kEmitCount = 1;
        constexpr uint32_t kMaxParticles = 4000;
        constexpr float kLifeTimeMin = 0.65f;
        constexpr float kLifeTimeMax = 1.25f;
        constexpr float kSpawnJitterXZ = 0.10f;
        constexpr float kSpawnJitterY = 0.06f;
        constexpr float kDriftXZ = 0.28f;
        constexpr float kRiseVelMin = 0.95f;
        constexpr float kRiseVelMax = 1.95f;
        constexpr float kBuoyancyAccelY = 0.35f;
        constexpr float kStartScaleMin = 0.13f;
        constexpr float kStartScaleMax = 0.25f;
        constexpr float kEndScaleMin = 0.01f;
        constexpr float kEndScaleMax = 0.04f;
        constexpr Vector4 kDefaultStartColor = { 1.0f, 0.65f, 0.25f, 0.85f };
        constexpr Vector4 kDefaultEndColor = { 1.0f, 0.35f, 0.10f, 0.0f };

        name = kEffectName;
        textureName = "circle";
        isBillboard = true;
        isEmitter = false;
        emitCountMin = kEmitCount;
        emitCountMax = kEmitCount;
        maxParticles = kMaxParticles;
        lifeTimeMin = kLifeTimeMin;
        lifeTimeMax = kLifeTimeMax;

        spawnAreaMin = { -kSpawnJitterXZ, 0.0f, -kSpawnJitterXZ };
        spawnAreaMax = { kSpawnJitterXZ, kSpawnJitterY, kSpawnJitterXZ };
        velocityMin = { -kDriftXZ, kRiseVelMin, -kDriftXZ };
        velocityMax = { kDriftXZ, kRiseVelMax, kDriftXZ };
        acceleration = { 0.0f, kBuoyancyAccelY, 0.0f };

        scaleMin = { kStartScaleMin, kStartScaleMin, kStartScaleMin };
        scaleMax = { kStartScaleMax, kStartScaleMax, kStartScaleMax };
        scaleEndMin = { kEndScaleMin, kEndScaleMin, kEndScaleMin };
        scaleEndMax = { kEndScaleMax, kEndScaleMax, kEndScaleMax };

        colorStartMin = kDefaultStartColor;
        colorStartMax = kDefaultStartColor;
        colorEndMin = kDefaultEndColor;
        colorEndMax = kDefaultEndColor;

        useEaseOutAlpha = true;
    }
};

/// <summary>
/// 地面沿いに広がるソナー波紋・出現衝撃波・拘束発動リング用の平面リングパーティクル設定
/// </summary>
class ZoneBurstRingEffectSetting : public EffectSetting {
public:
    static inline const std::string kEffectName = "ZoneBurstRing";

    ZoneBurstRingEffectSetting() {
        constexpr uint32_t kEmitCount = 1;
        constexpr uint32_t kMaxParticles = 256;
        constexpr float kLifeTimeMin = 0.55f;
        constexpr float kLifeTimeMax = 0.70f;
        constexpr float kStartRadiusScale = 0.18f;
        constexpr float kEndRadiusScale = 1.05f;
        constexpr float kUnitDepthScale = 1.0f;
        constexpr float kHalfPi = std::numbers::pi_v<float> * 0.5f;
        constexpr Vector4 kDefaultStartColor = { 1.0f, 0.65f, 0.20f, 0.85f };
        constexpr Vector4 kDefaultEndColor = { 1.0f, 0.35f, 0.10f, 0.0f };

        name = kEffectName;
        textureName = "gradationLine";
        meshType = "flat_ring";
        isBillboard = false;
        isEmitter = false;
        emitCountMin = kEmitCount;
        emitCountMax = kEmitCount;
        maxParticles = kMaxParticles;
        lifeTimeMin = kLifeTimeMin;
        lifeTimeMax = kLifeTimeMax;

        rotationMin = { kHalfPi, 0.0f, 0.0f };
        rotationMax = { kHalfPi, 0.0f, 0.0f };

        scaleMin = { kStartRadiusScale, kStartRadiusScale, kUnitDepthScale };
        scaleMax = { kStartRadiusScale, kStartRadiusScale, kUnitDepthScale };
        scaleEndMin = { kEndRadiusScale, kEndRadiusScale, kUnitDepthScale };
        scaleEndMax = { kEndRadiusScale, kEndRadiusScale, kUnitDepthScale };

        colorStartMin = kDefaultStartColor;
        colorStartMax = kDefaultStartColor;
        colorEndMin = kDefaultEndColor;
        colorEndMax = kDefaultEndColor;

        useEaseOutScale = true;
        useEaseOutAlpha = true;
    }
};
