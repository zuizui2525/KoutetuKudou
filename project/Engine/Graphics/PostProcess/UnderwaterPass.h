#pragma once
#include "Engine/Graphics/PostProcess/IPostProcessPass.h"
#include "Engine/Graphics/PSO/Shader/ShaderProgram.h"
#include "Engine/Math/MathStructs.h"
#include <wrl.h>

/// <summary>
/// 水中ポストプロセスパス（ゆらぎ歪み・ガウスぼかし・任意の水色ティント合成）
/// </summary>
class UnderwaterPass : public IPostProcessPass {
public:
    UnderwaterPass() = default;
    ~UnderwaterPass() override = default;

    void Initialize(ID3D12Device* device) override;
    void Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE inputSRV) override;
    void ImGuiControl() override;

    bool IsActive() const override { return isActive_; }
    void SetActive(bool active) override { isActive_ = active; }

    /// <summary>水面ゆらぎ歪みの強度を設定します。</summary>
    void SetDistortionStrength(float strength) { if (paramsData_) { paramsData_->distortionStrength = strength; } }
    /// <summary>水面ゆらぎ歪みの強度を取得します。</summary>
    float GetDistortionStrength() const { return paramsData_ ? paramsData_->distortionStrength : 0.0f; }

    /// <summary>水面ゆらぎ歪みの空間周波数を設定します。</summary>
    void SetDistortionFrequency(float freq) { if (paramsData_) { paramsData_->distortionFrequency = freq; } }
    /// <summary>水面ゆらぎ歪みの空間周波数を取得します。</summary>
    float GetDistortionFrequency() const { return paramsData_ ? paramsData_->distortionFrequency : 0.0f; }

    /// <summary>水中ブラーの強度を設定します。</summary>
    void SetBlurStrength(float strength) { if (paramsData_) { paramsData_->blurStrength = strength; } }
    /// <summary>水中ブラーの強度を取得します。</summary>
    float GetBlurStrength() const { return paramsData_ ? paramsData_->blurStrength : 0.0f; }

    /// <summary>水中ブラーのブレンド重みを設定します。</summary>
    void SetBlurWeight(float weight) { if (paramsData_) { paramsData_->blurWeight = weight; } }
    /// <summary>水中ブラーのブレンド重みを取得します。</summary>
    float GetBlurWeight() const { return paramsData_ ? paramsData_->blurWeight : 0.0f; }

    /// <summary>水色ティントの適用強度を設定します。</summary>
    void SetWaterColorIntensity(float intensity) { if (paramsData_) { paramsData_->waterColorIntensity = intensity; } }
    /// <summary>水色ティントの適用強度を取得します。</summary>
    float GetWaterColorIntensity() const { return paramsData_ ? paramsData_->waterColorIntensity : 0.0f; }

    /// <summary>水色ティントのRGBカラーを設定します。</summary>
    void SetWaterColor(const Vector3& color) { if (paramsData_) { paramsData_->waterColor = color; } }
    /// <summary>水色ティントのRGBカラーを取得します。</summary>
    Vector3 GetWaterColor() const { return paramsData_ ? paramsData_->waterColor : Vector3{0.0f, 0.0f, 0.0f}; }

private:
    struct UnderwaterParams {
        float time;
        float distortionStrength;
        float distortionFrequency;
        float blurStrength;
        float blurWeight;
        float waterColorIntensity;
        Vector2 pad; // 16バイトアライメント用パディング（8バイト）
        Vector3 waterColor;
        float pad2;  // 16バイトアライメント用パディング（4バイト）
    };

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
    ShaderProgram shaderProgram_;

    // パラメータ用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> paramsResource_;
    UnderwaterParams* paramsData_ = nullptr;

    bool isActive_ = false;
    float accumTime_ = 0.0f;
};
