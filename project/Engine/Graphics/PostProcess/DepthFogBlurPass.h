#pragma once
#include "Engine/Graphics/PostProcess/IPostProcessPass.h"
#include "Engine/Graphics/PSO/Shader/ShaderProgram.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <wrl.h>

/// <summary>
/// 深度（Depth）に応じて遠景をぼかし、暗闇の霧（フォグ）へ溶け込ませるポストプロセスパス
/// </summary>
class DepthFogBlurPass : public IPostProcessPass {
public:
    DepthFogBlurPass() = default;
    ~DepthFogBlurPass() override = default;

    void Initialize(ID3D12Device* device) override;
    void Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE inputSRV) override;
    void ImGuiControl() override;

    bool IsActive() const override { return isActive_; }
    void SetActive(bool active) override { isActive_ = active; }

    /// <summary>フォグカラー（RGB）を設定します。</summary>
    void SetFogColor(const Vector3& color) {
        if (paramsData_) {
            paramsData_->fogColor = color;
        }
    }
    /// <summary>フォグカラー（RGB）を取得します。</summary>
    Vector3 GetFogColor() const { return paramsData_ ? paramsData_->fogColor : Vector3{ 0.0f, 0.0f, 0.0f }; }

    /// <summary>フォグの最大適用濃度（0.0〜1.0）を設定します。</summary>
    void SetFogDensity(float density) { if (paramsData_) { paramsData_->fogDensity = density; } }
    /// <summary>フォグの最大適用濃度を取得します。</summary>
    float GetFogDensity() const { return paramsData_ ? paramsData_->fogDensity : 0.0f; }

    /// <summary>フォグの開始距離・完全到達距離（m）を設定します。</summary>
    void SetFogRange(float startDist, float endDist) {
        if (paramsData_) {
            paramsData_->fogStart = startDist;
            paramsData_->fogEnd = endDist;
        }
    }
    /// <summary>フォグ開始距離（m）を取得します。</summary>
    float GetFogStart() const { return paramsData_ ? paramsData_->fogStart : 0.0f; }
    /// <summary>フォグ終了距離（m）を取得します。</summary>
    float GetFogEnd() const { return paramsData_ ? paramsData_->fogEnd : 0.0f; }

    /// <summary>遠景ぼかしの開始距離・最大距離（m）と最大半径（px）を設定します。</summary>
    void SetBlurRange(float startDist, float endDist, float maxRadiusPx) {
        if (paramsData_) {
            paramsData_->blurStart = startDist;
            paramsData_->blurEnd = endDist;
            paramsData_->maxBlurRadiusPx = maxRadiusPx;
        }
    }
    /// <summary>遠景ぼかし開始距離（m）を取得します。</summary>
    float GetBlurStart() const { return paramsData_ ? paramsData_->blurStart : 0.0f; }
    /// <summary>遠景ぼかし最大距離（m）を取得します。</summary>
    float GetBlurEnd() const { return paramsData_ ? paramsData_->blurEnd : 0.0f; }
    /// <summary>遠景ぼかし最大半径（px）を取得します。</summary>
    float GetMaxBlurRadiusPx() const { return paramsData_ ? paramsData_->maxBlurRadiusPx : 0.0f; }

    /// <summary>エフェクト全体の適用強度（0.0〜1.0、フェード連動用）を設定します。</summary>
    void SetStrength(float strength) { if (paramsData_) { paramsData_->strength = strength; } }
    /// <summary>エフェクト全体の適用強度を取得します。</summary>
    float GetStrength() const { return paramsData_ ? paramsData_->strength : 0.0f; }

private:
    /// <summary>深度テクスチャ用の SRV を生成または再生成します。</summary>
    void UpdateDepthSrv(ID3D12Device* device, ID3D12Resource* depthResource);

    // 定数バッファ構造体（16バイトアライメント）
    struct DepthFogBlurParams {
        Matrix4x4 projectionInverse;
        Vector3 fogColor;
        float fogDensity;
        float fogStart;
        float fogEnd;
        float blurStart;
        float blurEnd;
        float maxBlurRadiusPx;
        float strength;
        float pad[2];
    };

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
    ShaderProgram shaderProgram_;

    Microsoft::WRL::ComPtr<ID3D12Resource> paramsResource_;
    DepthFogBlurParams* paramsData_ = nullptr;

    D3D12_CPU_DESCRIPTOR_HANDLE depthSrvCpu_{};
    D3D12_GPU_DESCRIPTOR_HANDLE depthSrvGpu_{};
    ID3D12Resource* lastDepthResource_ = nullptr;

    bool isActive_ = false;
};
