#pragma once
#include <d3d12.h>
#include <vector>
#include <string>

/// <summary>
/// 頂点シェーダ入力レイアウト（D3D12_INPUT_LAYOUT_DESC）を段階的に構築するビルダークラス
/// </summary>
class InputLayoutBuilder {
public:
    InputLayoutBuilder();
    ~InputLayoutBuilder() = default;

    /// <summary>頂点入力要素（セマンティクス名・フォーマット・入力スロット）を追加します。</summary>
    void Add(const char* semanticName, DXGI_FORMAT format, uint32_t slot = 0);

    /// <summary>追加済み要素から D3D12_INPUT_LAYOUT_DESC を構築して返します。</summary>
    const D3D12_INPUT_LAYOUT_DESC& Build();

private:
    std::vector<std::string> semanticNameStorage_;
    std::vector<D3D12_INPUT_ELEMENT_DESC> elements_;
    uint32_t offset_; // 自動オフセット
    uint32_t currentSlot_ = 0; // 現在のスロット番号

    D3D12_INPUT_LAYOUT_DESC layoutDesc_;
};
