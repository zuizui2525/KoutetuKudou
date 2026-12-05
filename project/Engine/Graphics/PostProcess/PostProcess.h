#pragma once
#include <d3d12.h>
#include <memory>
#include <vector>
#include "Engine/Graphics/Texture/RenderTexture.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/PostProcess/IPostProcessPass.h"

/// <summary>
/// ポストプロセス用レンダーターゲットの背景クリアカラープリセット
/// </summary>
enum class PostClearColorMode : int32_t {
    Blue = 0,  // 元々の青背景
    Red = 1,   // デバッグ赤
    Black = 2  // デバッグ黒
};

/// <summary>
/// ポストプロセス管理クラス（マルチパス・パイプライン）
/// </summary>
class PostProcess {
public:
    PostProcess() = default;
    ~PostProcess() = default;

    /// <summary>
    /// 初期化（中間バッファ作成と全パスの登録・初期化）
    /// </summary>
    void Initialize();

    /// <summary>
    /// 描画前処理（メインのレンダーテクスチャを描画ターゲットに設定してクリア）
    /// </summary>
    void PreDraw();

    /// <summary>
    /// 描画後処理（メインレンダーテクスチャのリソース状態を読み込み用に遷移）
    /// </summary>
    void PostDraw();

    /// <summary>
    /// エフェクトをすべて処理し、最終結果をレンダーテクスチャ内に確定する
    /// </summary>
    void ProcessEffects();

    /// <summary>
    /// 2D / UI描画前処理（ポストエフェクト適用後の最終テクスチャをクリアせずにRenderTargetとしてバインド）
    /// </summary>
    void PreDraw2D();

    /// <summary>
    /// 2D / UI描画後処理（最終テクスチャを読み込み用リソース状態へ戻す）
    /// </summary>
    void PostDraw2D();

    /// <summary>
    /// 現在保持している最終結果テクスチャのSRVハンドルを返す（軽量ゲッター）
    /// </summary>
    D3D12_GPU_DESCRIPTOR_HANDLE GetFinalSrvGpuHandle() const;

    /// <summary>
    /// 現在保持している最終結果テクスチャのリソースを返す
    /// </summary>
    ID3D12Resource* GetFinalResource() const;

    /// <summary>
    /// 現在保持している最終結果テクスチャへのポインタを返す
    /// </summary>
    RenderTexture* GetFinalRenderTexture() const;

    /// <summary>
    /// 指定されたレンダーターゲットに最終結果を描画コピーする
    /// </summary>
    void Draw(D3D12_CPU_DESCRIPTOR_HANDLE targetRtv);

    /// <summary>
    /// スワップチェーン（最終画面）への全画面コピー描画
    /// </summary>
    void Draw();

    /// <summary>最終テクスチャを指定レンダーターゲットへコピー描画します（エフェクト再処理なし）。</summary>
    void CopyToSwapChain(D3D12_CPU_DESCRIPTOR_HANDLE targetRtv);
    /// <summary>最終テクスチャを現在のスワップチェーンバックバッファへコピー描画します（エフェクト再処理なし）。</summary>
    void CopyToSwapChain();

    /// <summary>ImGui制御（全パスのImGuiControlを順次呼び出す）</summary>
    void ImGuiControl();

    /// <summary>ポストプロセス制御ウィンドウの表示フラグポインタを取得します。</summary>
    static bool* GetShowWindowPtr() { return &showWindow_; }
    /// <summary>ポストプロセス制御ウィンドウが開いているかを返します。</summary>
    static bool IsWindowOpen() { return showWindow_; }
    /// <summary>ポストプロセス制御ウィンドウの開閉状態を設定します。</summary>
    static void SetWindowOpen(bool open) { showWindow_ = open; }

    /// <summary>背景クリアカラーモードを設定します。</summary>
    void SetClearColorMode(PostClearColorMode mode);

    /// <summary>現在の背景クリアカラーモードを取得します。</summary>
    PostClearColorMode GetClearColorMode() const { return clearColorMode_; }

    /// <summary>グレースケールパスの有効・無効を設定します。</summary>
    void SetGrayscaleActive(bool active);
    /// <summary>グレースケールパスが有効かを返します。</summary>
    bool IsGrayscaleActive() const;

    /// <summary>セピア調パスの有効・無効を設定します。</summary>
    void SetSepiaActive(bool active);
    /// <summary>セピア調パスが有効かを返します。</summary>
    bool IsSepiaActive() const;

    /// <summary>深度ベース遠景ぼかし＆フォグパスの有効・無効を設定します。</summary>
    void SetDepthFogBlurActive(bool active);
    /// <summary>深度ベース遠景ぼかし＆フォグパスが有効かを返します。</summary>
    bool IsDepthFogBlurActive() const;

    /// <summary>ビネットパスの有効・無効を設定します。</summary>
    void SetVignetteActive(bool active);
    /// <summary>ビネットパスが有効かを返します。</summary>
    bool IsVignetteActive() const;

    /// <summary>ボックスフィルタパスの有効・無効を設定します。</summary>
    void SetBoxFilterActive(bool active);
    /// <summary>ボックスフィルタパスが有効かを返します。</summary>
    bool IsBoxFilterActive() const;

    /// <summary>ガウシアンブラー（X/Y）パスの有効・無効を設定します。</summary>
    void SetGaussianBlurActive(bool active);
    /// <summary>ガウシアンブラーパスが有効かを返します。</summary>
    bool IsGaussianBlurActive() const;

    /// <summary>水中エフェクトパスの有効・無効を設定します。</summary>
    void SetUnderwaterActive(bool active);
    /// <summary>水中エフェクトパスが有効かを返します。</summary>
    bool IsUnderwaterActive() const;

    /// <summary>深度アウトラインパスの有効・無効を設定します。</summary>
    void SetDepthOutlineActive(bool active);
    /// <summary>深度アウトラインパスが有効かを返します。</summary>
    bool IsDepthOutlineActive() const;

    /// <summary>ラジアルブラーパスの有効・無効を設定します。</summary>
    void SetRadialBlurActive(bool active);
    /// <summary>ラジアルブラーパスが有効かを返します。</summary>
    bool IsRadialBlurActive() const;

    /// <summary>ディゾルブパスの有効・無効を設定します。</summary>
    void SetDissolveActive(bool active);
    /// <summary>ディゾルブパスが有効かを返します。</summary>
    bool IsDissolveActive() const;

    /// <summary>TV砂嵐ノイズパスの有効・無効を設定します。</summary>
    void SetTVNoiseActive(bool active);
    /// <summary>TV砂嵐ノイズパスが有効かを返します。</summary>
    bool IsTVNoiseActive() const;

    /// <summary>全てのエフェクトを一括で無効化します。</summary>
    void ClearEffects();
    /// <summary>オフスクリーンレンダーテクスチャを指定解像度へリサイズします。</summary>
    void Resize(uint32_t width, uint32_t height);

    /// <summary>深度ベース遠景ぼかし＆フォグのパラメータを一括設定します。</summary>
    void SetDepthFogBlurParams(
        const Vector3& fogColor,
        float fogDensity,
        float fogStart,
        float fogEnd,
        float blurStart,
        float blurEnd,
        float maxBlurRadiusPx,
        float strength);

    /// <summary>ビネットのスケール値を設定します。</summary>
    void SetVignetteScale(float scale);
    /// <summary>ビネットのスケール値を取得します。</summary>
    float GetVignetteScale() const;

    /// <summary>ビネットの減衰指数を設定します。</summary>
    void SetVignetteExponent(float exponent);
    /// <summary>ビネットの減衰指数を取得します。</summary>
    float GetVignetteExponent() const;

    /// <summary>ボックスフィルタのカーネル半径を設定します。</summary>
    void SetBoxFilterKernelRadius(int32_t radius);
    /// <summary>ボックスフィルタのカーネル半径を取得します。</summary>
    int32_t GetBoxFilterKernelRadius() const;

    /// <summary>ガウシアンブラー（X/Y共通）のカーネル半径と標準偏差（σ）を設定します。</summary>
    void SetGaussianBlurParams(int32_t radius, float sigma);
    /// <summary>ガウシアンブラーのカーネル半径を取得します。</summary>
    int32_t GetGaussianBlurKernelRadius() const;
    /// <summary>ガウシアンブラーの標準偏差（σ）を取得します。</summary>
    float GetGaussianBlurSigma() const;

    /// <summary>深度アウトラインの線幅・しきい値・強度倍率・線色を一括設定します。</summary>
    void SetDepthOutlineParams(float width, float threshold, float scale, const Vector3& color);
    /// <summary>深度アウトラインの線幅を取得します。</summary>
    float GetDepthOutlineEdgeWidth() const;
    /// <summary>深度アウトラインの深度差しきい値を取得します。</summary>
    float GetDepthOutlineThreshold() const;
    /// <summary>深度アウトラインの強度倍率を取得します。</summary>
    float GetDepthOutlineScale() const;
    /// <summary>深度アウトラインの線色（RGB）を取得します。</summary>
    Vector3 GetDepthOutlineEdgeColor() const;

    /// <summary>ラジアルブラーの中心UV座標とブラー幅を設定します。</summary>
    void SetRadialBlurParams(const Vector2& center, float blurWidth);
    /// <summary>ラジアルブラーの中心UV座標を取得します。</summary>
    Vector2 GetRadialBlurCenter() const;
    /// <summary>ラジアルブラーのブラー幅を取得します。</summary>
    float GetRadialBlurWidth() const;

    /// <summary>ディゾルブのしきい値・境界幅・境界色を一括設定します。</summary>
    void SetDissolveParams(float threshold, float edgeWidth, const Vector3& edgeColor);
    /// <summary>ディゾルブのしきい値を取得します。</summary>
    float GetDissolveThreshold() const;
    /// <summary>ディゾルブの境界幅を取得します。</summary>
    float GetDissolveEdgeWidth() const;
    /// <summary>ディゾルブの境界色（RGB）を取得します。</summary>
    Vector3 GetDissolveEdgeColor() const;
    /// <summary>ディゾルブで使用するノイズパターンインデックスを設定します。</summary>
    void SetDissolveActiveNoiseIndex(int32_t index);
    /// <summary>ディゾルブで使用中のノイズパターンインデックスを取得します。</summary>
    int32_t GetDissolveActiveNoiseIndex() const;

    /// <summary>TV砂嵐ノイズの強度（0.0〜1.0）を設定します。</summary>
    void SetTVNoiseStrength(float strength);
    /// <summary>TV砂嵐ノイズの強度を取得します。</summary>
    float GetTVNoiseStrength() const;

private:
    /// <summary>指定インデックスのパスの有効状態を切り替えてログ出力します。</summary>
    void SetPassActive(size_t index, bool active, const wchar_t* label);
    /// <summary>指定インデックスのパスが有効かを返します。</summary>
    bool IsPassActive(size_t index) const;
    /// <summary>指定インデックスのパスを派生型ポインタとして取得します。</summary>
    template <typename T>
    T* GetPassAs(size_t index) const {
        return (passes_.size() > index) ? dynamic_cast<T*>(passes_[index].get()) : nullptr;
    }

    static inline bool showWindow_ = false;

    std::unique_ptr<RenderTexture> renderTexture_;
    std::unique_ptr<RenderTexture> renderTextureTemp_; // ピンポン用の中間テクスチャ
    PostClearColorMode clearColorMode_ = PostClearColorMode::Black;

    // ポストプロセスの各パスをリストで保持します
    std::vector<std::unique_ptr<IPostProcessPass>> passes_;
};
