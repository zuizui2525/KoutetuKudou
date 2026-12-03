#pragma once
#include "Engine/Graphics/Objects/Effect/Manager/EffectManager.h"

/// <summary>
/// エフェクトの初期設定と登録を一元管理するファクトリクラス
/// </summary>
class EffectFactory {
public:
    /// <summary>EffectFactory のシングルトンインスタンスを取得します。</summary>
    static EffectFactory* GetInstance();

    /// <summary>標準で用意している各種エフェクト設定を EffectManager へ一括登録します。</summary>
    void RegisterAllEffects();

private:
    EffectFactory() = default;
    ~EffectFactory() = default;
    EffectFactory(const EffectFactory&) = delete;
    EffectFactory& operator=(const EffectFactory&) = delete;
};
