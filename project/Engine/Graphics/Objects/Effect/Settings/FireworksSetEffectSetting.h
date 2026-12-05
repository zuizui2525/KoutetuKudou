#pragma once
#include "EffectSetting.h"

/// <summary>
/// 花火一式（打ち上げ・炸裂・火花を連鎖させる親エフェクト）設定
/// </summary>
class FireworksSetEffectSetting : public EffectSetting {
public:
    FireworksSetEffectSetting() {
        name = "FireworksSet";
        meshType = "cube";
        isBillboard = false;

        constexpr float kTrailIntervalSec = 1.0f / 60.0f;
        // --- 連鎖（子パーティクル）機能 ---
        trailEffectName = "FireworksFlame";   // 移動中に火の粉を生成
        trailFrequency = kTrailIntervalSec;   // 60 FPS 基準で毎フレーム生成
        onDeathEffectName = "FireworksBurst"; // 消滅時に炸裂エフェクトを連鎖発生

        // --- 親玉の動き設定 ---
        emitCountMin = 1;
        emitCountMax = 1;

        // 寿命は1.5秒（この時間分だけ上に飛んでから爆発する）
        lifeTimeMin = 1.5f;
        lifeTimeMax = 1.5f;

        // 真上（Y軸プラス方向）に一定速度で飛ぶ
        velocityMin = { 0.0f, 15.0f, 0.0f };
        velocityMax = { 0.0f, 15.0f, 0.0f };

        // 親玉自身は透明
        scaleMin = { 0.0f, 0.0f, 0.0f };
        scaleMax = { 0.0f, 0.0f, 0.0f };
        scaleEndMin = { 0.0f, 0.0f, 0.0f };
        scaleEndMax = { 0.0f, 0.0f, 0.0f };

        colorStartMin = { 0.0f, 0.0f, 0.0f, 0.0f };
        colorStartMax = { 0.0f, 0.0f, 0.0f, 0.0f };
    }
};
