#include "Scripts/Stage/MapBatchMesh.h"
#include "Engine/Graphics/Objects/3d/Cube/CubeObject.h"
#include "Engine/Graphics/Objects/3d/Drawer/Object3DDrawer.h"
#include "Engine/Base/Utils/DxUtils.h"
#include "Engine/Base/DeferredRelease/DeferredReleaseManager.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include <cstring>
#include <string>
#include <vector>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kNegOne = -1.0f;
    constexpr size_t kVerticesPerBuildingBox = 30;
    const std::string kWhiteTextureKey = "white";
    const std::string kPsoName = "Object3D";

    // 底面 (-Y) を除外した 5 面ボックス（30 頂点）を生成してバッファへ追加（床面との Z-fighting を防止）
    void AddBuildingBox(std::vector<VertexData>& vertices, const Vector3& center, const Vector3& size) {
        float hx = size.x * kHalf;
        float hy = size.y * kHalf;
        float hz = size.z * kHalf;

        auto addFace = [&](const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, const Vector3& norm) {
            VertexData v0{ { p0.x, p0.y, p0.z, kOne }, { kZero, kZero }, norm };
            VertexData v1{ { p1.x, p1.y, p1.z, kOne }, { kZero, kOne }, norm };
            VertexData v2{ { p2.x, p2.y, p2.z, kOne }, { kOne, kZero }, norm };
            VertexData v3{ { p3.x, p3.y, p3.z, kOne }, { kOne, kOne }, norm };
            vertices.push_back(v0); vertices.push_back(v1); vertices.push_back(v2);
            vertices.push_back(v2); vertices.push_back(v1); vertices.push_back(v3);
        };

        // 前面 (-Z)
        addFace({ center.x - hx, center.y - hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z - hz },
                { center.x + hx, center.y - hy, center.z - hz },
                { center.x + hx, center.y + hy, center.z - hz }, { kZero, kZero, kNegOne });
        // 背面 (+Z)
        addFace({ center.x + hx, center.y - hy, center.z + hz },
                { center.x + hx, center.y + hy, center.z + hz },
                { center.x - hx, center.y - hy, center.z + hz },
                { center.x - hx, center.y + hy, center.z + hz }, { kZero, kZero, kOne });
        // 左面 (-X)
        addFace({ center.x - hx, center.y - hy, center.z + hz },
                { center.x - hx, center.y + hy, center.z + hz },
                { center.x - hx, center.y - hy, center.z - hz },
                { center.x - hx, center.y + hy, center.z - hz }, { kNegOne, kZero, kZero });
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
        size_t sizeInBytes = sizeof(VertexData) * vertices.size();
        outResource = DxUtils::CreateBufferResource(device, sizeInBytes);
        if (!outResource) return;

        void* mapped = nullptr;
        HRESULT hr = outResource->Map(0, nullptr, &mapped);
        if (SUCCEEDED(hr) && mapped) {
            std::memcpy(mapped, vertices.data(), sizeInBytes);
            outResource->Unmap(0, nullptr);
        }
        outVbView.BufferLocation = outResource->GetGPUVirtualAddress();
        outVbView.SizeInBytes = static_cast<UINT>(sizeInBytes);
        outVbView.StrideInBytes = sizeof(VertexData);
    }
}

MapBatchMesh::MapBatchMesh() = default;

MapBatchMesh::~MapBatchMesh() {
    Release();
}

void MapBatchMesh::EnsureInitialized() {
    if (!batchCubeObject_) {
        batchCubeObject_ = std::make_unique<CubeObject>();
        batchCubeObject_->SetAutoRegisterHierarchy(false);
        batchCubeObject_->Initialize();
    }
}

void MapBatchMesh::Rebuild(const MapGrid& grid) {
    auto engine = EngineResource::GetEngine();
    if (!engine || !engine->GetDevice()) return;

    EnsureInitialized();

    const float tileSize = grid.tileSize;
    const float buildingH = grid.buildingHeight;
    const float totalWidth = static_cast<float>(grid.width) * tileSize;
    const float totalHeight = static_cast<float>(grid.height) * tileSize;
    const float startX = -totalWidth * kHalf;
    const float startZ = -totalHeight * kHalf;

    std::vector<VertexData> buildingVertices;
    buildingVertices.reserve(grid.GetBuildingCount() * kVerticesPerBuildingBox);

    for (int gz = 0; gz < grid.height; ++gz) {
        for (int gx = 0; gx < grid.width; ++gx) {
            if (grid.GetTile(gx, gz) != kTileBuilding) continue;

            const float posX = startX + (static_cast<float>(gx) + kHalf) * tileSize;
            const float posZ = startZ + (static_cast<float>(gz) + kHalf) * tileSize;
            const float posY = buildingH * kHalf;

            AddBuildingBox(buildingVertices, { posX, posY, posZ }, { tileSize, buildingH, tileSize });
        }
    }

    UploadVertexBuffer(engine->GetDevice(), buildingVertices, vbResource_, vbView_, vertexCount_);
}

void MapBatchMesh::Draw(const Vector3& position, const Vector3& rotate, const Vector3& scale, const Vector4& color) {
    auto drawer = Object3DDrawer::GetInstance();
    if (!drawer || !batchCubeObject_ || vertexCount_ == 0) {
        return;
    }

    batchCubeObject_->SetPosition(position);
    batchCubeObject_->SetRotate(rotate);
    batchCubeObject_->SetScale(scale);
    batchCubeObject_->GetMaterialData()->color = color;
    batchCubeObject_->Update();
    drawer->Draw(batchCubeObject_.get(), vbView_, vertexCount_, kWhiteTextureKey, "", kPsoName);
}

void MapBatchMesh::Release() {
    auto deferredMgr = DeferredReleaseManager::GetInstance();
    if (vbResource_ && deferredMgr) {
        deferredMgr->Enqueue(std::move(vbResource_));
    }
    vbView_ = {};
    vertexCount_ = 0;
    batchCubeObject_.reset();
}
