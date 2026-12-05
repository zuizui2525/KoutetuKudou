#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include <memory>
#include <cstdint>
#include "Engine/Math/MathStructs.h"

/// <summary>
/// テキスト文字列からDirectX 12テクスチャを動的生成・キャッシュ管理するジェネレータ
/// Windows GDI による高品質フォントレンダリングを行い、白文字＋アルファチャンネルのテクスチャを生成します。
/// </summary>
class TextTextureGenerator {
public:
    TextTextureGenerator();
    ~TextTextureGenerator();

    /// <summary>
    /// テキスト設定からテクスチャを生成します（パラメータに変更がなければキャッシュを維持）。
    /// </summary>
    /// <param name="text">表示文字列 (UTF-8)</param>
    /// <param name="fontName">フォントファミリ名 (例: "Yu Gothic UI", "Meiryo", "Arial")</param>
    /// <param name="fontSize">フォントサイズ (pt/px)</param>
    /// <param name="alignment">揃え (0: 左揃え, 1: 中央揃え, 2: 右揃え)</param>
    /// <param name="isBold">太字フラグ</param>
    /// <param name="isItalic">斜体フラグ</param>
    /// <param name="enableOutline">アウトライン（縁取り）有効フラグ</param>
    /// <param name="outlineColor">アウトライン色 (RGBA)</param>
    /// <param name="outlineWidth">アウトラインの太さ (ピクセル単位)</param>
    /// <param name="textColor">テキスト本体色 (RGBA, アウトライン有効時に使用)</param>
    /// <returns>テクスチャが更新または新規生成された場合は true、キャッシュ維持の場合は false</returns>
    bool Generate(
        const std::string& text,
        const std::string& fontName = "Yu Gothic UI",
        float fontSize = 32.0f,
        int alignment = 0,
        bool isBold = false,
        bool isItalic = false,
        bool enableOutline = false,
        const Vector4& outlineColor = { 0.0f, 0.0f, 0.0f, 1.0f },
        float outlineWidth = 2.0f,
        const Vector4& textColor = { 1.0f, 1.0f, 1.0f, 1.0f }
    );

    /// <summary>生成されたテクスチャのGPUディスクリプタハンドルを取得します。</summary>
    D3D12_GPU_DESCRIPTOR_HANDLE GetGpuHandle() const { return gpuHandle_; }

    /// <summary>生成されたテクスチャの幅（ピクセル）を取得します。</summary>
    uint32_t GetWidth() const { return textureWidth_; }

    /// <summary>生成されたテクスチャの高さ（ピクセル）を取得します。</summary>
    uint32_t GetHeight() const { return textureHeight_; }

    /// <summary>生成されたテクスチャリソースを取得します。</summary>
    ID3D12Resource* GetResource() const { return textureResource_.Get(); }

    /// <summary>テクスチャが有効に生成されているかを返します。</summary>
    bool IsValid() const { return textureResource_ != nullptr && gpuHandle_.ptr != 0; }

private:
    bool IsCacheMatched(
        const std::string& text,
        const std::string& fontName,
        float fontSize,
        int alignment,
        bool isBold,
        bool isItalic,
        bool enableOutline,
        const Vector4& outlineColor,
        float outlineWidth,
        const Vector4& textColor) const;

    void UploadTextureAndUpdateSrv(
        ID3D12Device* device,
        ID3D12CommandQueue* commandQueue,
        ID3D12DescriptorHeap* srvHeap,
        const uint8_t* rgbaPixels,
        uint32_t bmpWidth,
        uint32_t bmpHeight);

    // 定数定義
    static constexpr uint32_t kInvalidDescriptorIndex = 0xFFFFFFFF;
    static constexpr uint32_t kMinTextureDimension = 4;
    static constexpr uint32_t kPaddingPixels = 4;
    static constexpr uint32_t kBitsPerPixel = 32;
    static constexpr uint32_t kBytesPerPixel = 4;

    // 前回の生成パラメータ（キャッシュ比較用）
    std::string cachedText_ = "";
    std::string cachedFontName_ = "";
    float cachedFontSize_ = 0.0f;
    int cachedAlignment_ = -1;
    bool cachedIsBold_ = false;
    bool cachedIsItalic_ = false;
    bool cachedEnableOutline_ = false;
    Vector4 cachedOutlineColor_ = { 0.0f, 0.0f, 0.0f, 1.0f };
    float cachedOutlineWidth_ = 0.0f;
    Vector4 cachedTextColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };

    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> textureResource_;
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle_{};
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle_{};
    uint32_t descriptorIndex_ = kInvalidDescriptorIndex;

    uint32_t textureWidth_ = 0;
    uint32_t textureHeight_ = 0;
};
