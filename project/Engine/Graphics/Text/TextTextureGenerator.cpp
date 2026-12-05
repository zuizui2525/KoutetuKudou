#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Zuizui.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/Utils/DxUtils.h"
#include "Engine/Base/Utils/StringUtility.h"
#include "Engine/Base/DeferredRelease/DeferredReleaseManager.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include <vector>
#include <algorithm>
#include <cassert>
#include <cmath>

namespace {
    // GDI描画・テクスチャ定数
    constexpr UINT kAlignmentLeft = 0;
    constexpr UINT kAlignmentCenter = 1;
    constexpr UINT kAlignmentRight = 2;

    constexpr float kPointsToPixelsFactor = 1.333333f;
    constexpr UINT kRowPitchAlignment = D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;
    constexpr UINT kMipLevels = 1;
    constexpr UINT kArraySize = 1;
    constexpr UINT kSampleCount = 1;
    constexpr uint32_t kBytesPerPixelLocal = 4;
    constexpr uint8_t kWhiteChannel = 255;

    // アウトライン描画用定数
    constexpr float kOutlineAntiAliasFeather = 0.5f;
    constexpr float kByteToFloatScale = 1.0f / 255.0f;
    constexpr float kFloatToByteScale = 255.0f;
    constexpr float kAlphaEpsilonThreshold = 0.0001f;

    std::vector<uint8_t> ConvertGdiBitsToPlainRgba(
        const uint8_t* srcBits,
        uint32_t width,
        uint32_t height) {
        std::vector<uint8_t> rgba(static_cast<size_t>(width) * height * kBytesPerPixelLocal, 0);
        for (uint32_t y = 0; y < height; ++y) {
            for (uint32_t x = 0; x < width; ++x) {
                const size_t idx = (static_cast<size_t>(y) * width + x) * kBytesPerPixelLocal;
                const uint8_t alpha = (std::max)({ srcBits[idx + 2], srcBits[idx + 1], srcBits[idx + 0] });
                rgba[idx + 0] = kWhiteChannel;
                rgba[idx + 1] = kWhiteChannel;
                rgba[idx + 2] = kWhiteChannel;
                rgba[idx + 3] = alpha;
            }
        }
        return rgba;
    }

    std::vector<uint8_t> BuildDilatedOutlineAlpha(
        const std::vector<uint8_t>& textAlpha,
        uint32_t width,
        uint32_t height,
        float outlineWidth) {
        std::vector<uint8_t> outlineAlpha(static_cast<size_t>(width) * height, 0);
        const int radiusInt = static_cast<int>(std::ceil(outlineWidth));
        const float maxSearchDist = outlineWidth + kOutlineAntiAliasFeather;
        const float maxSearchDistSq = maxSearchDist * maxSearchDist;
        const int widthInt = static_cast<int>(width);
        const int heightInt = static_cast<int>(height);

        for (int y = 0; y < heightInt; ++y) {
            for (int x = 0; x < widthInt; ++x) {
                float maxSampledAlpha = 0.0f;
                const int minDy = (std::max)(-radiusInt, -y);
                const int maxDy = (std::min)(radiusInt, heightInt - 1 - y);
                const int minDx = (std::max)(-radiusInt, -x);
                const int maxDx = (std::min)(radiusInt, widthInt - 1 - x);

                for (int dy = minDy; dy <= maxDy; ++dy) {
                    const size_t rowOffset = static_cast<size_t>(y + dy) * width;
                    for (int dx = minDx; dx <= maxDx; ++dx) {
                        const float distSq = static_cast<float>(dx * dx + dy * dy);
                        if (distSq > maxSearchDistSq) continue;

                        const float dist = std::sqrt(distSq);
                        float factor = 1.0f;
                        if (dist > outlineWidth - kOutlineAntiAliasFeather) {
                            factor = (maxSearchDist - dist) / (kOutlineAntiAliasFeather * 2.0f);
                            factor = std::clamp(factor, 0.0f, 1.0f);
                        }
                        const float sampleVal = static_cast<float>(textAlpha[rowOffset + static_cast<size_t>(x + dx)]) * factor;
                        if (sampleVal > maxSampledAlpha) {
                            maxSampledAlpha = sampleVal;
                        }
                    }
                }
                outlineAlpha[static_cast<size_t>(y) * width + static_cast<size_t>(x)] =
                    static_cast<uint8_t>(std::clamp(maxSampledAlpha, 0.0f, kFloatToByteScale));
            }
        }
        return outlineAlpha;
    }

    std::vector<uint8_t> ConvertGdiBitsToOutlinedRgba(
        const uint8_t* srcBits,
        uint32_t width,
        uint32_t height,
        const Vector4& textColor,
        const Vector4& outlineColor,
        float outlineWidth) {
        std::vector<uint8_t> textAlpha(static_cast<size_t>(width) * height, 0);
        for (uint32_t y = 0; y < height; ++y) {
            for (uint32_t x = 0; x < width; ++x) {
                const size_t pixelIdx = static_cast<size_t>(y) * width + x;
                const size_t srcIdx = pixelIdx * kBytesPerPixelLocal;
                textAlpha[pixelIdx] = (std::max)({ srcBits[srcIdx + 2], srcBits[srcIdx + 1], srcBits[srcIdx + 0] });
            }
        }

        const std::vector<uint8_t> outlineAlpha = BuildDilatedOutlineAlpha(textAlpha, width, height, outlineWidth);
        std::vector<uint8_t> rgba(static_cast<size_t>(width) * height * kBytesPerPixelLocal, 0);

        for (uint32_t y = 0; y < height; ++y) {
            for (uint32_t x = 0; x < width; ++x) {
                const size_t pixelIdx = static_cast<size_t>(y) * width + x;
                const size_t outIdx = pixelIdx * kBytesPerPixelLocal;

                const float textA = static_cast<float>(textAlpha[pixelIdx]) * kByteToFloatScale;
                const float outA = (static_cast<float>(outlineAlpha[pixelIdx]) * kByteToFloatScale) * outlineColor.w;
                const float visibleOutA = outA * (1.0f - textA);
                const float finalA = textA + visibleOutA;

                if (finalA <= kAlphaEpsilonThreshold) continue;

                const float finalR = (textColor.x * textA + outlineColor.x * visibleOutA) / finalA;
                const float finalG = (textColor.y * textA + outlineColor.y * visibleOutA) / finalA;
                const float finalB = (textColor.z * textA + outlineColor.z * visibleOutA) / finalA;
                rgba[outIdx + 0] = static_cast<uint8_t>(std::clamp(finalR * kFloatToByteScale, 0.0f, kFloatToByteScale));
                rgba[outIdx + 1] = static_cast<uint8_t>(std::clamp(finalG * kFloatToByteScale, 0.0f, kFloatToByteScale));
                rgba[outIdx + 2] = static_cast<uint8_t>(std::clamp(finalB * kFloatToByteScale, 0.0f, kFloatToByteScale));
                rgba[outIdx + 3] = static_cast<uint8_t>(std::clamp(finalA * kFloatToByteScale, 0.0f, kFloatToByteScale));
            }
        }
        return rgba;
    }

    std::vector<uint8_t> RasterizeTextToRgba(
        const std::string& text,
        const std::string& fontName,
        float fontSize,
        int alignment,
        bool isBold,
        bool isItalic,
        bool enableOutline,
        const Vector4& outlineColor,
        float outlineWidth,
        const Vector4& textColor,
        uint32_t paddingPixels,
        uint32_t minDimension,
        uint32_t bitsPerPixel,
        uint32_t& outWidth,
        uint32_t& outHeight) {
        const std::wstring textW = ConvertString(text);
        const std::wstring fontNameW = ConvertString(fontName);

        HDC hdc = CreateCompatibleDC(nullptr);
        assert(hdc != nullptr);

        int fontHeight = static_cast<int>(fontSize * kPointsToPixelsFactor);
        if (fontHeight <= 0) {
            fontHeight = static_cast<int>(fontSize);
        }

        HFONT hFont = CreateFontW(
            -fontHeight, 0, 0, 0,
            isBold ? FW_BOLD : FW_NORMAL,
            isItalic ? TRUE : FALSE,
            FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
            fontNameW.c_str());
        HGDIOBJ hOldFont = SelectObject(hdc, hFont);

        RECT calcRect = { 0, 0, 0, 0 };
        if (!textW.empty()) {
            DrawTextW(hdc, textW.c_str(), -1, &calcRect, DT_CALCRECT | DT_NOPREFIX);
        }

        const uint32_t contentWidth = static_cast<uint32_t>((std::max)(0L, calcRect.right - calcRect.left));
        const uint32_t contentHeight = static_cast<uint32_t>((std::max)(0L, calcRect.bottom - calcRect.top));
        const uint32_t outlineMargin = (enableOutline && outlineWidth > 0.0f)
            ? static_cast<uint32_t>(std::ceil(outlineWidth))
            : 0;
        const uint32_t totalPadding = paddingPixels + outlineMargin;
        outWidth = (std::max)(minDimension, contentWidth + totalPadding * 2);
        outHeight = (std::max)(minDimension, contentHeight + totalPadding * 2);

        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = static_cast<LONG>(outWidth);
        bmi.bmiHeader.biHeight = -static_cast<LONG>(outHeight);
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = static_cast<WORD>(bitsPerPixel);
        bmi.bmiHeader.biCompression = BI_RGB;

        void* pBits = nullptr;
        HBITMAP hBitmap = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
        assert(hBitmap != nullptr && pBits != nullptr);
        HGDIOBJ hOldBmp = SelectObject(hdc, hBitmap);
        memset(pBits, 0, static_cast<size_t>(outWidth) * outHeight * kBytesPerPixelLocal);

        if (!textW.empty()) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(kWhiteChannel, kWhiteChannel, kWhiteChannel));
            UINT alignFlags = DT_LEFT;
            if (alignment == static_cast<int>(kAlignmentCenter)) {
                alignFlags = DT_CENTER;
            } else if (alignment == static_cast<int>(kAlignmentRight)) {
                alignFlags = DT_RIGHT;
            }

            RECT drawRect = {
                static_cast<LONG>(totalPadding),
                static_cast<LONG>(totalPadding),
                static_cast<LONG>(outWidth - totalPadding),
                static_cast<LONG>(outHeight - totalPadding)
            };
            DrawTextW(hdc, textW.c_str(), -1, &drawRect, alignFlags | DT_NOPREFIX);
        }

        GdiFlush();

        const uint8_t* srcBits = static_cast<const uint8_t*>(pBits);
        std::vector<uint8_t> rgbaPixels = enableOutline
            ? ConvertGdiBitsToOutlinedRgba(srcBits, outWidth, outHeight, textColor, outlineColor, outlineWidth)
            : ConvertGdiBitsToPlainRgba(srcBits, outWidth, outHeight);

        SelectObject(hdc, hOldBmp);
        SelectObject(hdc, hOldFont);
        DeleteObject(hBitmap);
        DeleteObject(hFont);
        DeleteDC(hdc);

        return rgbaPixels;
    }
}

TextTextureGenerator::TextTextureGenerator() = default;

TextTextureGenerator::~TextTextureGenerator() {
    if (descriptorIndex_ != kInvalidDescriptorIndex) {
        if (auto* texMgr = TextureResource::GetTextureManager()) {
            texMgr->FreeDescriptorIndex(descriptorIndex_);
        }
        descriptorIndex_ = kInvalidDescriptorIndex;
    }
    if (textureResource_) {
        DeferredReleaseManager::GetInstance()->Enqueue(std::move(textureResource_));
    }
}

bool TextTextureGenerator::IsCacheMatched(
    const std::string& text,
    const std::string& fontName,
    float fontSize,
    int alignment,
    bool isBold,
    bool isItalic,
    bool enableOutline,
    const Vector4& outlineColor,
    float outlineWidth,
    const Vector4& textColor) const {
    if (!textureResource_) return false;
    if (cachedText_ != text ||
        cachedFontName_ != fontName ||
        cachedFontSize_ != fontSize ||
        cachedAlignment_ != alignment ||
        cachedIsBold_ != isBold ||
        cachedIsItalic_ != isItalic ||
        cachedEnableOutline_ != enableOutline) {
        return false;
    }
    if (!enableOutline) return true;

    return cachedOutlineColor_.x == outlineColor.x &&
           cachedOutlineColor_.y == outlineColor.y &&
           cachedOutlineColor_.z == outlineColor.z &&
           cachedOutlineColor_.w == outlineColor.w &&
           cachedOutlineWidth_ == outlineWidth &&
           cachedTextColor_.x == textColor.x &&
           cachedTextColor_.y == textColor.y &&
           cachedTextColor_.z == textColor.z;
}

void TextTextureGenerator::UploadTextureAndUpdateSrv(
    ID3D12Device* device,
    ID3D12CommandQueue* commandQueue,
    ID3D12DescriptorHeap* srvHeap,
    const uint8_t* rgbaPixels,
    uint32_t bmpWidth,
    uint32_t bmpHeight) {
    D3D12_RESOURCE_DESC texDesc{};
    texDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    texDesc.Width = bmpWidth;
    texDesc.Height = bmpHeight;
    texDesc.DepthOrArraySize = kArraySize;
    texDesc.MipLevels = kMipLevels;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texDesc.SampleDesc.Count = kSampleCount;
    texDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

    D3D12_HEAP_PROPERTIES defaultHeapProps{};
    defaultHeapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    Microsoft::WRL::ComPtr<ID3D12Resource> newTexture;
    HRESULT hr = device->CreateCommittedResource(
        &defaultHeapProps, D3D12_HEAP_FLAG_NONE, &texDesc,
        D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&newTexture));
    assert(SUCCEEDED(hr));

    const UINT rowPitch = (bmpWidth * kBytesPerPixel + kRowPitchAlignment - 1) & ~(kRowPitchAlignment - 1);
    const UINT uploadBufferSize = rowPitch * bmpHeight;
    Microsoft::WRL::ComPtr<ID3D12Resource> uploadBuffer = DxUtils::CreateBufferResource(device, uploadBufferSize);

    uint8_t* pMappedUpload = nullptr;
    hr = uploadBuffer->Map(0, nullptr, reinterpret_cast<void**>(&pMappedUpload));
    assert(SUCCEEDED(hr));
    for (uint32_t y = 0; y < bmpHeight; ++y) {
        memcpy(
            pMappedUpload + (static_cast<size_t>(y) * rowPitch),
            rgbaPixels + (static_cast<size_t>(y) * bmpWidth * kBytesPerPixel),
            static_cast<size_t>(bmpWidth) * kBytesPerPixel);
    }
    uploadBuffer->Unmap(0, nullptr);

    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> cmdAlloc;
    hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&cmdAlloc));
    assert(SUCCEEDED(hr));

    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> cmdList;
    hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, cmdAlloc.Get(), nullptr, IID_PPV_ARGS(&cmdList));
    assert(SUCCEEDED(hr));

    D3D12_TEXTURE_COPY_LOCATION dstLoc{};
    dstLoc.pResource = newTexture.Get();
    dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;

    D3D12_TEXTURE_COPY_LOCATION srcLoc{};
    srcLoc.pResource = uploadBuffer.Get();
    srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    srcLoc.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    srcLoc.PlacedFootprint.Footprint.Width = bmpWidth;
    srcLoc.PlacedFootprint.Footprint.Height = bmpHeight;
    srcLoc.PlacedFootprint.Footprint.Depth = 1;
    srcLoc.PlacedFootprint.Footprint.RowPitch = rowPitch;
    cmdList->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, nullptr);

    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = newTexture.Get();
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
    cmdList->ResourceBarrier(1, &barrier);

    hr = cmdList->Close();
    assert(SUCCEEDED(hr));

    ID3D12CommandList* commandLists[] = { cmdList.Get() };
    commandQueue->ExecuteCommandLists(1, commandLists);

    Microsoft::WRL::ComPtr<ID3D12Fence> fence;
    hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    assert(SUCCEEDED(hr));
    commandQueue->Signal(fence.Get(), 1);

    HANDLE fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    assert(fenceEvent != nullptr);
    if (fence->GetCompletedValue() < 1) {
        fence->SetEventOnCompletion(1, fenceEvent);
        WaitForSingleObject(fenceEvent, INFINITE);
    }
    CloseHandle(fenceEvent);

    if (textureResource_) {
        DeferredReleaseManager::GetInstance()->Enqueue(std::move(textureResource_));
    }
    textureResource_ = std::move(newTexture);

    auto* texMgr = TextureResource::GetTextureManager();
    if (descriptorIndex_ == kInvalidDescriptorIndex && texMgr) {
        descriptorIndex_ = texMgr->AllocateDescriptorIndex();
        const UINT descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        cpuHandle_ = DxUtils::GetCPUDescriptorHandle(srvHeap, descriptorSize, descriptorIndex_);
        gpuHandle_ = DxUtils::GetGPUDescriptorHandle(srvHeap, descriptorSize, descriptorIndex_);
    }

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.Texture2D.MipLevels = kMipLevels;
    device->CreateShaderResourceView(textureResource_.Get(), &srvDesc, cpuHandle_);
}

bool TextTextureGenerator::Generate(
    const std::string& text,
    const std::string& fontName,
    float fontSize,
    int alignment,
    bool isBold,
    bool isItalic,
    bool enableOutline,
    const Vector4& outlineColor,
    float outlineWidth,
    const Vector4& textColor
) {
    if (IsCacheMatched(
        text, fontName, fontSize, alignment, isBold, isItalic,
        enableOutline, outlineColor, outlineWidth, textColor)) {
        return false;
    }

    auto* engine = EngineResource::GetEngine();
    if (!engine) return false;

    auto* device = engine->GetDevice();
    auto* dxCommon = engine->GetDxCommon();
    if (!device || !dxCommon) return false;

    auto* commandQueue = dxCommon->GetCommandQueue();
    auto* srvHeap = dxCommon->GetSrvHeap();
    auto* texMgr = TextureResource::GetTextureManager();
    if (!commandQueue || !srvHeap || !texMgr) return false;

    uint32_t bmpWidth = 0;
    uint32_t bmpHeight = 0;
    const std::vector<uint8_t> rgbaPixels = RasterizeTextToRgba(
        text, fontName, fontSize, alignment, isBold, isItalic,
        enableOutline, outlineColor, outlineWidth, textColor,
        kPaddingPixels, kMinTextureDimension, kBitsPerPixel, bmpWidth, bmpHeight);

    UploadTextureAndUpdateSrv(device, commandQueue, srvHeap, rgbaPixels.data(), bmpWidth, bmpHeight);

    textureWidth_ = bmpWidth;
    textureHeight_ = bmpHeight;
    cachedText_ = text;
    cachedFontName_ = fontName;
    cachedFontSize_ = fontSize;
    cachedAlignment_ = alignment;
    cachedIsBold_ = isBold;
    cachedIsItalic_ = isItalic;
    cachedEnableOutline_ = enableOutline;
    cachedOutlineColor_ = outlineColor;
    cachedOutlineWidth_ = outlineWidth;
    cachedTextColor_ = textColor;

    return true;
}
