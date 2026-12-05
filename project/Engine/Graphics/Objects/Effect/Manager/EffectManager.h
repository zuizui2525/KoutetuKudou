#pragma once
#include "../Settings/EffectSetting.h"
#include "../Core/BaseParticleObject.h"
#include <unordered_map>
#include <vector>
#include <memory>
#include <string>

class GPUParticleObject;

/// <summary>
/// CPU／GPUパーティクルエフェクトの登録・再生・更新・描画を統括するシングルトンマネージャークラス
/// </summary>
class EffectManager {
public:
    /// <summary>EffectManager のシングルトンインスタンスを取得します。</summary>
    static EffectManager* GetInstance();

    /// <summary>GPUパーティクルを生成し、標準エフェクトを登録して初期化します。</summary>
    void Initialize();
    /// <summary>登録エフェクトとGPUパーティクルを解放します。</summary>
    void Finalize();
    /// <summary>全エフェクトの更新処理を実行します。</summary>
    void Update();
    /// <summary>ポーズ中の行列再計算のみを実行します。</summary>
    void UpdateMatrices();
    /// <summary>登録順に全エフェクトを描画します。</summary>
    void Draw();

    /// <summary>エフェクト一覧・テスト再生用のImGuiコントロールを描画します。</summary>
    void ImGuiControl(const std::string& name);

    /// <summary>エフェクト一覧ウィンドウの表示フラグポインタを取得します。</summary>
    static bool* GetShowListWindowPtr() { return &showListWindow_; }
    /// <summary>エフェクト一覧ウィンドウが開いているかを返します。</summary>
    static bool IsListWindowOpen() { return showListWindow_; }
    /// <summary>エフェクト一覧ウィンドウの開閉状態を設定します。</summary>
    static void SetListWindowOpen(bool open) { showListWindow_ = open; }

    /// <summary>エフェクト設定を登録し、対応するパーティクルオブジェクトを生成します。</summary>
    void RegisterEffect(const EffectSetting& setting);

    /// <summary>登録済みエフェクトを2D空間で再生します。</summary>
    void PlayEffect2D(const std::string& name, const EffectPlayParam& param);

    /// <summary>登録済みエフェクトを3D空間で再生します。</summary>
    void PlayEffect3D(const std::string& name, const EffectPlayParam& param);

    /// <summary>登録済みのエフェクトオブジェクトを取得します（未登録時は nullptr）。</summary>
    BaseParticleObject* GetEffect(const std::string& name);

    /// <summary>指定エフェクトのエミッター発生を停止します。</summary>
    void StopEffect(const std::string& name);

    /// <summary>指定エフェクトの生存中パーティクルをすべて即座に消去します。</summary>
    void ClearEffect(const std::string& name);

    /// <summary>全CPUパーティクルへ適用するカメラ距離フェード（開始距離・完全減衰距離・適用強度）を設定します。</summary>
    void SetDistanceFade(float startDist, float endDist, float strength);

    /// <summary>指定座標・粒子数でGPUパーティクルエフェクトを再生します。</summary>
    void PlayGPUEffect(const Vector3& position, uint32_t count = 1000);
    /// <summary>共有GPUパーティクルオブジェクトを取得します。</summary>
    GPUParticleObject* GetGPUParticle() { return gpuParticle_.get(); }

private:
    EffectManager() = default;
    ~EffectManager() = default;
    EffectManager(const EffectManager&) = delete;
    EffectManager& operator=(const EffectManager&) = delete;

    std::unordered_map<std::string, std::unique_ptr<BaseParticleObject>> effectMap_;
    std::vector<std::string> effectDrawOrder_; // 描画順をビルド・実行環境によらず登録順で固定
    std::unique_ptr<GPUParticleObject> gpuParticle_;
    bool isWindowOpen_ = false;
    static inline bool showListWindow_ = true;
};
