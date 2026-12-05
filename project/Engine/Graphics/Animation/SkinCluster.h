#pragma once
#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/Animation/Skeleton.h"
#include "Engine/Graphics/RenderStructs.h"
#include <d3d12.h>
#include <wrl.h>
#include <vector>
#include <array>
#include <span>
#include <cstdint>

// 頂点 1 つあたりの最大影響ボーン数
constexpr uint32_t kNumMaxInfluence = 4;

/// <summary>
/// 頂点ごとのボーン影響ウェイトおよびボーンインデックス情報（InputLayout Slot 1 用）
/// </summary>
struct VertexInfluence {
    std::array<float, kNumMaxInfluence> weights{};
    std::array<int32_t, kNumMaxInfluence> jointIndices{};
};

/// <summary>
/// GPUスキニング用マトリックスパレットの1ボーン分データ（StructuredBuffer 用）
/// </summary>
struct WellForGPU {
    Matrix4x4 skeletonSpaceMatrix;
    Matrix4x4 skeletonSpaceInverseTransposeMatrix;
};

/// <summary>
/// GPUスキニング描画に必要な逆バインドポーズ行列・頂点インフルエンス・マトリックスパレットをまとめた構造体
/// </summary>
struct SkinCluster {
    std::vector<Matrix4x4> inverseBindPoseMatrices;
    Microsoft::WRL::ComPtr<ID3D12Resource> influenceResource;
    D3D12_VERTEX_BUFFER_VIEW influenceBufferView{};
    std::span<VertexInfluence> mappedInfluence;
    Microsoft::WRL::ComPtr<ID3D12Resource> paletteResource;
    std::span<WellForGPU> mappedPalette;
    uint32_t paletteDescriptorIndex = 0;
    bool hasAllocatedDescriptor = false;
    D3D12_CPU_DESCRIPTOR_HANDLE paletteSrvHandleCPU{};
    D3D12_GPU_DESCRIPTOR_HANDLE paletteSrvHandleGPU{};
    bool isValid = false;
};

/// <summary>スケルトンとモデルデータからGPUスキニング用 SkinCluster を生成します。</summary>
SkinCluster CreateSkinCluster(
    ID3D12Device* device,
    const Skeleton& skeleton,
    const ModelData& modelData
);

/// <summary>現在のスケルトン姿勢に基づいて SkinCluster のマトリックスパレットを毎フレーム更新します。</summary>
void UpdateSkinCluster(SkinCluster& skinCluster, const Skeleton& skeleton);

/// <summary>SkinCluster が保持する SRV デスクリプタおよび GPU バッファを安全に解放します。</summary>
void ReleaseSkinCluster(SkinCluster& skinCluster);
