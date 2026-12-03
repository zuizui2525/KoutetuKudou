#ifdef _USEIMGUI
#include "Editor/MapStudio/MapStudioPreviewRenderer.h"
#include "Engine/Zuizui.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/Utils/DxUtils.h"
#include "Engine/Base/DeferredRelease/DeferredReleaseManager.h"
#include "Engine/Graphics/Objects/3d/Cube/CubeObject.h"
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Graphics/Objects/3d/Drawer/Object3DDrawer.h"
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"
#include "Engine/Math/Matrix/Matrix.h"
#include <cmath>
#include <cstring>
#include <vector>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne  = 1.0f;
    constexpr float kTwo  = 2.0f;

    constexpr int kUnlitLightingMode       = 0;
    constexpr int kHalfLambertLightingMode = 2;

    // 背景色プリセット定数
    constexpr Vector4 kBgColorDarkGray  = { 0.12f, 0.12f, 0.14f, 1.0f };
    constexpr Vector4 kBgColorPureBlack = { 0.00f, 0.00f, 0.00f, 1.0f };
    constexpr Vector4 kBgColorBlue      = { 0.08f, 0.14f, 0.25f, 1.0f };

    constexpr const char* kBgColorNames[] = {
        "ダークグレー (標準)",
        "漆黒 (ブラック)",
        "ディープブルー"
    };
    constexpr int kBgColorPresetCount = static_cast<int>(sizeof(kBgColorNames) / sizeof(kBgColorNames[0]));

    // スタジオ独立2灯ディレクショナルライト定数（シーンのライト有無に依存せず常に均一な視認性を確保）
    constexpr int kStudioDirLightCount = 2;
    constexpr Vector4 kStudioKeyLightColor  = { 1.00f, 0.99f, 0.96f, 1.0f };
    constexpr Vector3 kStudioKeyLightDir    = { 0.45f, -0.78f, 0.43f };
    constexpr float   kStudioKeyLightPower  = 0.92f;
    constexpr Vector4 kStudioFillLightColor = { 0.68f, 0.78f, 0.95f, 1.0f };
    constexpr Vector3 kStudioFillLightDir   = { -0.52f, -0.50f, -0.69f };
    constexpr float   kStudioFillLightPower = 0.36f;

    // 地面プレート・外枠・土台定数
    constexpr float kGroundBaseMargin       = 8.0f;
    constexpr float kGroundBaseThickness    = 0.4f;
    constexpr float kGroundBaseYOffset      = -0.3f;
    constexpr float kStageGroundThickness   = 0.2f;
    constexpr float kStageGroundYOffset     = -0.115f;
    constexpr float kCornerPoleSize         = 0.35f;
    constexpr float kCornerPoleHeight       = 1.60f;
    constexpr float kPreviewHoverScaleBoost = 1.03f;

    // グリッド線・境界線定数
    constexpr float kGridLineBoxHeight      = 0.060f;
    constexpr float kGridLineBoxY           = 0.030f;
    constexpr float kMajorGridLineBoxHeight = 0.080f;
    constexpr float kMajorGridLineBoxY      = 0.040f;
    constexpr float kBorderLineBoxHeight    = 0.100f;
    constexpr float kBorderLineBoxY         = 0.050f;
    constexpr float kHoverBorderBoxHeight   = 0.120f;
    constexpr float kHoverBorderBoxY        = 0.060f;

    constexpr float kGridLineThickness      = 0.14f;
    constexpr float kMajorGridLineThickness = 0.22f;
    constexpr float kBorderLineThickness    = 0.28f;
    constexpr float kStartGoalLineThickness = 0.36f;
    constexpr float kHoverBorderThickness   = 0.18f;
    constexpr int   kMajorGridInterval      = 5;

    // カラーパレット定数
    constexpr Vector4 kGroundBaseColor       = { 0.08f, 0.09f, 0.12f, 1.0f };
    constexpr Vector4 kStageGroundColor      = { 0.14f, 0.16f, 0.22f, 1.0f };
    constexpr Vector4 kGridLineColor         = { 0.55f, 0.65f, 0.78f, 1.0f };
    constexpr Vector4 kGridMajorLineColor    = { 0.88f, 0.94f, 1.00f, 1.0f };
    constexpr Vector4 kStageBorderColor      = { 0.10f, 0.85f, 1.00f, 1.0f };
    constexpr Vector4 kStartLineColor        = { 0.15f, 1.00f, 0.45f, 1.0f };
    constexpr Vector4 kGoalLineColor         = { 1.00f, 0.85f, 0.15f, 1.0f };
    constexpr Vector4 kHoverBuildColor       = { 0.25f, 1.00f, 0.45f, 0.40f };
    constexpr Vector4 kHoverClearColor       = { 1.00f, 0.25f, 0.25f, 0.40f };
    constexpr Vector4 kHoverBorderBuildColor = { 0.30f, 1.00f, 0.55f, 1.0f };
    constexpr Vector4 kHoverBorderClearColor = { 1.00f, 0.30f, 0.30f, 1.0f };

    constexpr Vector3 kZeroVec3 = { 0.0f, 0.0f, 0.0f };
    constexpr Vector3 kUnitVec3 = { 1.0f, 1.0f, 1.0f };
    constexpr const char* kWhiteTexKey = "white";
    constexpr const char* kObject3DPsoKey = "Object3D";

    Vector4 ResolveBgColor(int index) {
        switch (index) {
            case 1:  return kBgColorPureBlack;
            case 2:  return kBgColorBlue;
            default: return kBgColorDarkGray;
        }
    }

    std::unique_ptr<CubeObject> CreateStudioCube(int lightingMode) {
        auto cube = std::make_unique<CubeObject>();
        // ヒエラルキーへの混入およびポーズ中の SceneHierarchy::UpdateEditor() によるWVP上書きを完全防止
        cube->SetAutoRegisterHierarchy(false);
        cube->Initialize(lightingMode);
        return cube;
    }

    // 3D直方体 (6面 36頂点 / 時計回りCW頂点順) 生成ヘルパー
    void AddQuadBox(std::vector<VertexData>& vertices, const Vector3& center, const Vector3& size) {
        const float hx = size.x * kHalf;
        const float hy = size.y * kHalf;
        const float hz = size.z * kHalf;

        auto addFace = [&](const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, const Vector3& norm) {
            VertexData v0{ { p0.x, p0.y, p0.z, kOne }, { kZero, kZero }, norm };
            VertexData v1{ { p1.x, p1.y, p1.z, kOne }, { kZero, kOne  }, norm };
            VertexData v2{ { p2.x, p2.y, p2.z, kOne }, { kOne,  kZero }, norm };
            VertexData v3{ { p3.x, p3.y, p3.z, kOne }, { kOne,  kOne  }, norm };
            vertices.push_back(v0); vertices.push_back(v1); vertices.push_back(v2);
            vertices.push_back(v2); vertices.push_back(v1); vertices.push_back(v3);
        };

        // 前面 (-Z)
        addFace({ center.x - hx, center.y - hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z - hz },
                { center.x + hx, center.y - hy, center.z - hz },
                { center.x + hx, center.y + hy, center.z - hz }, { kZero, kZero, -kOne });
        // 背面 (+Z)
        addFace({ center.x + hx, center.y - hy, center.z + hz },
                { center.x + hx, center.y + hy, center.z + hz },
                { center.x - hx, center.y - hy, center.z + hz },
                { center.x - hx, center.y + hy, center.z + hz }, { kZero, kZero, kOne });
        // 左面 (-X)
        addFace({ center.x - hx, center.y - hy, center.z + hz },
                { center.x - hx, center.y + hy, center.z + hz },
                { center.x - hx, center.y - hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z - hz }, { -kOne, kZero, kZero });
        // 右面 (+X)
        addFace({ center.x + hx, center.y - hy, center.z - hz },
                { center.x + hx, center.y + hy, center.z - hz },
                { center.x + hx, center.y - hy, center.z + hz },
                { center.x + hx, center.y + hy, center.z + hz }, { kOne, kZero, kZero });
        // 上面 (+Y)
        addFace({ center.x - hx, center.y + hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z + hz },
                { center.x + hx, center.y + hy, center.z - hz },
                { center.x + hx, center.y + hy, center.z + hz }, { kZero, kOne, kZero });
        // 底面 (-Y)
        addFace({ center.x - hx, center.y - hy, center.z + hz },
                { center.x - hx, center.y - hy, center.z - hz },
                { center.x + hx, center.y - hy, center.z + hz },
                { center.x + hx, center.y - hy, center.z - hz }, { kZero, -kOne, kZero });
    }

    // ビル専用直方体 (底面 -Y を除外して床面とのZ-fightingを防止)
    void AddBuildingBox(std::vector<VertexData>& vertices, const Vector3& center, const Vector3& size) {
        const float hx = size.x * kHalf;
        const float hy = size.y * kHalf;
        const float hz = size.z * kHalf;

        auto addFace = [&](const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, const Vector3& norm) {
            VertexData v0{ { p0.x, p0.y, p0.z, kOne }, { kZero, kZero }, norm };
            VertexData v1{ { p1.x, p1.y, p1.z, kOne }, { kZero, kOne  }, norm };
            VertexData v2{ { p2.x, p2.y, p2.z, kOne }, { kOne,  kZero }, norm };
            VertexData v3{ { p3.x, p3.y, p3.z, kOne }, { kOne,  kOne  }, norm };
            vertices.push_back(v0); vertices.push_back(v1); vertices.push_back(v2);
            vertices.push_back(v2); vertices.push_back(v1); vertices.push_back(v3);
        };

        addFace({ center.x - hx, center.y - hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z - hz },
                { center.x + hx, center.y - hy, center.z - hz },
                { center.x + hx, center.y + hy, center.z - hz }, { kZero, kZero, -kOne });
        addFace({ center.x + hx, center.y - hy, center.z + hz },
                { center.x + hx, center.y + hy, center.z + hz },
                { center.x - hx, center.y - hy, center.z + hz },
                { center.x - hx, center.y + hy, center.z + hz }, { kZero, kZero, kOne });
        addFace({ center.x - hx, center.y - hy, center.z + hz },
                { center.x - hx, center.y + hy, center.z + hz },
                { center.x - hx, center.y - hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z - hz }, { -kOne, kZero, kZero });
        addFace({ center.x + hx, center.y - hy, center.z - hz },
                { center.x + hx, center.y + hy, center.z - hz },
                { center.x + hx, center.y - hy, center.z + hz },
                { center.x + hx, center.y + hy, center.z + hz }, { kOne, kZero, kZero });
        addFace({ center.x - hx, center.y + hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z + hz },
                { center.x + hx, center.y + hy, center.z - hz },
                { center.x + hx, center.y + hy, center.z + hz }, { kZero, kOne, kZero });
    }

    void UploadVertexBuffer(
        ID3D12Device* device,
        const std::vector<VertexData>& vertices,
        Microsoft::WRL::ComPtr<ID3D12Resource>& outResource,
        D3D12_VERTEX_BUFFER_VIEW& outVbView,
        uint32_t& outCount) {
        auto deferredMgr = DeferredReleaseManager::GetInstance();
        if (outResource && deferredMgr) {
            deferredMgr->Enqueue(std::move(outResource));
        }
        outCount = static_cast<uint32_t>(vertices.size());
        if (vertices.empty() || !device) {
            outVbView = {};
            return;
        }

        const size_t sizeInBytes = sizeof(VertexData) * vertices.size();
        outResource = DxUtils::CreateBufferResource(device, sizeInBytes);
        if (!outResource) return;

        void* mapped = nullptr;
        const HRESULT hr = outResource->Map(0, nullptr, &mapped);
        if (SUCCEEDED(hr) && mapped) {
            std::memcpy(mapped, vertices.data(), sizeInBytes);
            outResource->Unmap(0, nullptr);
        }
        outVbView.BufferLocation = outResource->GetGPUVirtualAddress();
        outVbView.SizeInBytes    = static_cast<UINT>(sizeInBytes);
        outVbView.StrideInBytes  = sizeof(VertexData);
    }

    // RAIIガード: オーバーライド解除漏れを構造的に防止
    struct StudioRenderOverrideScope {
        StudioRenderOverrideScope(
            const Matrix4x4& view,
            const Matrix4x4& proj,
            D3D12_GPU_VIRTUAL_ADDRESS camAddr,
            D3D12_GPU_VIRTUAL_ADDRESS dirAddr,
            D3D12_GPU_VIRTUAL_ADDRESS pointAddr,
            D3D12_GPU_VIRTUAL_ADDRESS spotAddr) {
            Object3D::SetCameraMatrixOverride(&view, &proj);
            if (auto* drawer = Object3DDrawer::GetInstance()) {
                drawer->SetBufferOverrides(camAddr, dirAddr, pointAddr, spotAddr);
            }
        }
        ~StudioRenderOverrideScope() {
            Object3D::ClearCameraMatrixOverride();
            if (auto* drawer = Object3DDrawer::GetInstance()) {
                drawer->ClearBufferOverrides();
            }
        }
    };
}

MapStudioPreviewRenderer::MapStudioPreviewRenderer() = default;

MapStudioPreviewRenderer::~MapStudioPreviewRenderer() {
    ReleaseResources();
}

const char* const* MapStudioPreviewRenderer::GetBgColorPresetNames(int& outCount) {
    outCount = kBgColorPresetCount;
    return kBgColorNames;
}

void MapStudioPreviewRenderer::ReleaseResources() {
    previewRenderTexture_.reset();
    depthStencilResource_.Reset();
    dsvHeap_.Reset();
    rtvHeap_.Reset();

    studioCameraResource_.Reset();
    studioCameraData_ = nullptr;
    studioDirLightResource_.Reset();
    studioDirLightData_ = nullptr;
    studioPointLightResource_.Reset();
    studioPointLightData_ = nullptr;
    studioSpotLightResource_.Reset();
    studioSpotLightData_ = nullptr;

    gridVbResource_.Reset();
    majorGridVbResource_.Reset();
    borderVbResource_.Reset();
    startLineVbResource_.Reset();
    goalLineVbResource_.Reset();
    hoverBorderVbResource_.Reset();
    buildingVbResource_.Reset();

    previewGroundBase_.reset();
    previewStageGround_.reset();
    previewBuildingCube_.reset();
    previewHoverCube_.reset();

    gridBatchObject_.reset();
    majorGridBatchObject_.reset();
    borderBatchObject_.reset();
    startLineBatchObject_.reset();
    goalLineBatchObject_.reset();
    hoverBorderBatchObject_.reset();

    isInitialized_ = false;
}

void MapStudioPreviewRenderer::InitializeStudioBuffers(ID3D12Device* device) {
    studioCameraResource_ = DxUtils::CreateBufferResource(device, sizeof(CameraManager::CameraForGPU));
    if (studioCameraResource_) {
        studioCameraResource_->Map(0, nullptr, reinterpret_cast<void**>(&studioCameraData_));
        if (studioCameraData_) {
            studioCameraData_->view = Math::MakeIdentity();
            studioCameraData_->projection = Math::MakeIdentity();
            studioCameraData_->worldPosition = kZeroVec3;
            studioCameraData_->padding = kZero;
        }
    }

    studioDirLightResource_ = DxUtils::CreateBufferResource(device, sizeof(DirectionalLightGroup));
    if (studioDirLightResource_) {
        studioDirLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&studioDirLightData_));
        if (studioDirLightData_) {
            std::memset(studioDirLightData_, 0, sizeof(DirectionalLightGroup));
            studioDirLightData_->numLights = kStudioDirLightCount;
            studioDirLightData_->lights[0].color = kStudioKeyLightColor;
            studioDirLightData_->lights[0].direction = Math::Normalize(kStudioKeyLightDir);
            studioDirLightData_->lights[0].intensity = kStudioKeyLightPower;
            studioDirLightData_->lights[1].color = kStudioFillLightColor;
            studioDirLightData_->lights[1].direction = Math::Normalize(kStudioFillLightDir);
            studioDirLightData_->lights[1].intensity = kStudioFillLightPower;
        }
    }

    studioPointLightResource_ = DxUtils::CreateBufferResource(device, sizeof(PointLightGroup));
    if (studioPointLightResource_) {
        studioPointLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&studioPointLightData_));
        if (studioPointLightData_) {
            std::memset(studioPointLightData_, 0, sizeof(PointLightGroup));
        }
    }

    studioSpotLightResource_ = DxUtils::CreateBufferResource(device, sizeof(SpotLightGroup));
    if (studioSpotLightResource_) {
        studioSpotLightResource_->Map(0, nullptr, reinterpret_cast<void**>(&studioSpotLightData_));
        if (studioSpotLightData_) {
            std::memset(studioSpotLightData_, 0, sizeof(SpotLightGroup));
        }
    }
}

void MapStudioPreviewRenderer::SyncStudioCameraBuffer(const BaseCamera* camera) {
    if (!studioCameraData_ || !camera) return;
    studioCameraData_->view = camera->GetViewMatrix();
    studioCameraData_->projection = camera->GetProjectionMatrix();
    studioCameraData_->worldPosition = camera->GetPosition();
    studioCameraData_->padding = kZero;
}

void MapStudioPreviewRenderer::ApplyBackgroundColorIfChanged(int bgColorIndex) {
    if (bgColorIndex == appliedBgColorIndex_ || !previewRenderTexture_) {
        return;
    }
    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }
    previewRenderTexture_->Recreate(ResolveBgColor(bgColorIndex));
    appliedBgColorIndex_ = bgColorIndex;
}

bool MapStudioPreviewRenderer::Initialize(const MapGrid& initialGrid) {
    if (isInitialized_) return true;

    auto engine = EngineResource::GetEngine();
    if (!engine) return false;
    ID3D12Device* device = engine->GetDevice();
    auto dxCommon = engine->GetDxCommon();
    if (!device || !dxCommon) return false;

    // 1. プレビュー専用 RTV ヒープ作成
    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc{};
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvHeapDesc.NumDescriptors = 1;
    rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    if (FAILED(device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&rtvHeap_)))) {
        return false;
    }
    rtvHandle_ = rtvHeap_->GetCPUDescriptorHandleForHeapStart();

    // 2. グローバル SRV ヒープの専用スロット取得
    ID3D12DescriptorHeap* srvHeap = dxCommon->GetSrvHeap();
    const UINT descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    srvCpuHandle_ = DxUtils::GetCPUDescriptorHandle(srvHeap, descriptorSize, kStudioSrvHeapIndex);
    srvGpuHandle_ = DxUtils::GetGPUDescriptorHandle(srvHeap, descriptorSize, kStudioSrvHeapIndex);

    // 3. レンダーテクスチャ作成
    appliedBgColorIndex_ = 0;
    previewRenderTexture_ = std::make_unique<RenderTexture>();
    previewRenderTexture_->Initialize(
        device,
        kDefaultPreviewWidth,
        kDefaultPreviewHeight,
        dxCommon->GetRtvFormat(),
        ResolveBgColor(appliedBgColorIndex_),
        rtvHandle_,
        srvCpuHandle_,
        srvGpuHandle_,
        L"MapStudioPreview"
    );

    // 4. プレビュー専用深度ステンシル作成
    depthStencilResource_ = DxUtils::CreateDepthStencilTextureResource(device, kDefaultPreviewWidth, kDefaultPreviewHeight);
    dsvHeap_ = DxUtils::CreateDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1, false);
    D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
    dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    dsvHandle_ = dsvHeap_->GetCPUDescriptorHandleForHeapStart();
    device->CreateDepthStencilView(depthStencilResource_.Get(), &dsvDesc, dsvHandle_);

    // 5. スタジオ専用の独立カメラ＆ライト定数バッファ生成
    InitializeStudioBuffers(device);

    // 6. プレビュー用 3D オブジェクト群生成（すべてヒエラルキー非登録）
    previewGroundBase_     = CreateStudioCube(kUnlitLightingMode);
    previewStageGround_    = CreateStudioCube(kUnlitLightingMode);
    previewBuildingCube_   = CreateStudioCube(kHalfLambertLightingMode);
    previewHoverCube_      = CreateStudioCube(kUnlitLightingMode);
    gridBatchObject_       = CreateStudioCube(kUnlitLightingMode);
    majorGridBatchObject_  = CreateStudioCube(kUnlitLightingMode);
    borderBatchObject_     = CreateStudioCube(kUnlitLightingMode);
    startLineBatchObject_  = CreateStudioCube(kUnlitLightingMode);
    goalLineBatchObject_   = CreateStudioCube(kUnlitLightingMode);
    hoverBorderBatchObject_= CreateStudioCube(kUnlitLightingMode);

    // 7. 初回メッシュ構築
    RebuildGridAndBorderMeshes(initialGrid);
    RebuildBuildingMesh(initialGrid);

    isInitialized_ = true;
    return true;
}

void MapStudioPreviewRenderer::RebuildGridAndBorderMeshes(const MapGrid& mapGrid) {
    auto engine = EngineResource::GetEngine();
    if (!engine) return;
    ID3D12Device* device = engine->GetDevice();
    if (!device) return;

    const float tileSize    = mapGrid.tileSize;
    const float totalWidth  = static_cast<float>(mapGrid.width)  * tileSize;
    const float totalHeight = static_cast<float>(mapGrid.height) * tileSize;
    const float startX = -totalWidth  * kHalf;
    const float startZ = -totalHeight * kHalf;

    std::vector<VertexData> normalGridVertices;
    std::vector<VertexData> majorGridVertices;
    std::vector<VertexData> borderVertices;
    std::vector<VertexData> startLineVertices;
    std::vector<VertexData> goalLineVertices;

    for (int z = 0; z <= mapGrid.height; ++z) {
        if (z == 0 || z == mapGrid.height) continue;
        const float pz = startZ + static_cast<float>(z) * tileSize;
        const bool isMajor = (z % kMajorGridInterval == 0);
        const float th   = isMajor ? kMajorGridLineThickness : kGridLineThickness;
        const float boxH = isMajor ? kMajorGridLineBoxHeight : kGridLineBoxHeight;
        const float boxY = isMajor ? kMajorGridLineBoxY      : kGridLineBoxY;
        auto& targetVec  = isMajor ? majorGridVertices       : normalGridVertices;
        AddQuadBox(targetVec, { kZero, boxY, pz }, { totalWidth, boxH, th });
    }

    for (int x = 0; x <= mapGrid.width; ++x) {
        if (x == 0 || x == mapGrid.width) continue;
        const float px = startX + static_cast<float>(x) * tileSize;
        const bool isMajor = (x % kMajorGridInterval == 0);
        const float th   = isMajor ? kMajorGridLineThickness : kGridLineThickness;
        const float boxH = isMajor ? kMajorGridLineBoxHeight : kGridLineBoxHeight;
        const float boxY = isMajor ? kMajorGridLineBoxY      : kGridLineBoxY;
        auto& targetVec  = isMajor ? majorGridVertices       : normalGridVertices;
        AddQuadBox(targetVec, { px, boxY, kZero }, { th, boxH, totalHeight });
    }

    AddQuadBox(borderVertices, { startX, kBorderLineBoxY, kZero }, { kBorderLineThickness, kBorderLineBoxHeight, totalHeight });
    AddQuadBox(
        borderVertices, { startX + totalWidth, kBorderLineBoxY, kZero },
        { kBorderLineThickness, kBorderLineBoxHeight, totalHeight });
    AddQuadBox(startLineVertices, { kZero, kBorderLineBoxY, startZ }, { totalWidth, kBorderLineBoxHeight, kStartGoalLineThickness });
    AddQuadBox(
        goalLineVertices, { kZero, kBorderLineBoxY, startZ + totalHeight },
        { totalWidth, kBorderLineBoxHeight, kStartGoalLineThickness });

    const float poleY = kCornerPoleHeight * kHalf;
    const Vector3 poleSize = { kCornerPoleSize, kCornerPoleHeight, kCornerPoleSize };
    AddQuadBox(borderVertices, { startX,              poleY, startZ },               poleSize);
    AddQuadBox(borderVertices, { startX + totalWidth, poleY, startZ },               poleSize);
    AddQuadBox(borderVertices, { startX,              poleY, startZ + totalHeight }, poleSize);
    AddQuadBox(borderVertices, { startX + totalWidth, poleY, startZ + totalHeight }, poleSize);

    UploadVertexBuffer(device, normalGridVertices, gridVbResource_,      gridVbView_,      gridVertexCount_);
    UploadVertexBuffer(device, majorGridVertices,  majorGridVbResource_, majorGridVbView_, majorGridVertexCount_);
    UploadVertexBuffer(device, borderVertices,     borderVbResource_,    borderVbView_,    borderVertexCount_);
    UploadVertexBuffer(device, startLineVertices,  startLineVbResource_, startLineVbView_, startLineVertexCount_);
    UploadVertexBuffer(device, goalLineVertices,   goalLineVbResource_,  goalLineVbView_,  goalLineVertexCount_);

    cachedGridWidth_  = mapGrid.width;
    cachedGridHeight_ = mapGrid.height;
    cachedTileSize_   = mapGrid.tileSize;
}

void MapStudioPreviewRenderer::RebuildBuildingMesh(const MapGrid& mapGrid) {
    auto engine = EngineResource::GetEngine();
    if (!engine) return;
    ID3D12Device* device = engine->GetDevice();
    if (!device) return;

    const float tileSize    = mapGrid.tileSize;
    const float buildingH   = mapGrid.buildingHeight;
    const float totalWidth  = static_cast<float>(mapGrid.width)  * tileSize;
    const float totalHeight = static_cast<float>(mapGrid.height) * tileSize;
    const float startX = -totalWidth  * kHalf;
    const float startZ = -totalHeight * kHalf;

    std::vector<VertexData> buildingVertices;
    for (int z = 0; z < mapGrid.height; ++z) {
        for (int x = 0; x < mapGrid.width; ++x) {
            if (mapGrid.GetTile(x, z) != kTileBuilding) continue;

            const float posX = startX + (static_cast<float>(x) + kHalf) * tileSize;
            const float posZ = startZ + (static_cast<float>(z) + kHalf) * tileSize;
            const float posY = buildingH * kHalf;
            AddBuildingBox(buildingVertices, { posX, posY, posZ }, { tileSize, buildingH, tileSize });
        }
    }

    UploadVertexBuffer(device, buildingVertices, buildingVbResource_, buildingVbView_, buildingVertexCount_);
    isBuildingMeshDirty_ = false;
}

void MapStudioPreviewRenderer::RenderGridAndBorders(
    ID3D12GraphicsCommandList* cmdList,
    const MapStudioRenderContext& ctx) {
    if (!cmdList || !ctx.mapGrid) return;
    const MapGrid& mapGrid = *ctx.mapGrid;

    if (cachedGridWidth_ != mapGrid.width || cachedGridHeight_ != mapGrid.height || cachedTileSize_ != mapGrid.tileSize) {
        RebuildGridAndBorderMeshes(mapGrid);
        RebuildBuildingMesh(mapGrid);
    }

    auto* drawer = Object3DDrawer::GetInstance();
    if (!drawer) return;

    auto drawBatch = [&](CubeObject* batchObj, const D3D12_VERTEX_BUFFER_VIEW& vbView, uint32_t vCount, const Vector4& color) {
        if (!batchObj || vCount == 0) return;
        batchObj->GetMaterialData()->color = color;
        batchObj->SetPosition(kZeroVec3);
        batchObj->SetScale(kUnitVec3);
        batchObj->SetRotate(kZeroVec3);
        batchObj->Update();
        drawer->Draw(batchObj, vbView, vCount, kWhiteTexKey, "", kObject3DPsoKey);
    };

    drawBatch(gridBatchObject_.get(),      gridVbView_,      gridVertexCount_,      kGridLineColor);
    drawBatch(majorGridBatchObject_.get(), majorGridVbView_, majorGridVertexCount_, kGridMajorLineColor);
    drawBatch(borderBatchObject_.get(),    borderVbView_,    borderVertexCount_,    kStageBorderColor);
    drawBatch(startLineBatchObject_.get(), startLineVbView_, startLineVertexCount_, kStartLineColor);
    drawBatch(goalLineBatchObject_.get(),  goalLineVbView_,  goalLineVertexCount_,  kGoalLineColor);

    const bool isBuildingMode = MapStudioGimmickEditor::IsBuildingTool(ctx.activeTool);
    if (isBuildingMode && ctx.isHoveredValid && ctx.hoveredGridX >= 0 && ctx.hoveredGridZ >= 0 && hoverBorderBatchObject_) {
        const float tileSize    = mapGrid.tileSize;
        const float totalWidth  = static_cast<float>(mapGrid.width)  * tileSize;
        const float totalHeight = static_cast<float>(mapGrid.height) * tileSize;
        const float startX = -totalWidth  * kHalf;
        const float startZ = -totalHeight * kHalf;

        const float hx0 = startX + static_cast<float>(ctx.hoveredGridX) * tileSize;
        const float hx1 = hx0 + tileSize;
        const float hz0 = startZ + static_cast<float>(ctx.hoveredGridZ) * tileSize;
        const float hz1 = hz0 + tileSize;
        const float halfTile = tileSize * kHalf;

        std::vector<VertexData> hoverVertices;
        AddQuadBox(hoverVertices, { hx0 + halfTile, kHoverBorderBoxY, hz0 }, { tileSize, kHoverBorderBoxHeight, kHoverBorderThickness });
        AddQuadBox(hoverVertices, { hx0 + halfTile, kHoverBorderBoxY, hz1 }, { tileSize, kHoverBorderBoxHeight, kHoverBorderThickness });
        AddQuadBox(hoverVertices, { hx0, kHoverBorderBoxY, hz0 + halfTile }, { kHoverBorderThickness, kHoverBorderBoxHeight, tileSize });
        AddQuadBox(hoverVertices, { hx1, kHoverBorderBoxY, hz0 + halfTile }, { kHoverBorderThickness, kHoverBorderBoxHeight, tileSize });

        auto engine = EngineResource::GetEngine();
        if (engine && engine->GetDevice()) {
            UploadVertexBuffer(engine->GetDevice(), hoverVertices, hoverBorderVbResource_, hoverBorderVbView_, hoverBorderVertexCount_);
            const Vector4 borderCol = (ctx.activeTool == StudioTool::BuildingPlace)
                ? kHoverBorderBuildColor
                : kHoverBorderClearColor;
            drawBatch(hoverBorderBatchObject_.get(), hoverBorderVbView_, hoverBorderVertexCount_, borderCol);
        }
    }
}

void MapStudioPreviewRenderer::Render(ID3D12GraphicsCommandList* cmdList, const MapStudioRenderContext& ctx) {
    if (!isInitialized_ || !cmdList || !previewRenderTexture_ || !ctx.camera || !ctx.mapGrid) {
        return;
    }

    auto engine = EngineResource::GetEngine();
    if (!engine) return;
    auto dxCommon = engine->GetDxCommon();
    if (!dxCommon) return;

    const MapGrid& mapGrid = *ctx.mapGrid;

    ApplyBackgroundColorIfChanged(ctx.bgColorIndex);

    if (isBuildingMeshDirty_) {
        RebuildBuildingMesh(mapGrid);
    }

    // SRV ディスクリプタヒープを確実にバインド
    ID3D12DescriptorHeap* heaps[] = { dxCommon->GetSrvHeap() };
    cmdList->SetDescriptorHeaps(1, heaps);

    // スタジオ専用カメラバッファへ最新行列を書き込み、RAII ガードで Object3D / Object3DDrawer へ適用
    SyncStudioCameraBuffer(ctx.camera);
    const StudioRenderOverrideScope overrideScope(
        ctx.camera->GetViewMatrix(),
        ctx.camera->GetProjectionMatrix(),
        studioCameraResource_     ? studioCameraResource_->GetGPUVirtualAddress()     : 0,
        studioDirLightResource_   ? studioDirLightResource_->GetGPUVirtualAddress()   : 0,
        studioPointLightResource_ ? studioPointLightResource_->GetGPUVirtualAddress() : 0,
        studioSpotLightResource_  ? studioSpotLightResource_->GetGPUVirtualAddress()  : 0
    );

    // 1. レンダーターゲット＆深度設定
    previewRenderTexture_->PreDraw(cmdList, dsvHandle_, true);

    // 2. ビューポート＆シザー設定
    D3D12_VIEWPORT vp{};
    vp.Width    = static_cast<float>(kDefaultPreviewWidth);
    vp.Height   = static_cast<float>(kDefaultPreviewHeight);
    vp.MinDepth = kZero;
    vp.MaxDepth = kOne;
    cmdList->RSSetViewports(1, &vp);

    D3D12_RECT scissor{};
    scissor.left   = 0;
    scissor.top    = 0;
    scissor.right  = static_cast<LONG>(kDefaultPreviewWidth);
    scissor.bottom = static_cast<LONG>(kDefaultPreviewHeight);
    cmdList->RSSetScissorRects(1, &scissor);

    // 3. 3D オブジェクト描画
    const float tileSize    = mapGrid.tileSize;
    const float buildingH   = mapGrid.buildingHeight;
    const float totalWidth  = static_cast<float>(mapGrid.width)  * tileSize;
    const float totalHeight = static_cast<float>(mapGrid.height) * tileSize;
    const float startX = -totalWidth  * kHalf;
    const float startZ = -totalHeight * kHalf;

    // (A) 外側の拡張ベース土台プレート
    if (previewGroundBase_) {
        const float baseWidth  = totalWidth  + kGroundBaseMargin * kTwo;
        const float baseHeight = totalHeight + kGroundBaseMargin * kTwo;
        previewGroundBase_->SetPosition({ kZero, kGroundBaseYOffset, kZero });
        previewGroundBase_->SetScale({ baseWidth, kGroundBaseThickness, baseHeight });
        previewGroundBase_->SetRotate(kZeroVec3);
        previewGroundBase_->GetMaterialData()->color = kGroundBaseColor;
        previewGroundBase_->Update();
        previewGroundBase_->Draw(kWhiteTexKey);
    }

    // (B) ステージ作業エリア床面プレート
    if (previewStageGround_) {
        previewStageGround_->SetPosition({ kZero, kStageGroundYOffset, kZero });
        previewStageGround_->SetScale({ totalWidth, kStageGroundThickness, totalHeight });
        previewStageGround_->SetRotate(kZeroVec3);
        previewStageGround_->GetMaterialData()->color = kStageGroundColor;
        previewStageGround_->Update();
        previewStageGround_->Draw(kWhiteTexKey);
    }

    // (C) グリッド線・境界枠・START/GOALライン・四隅ポスト・ホバー枠
    RenderGridAndBorders(cmdList, ctx);

    // (D) 配置済みビルの3Dバッチ描画
    auto* drawer = Object3DDrawer::GetInstance();
    if (ctx.showBuildings && drawer && previewBuildingCube_ && buildingVertexCount_ > 0) {
        previewBuildingCube_->SetPosition(kZeroVec3);
        previewBuildingCube_->SetScale(kUnitVec3);
        previewBuildingCube_->SetRotate(kZeroVec3);
        previewBuildingCube_->GetMaterialData()->color = mapGrid.buildingColor;
        previewBuildingCube_->Update();
        drawer->Draw(previewBuildingCube_.get(), buildingVbView_, buildingVertexCount_, kWhiteTexKey, "", kObject3DPsoKey);
    }

    // (D2) 配置済みギミック（敵スポーン円・拘束トラップ檻・選択ハイライト・ホバーゴースト）
    if (ctx.gimmickRenderer) {
        ctx.gimmickRenderer->Render3D(mapGrid, ctx.gimmickDisplayOptions, ctx.selectedGimmick, ctx.gimmickHoverPreview);
    }

    // (E) 3D空間ホバープレビュー（ビル編集ツール時）
    if (MapStudioGimmickEditor::IsBuildingTool(ctx.activeTool) &&
        ctx.isHoveredValid && ctx.hoveredGridX >= 0 && ctx.hoveredGridZ >= 0 && previewHoverCube_) {
        const float hPosX = startX + (static_cast<float>(ctx.hoveredGridX) + kHalf) * tileSize;
        const float hPosZ = startZ + (static_cast<float>(ctx.hoveredGridZ) + kHalf) * tileSize;
        const float hPosY = buildingH * kHalf;

        previewHoverCube_->SetPosition({ hPosX, hPosY, hPosZ });
        previewHoverCube_->SetScale({
            tileSize * kPreviewHoverScaleBoost,
            buildingH * kPreviewHoverScaleBoost,
            tileSize * kPreviewHoverScaleBoost
        });
        previewHoverCube_->SetRotate(kZeroVec3);
        previewHoverCube_->GetMaterialData()->color = (ctx.activeTool == StudioTool::BuildingPlace)
            ? kHoverBuildColor
            : kHoverClearColor;
        previewHoverCube_->Update();
        previewHoverCube_->Draw(kWhiteTexKey);
    }

    // 4. レンダーテクスチャを SRV 状態へ遷移
    previewRenderTexture_->PostDraw(cmdList);
}

#endif // _USEIMGUI
