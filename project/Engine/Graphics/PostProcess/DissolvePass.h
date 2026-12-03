#pragma once
#include "Engine/Graphics/PostProcess/IPostProcessPass.h"
#include "Engine/Graphics/PSO/Shader/ShaderProgram.h"
#include "Engine/Math/MathStructs.h"
#include <wrl.h>

/// <summary>
/// ディゾルブポストプロセスパス
/// </summary>
class DissolvePass : public IPostProcessPass {
public:
    DissolvePass() = default;
    ~DissolvePass() override = default;

    void Initialize(ID3D12Device* device) override;
    void Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE inputSRV) override;
    void ImGuiControl() override;

    bool IsActive() const override { return isActive_; }
    void SetActive(bool active) override { isActive_ = active; }

    /// <summary>ディゾルブの進行しきい値（0.0〜1.0）を設定します。</summary>
    void SetThreshold(float threshold);
    /// <summary>ディゾルブの進行しきい値を取得します。</summary>
    float GetThreshold() const;

    /// <summary>溶解境界の縁幅を設定します。</summary>
    void SetEdgeWidth(float width);
    /// <summary>溶解境界の縁幅を取得します。</summary>
    float GetEdgeWidth() const;

    /// <summary>溶解境界の発光RGBカラーを設定します。</summary>
    void SetEdgeColor(const Vector3& color);
    /// <summary>溶解境界の発光RGBカラーを取得します。</summary>
    Vector3 GetEdgeColor() const;

    /// <summary>使用するノイズパターンテクスチャのインデックスを設定します。</summary>
    void SetActiveNoiseIndex(int32_t index);
    /// <summary>現在選択中のノイズパターンインデックスを取得します。</summary>
    int32_t GetActiveNoiseIndex() const;

private:
    // 定数バッファアライメント（16バイト）
    struct DissolveParams {
        float threshold;   // しきい値
        float edgeWidth;   // 境界線幅
        Vector2 pad;       // パディング
        Vector3 edgeColor; // 境界色
        float pad2;        // パディング
    };

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
    ShaderProgram shaderProgram_;

    // 定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> paramsResource_;
    DissolveParams* paramsData_ = nullptr;

    bool isActive_ = false;
    int32_t activeNoiseIndex_ = 0;
};
