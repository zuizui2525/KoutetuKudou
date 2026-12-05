#include "Scripts/Stage/MapBatchMesh.h"
#include "Engine/Graphics/Objects/3d/Cube/CubeObject.h"
#include "Engine/Graphics/Objects/3d/Drawer/Object3DDrawer.h"
#include "Engine/Graphics/Objects/3d/Model/ModelLoader.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include "Engine/Base/Utils/DxUtils.h"
#include "Engine/Base/DeferredRelease/DeferredReleaseManager.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Zuizui.h"
#include <array>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kNegOne = -1.0f;
    constexpr float kEpsilon = 0.0001f;
    constexpr int kHalfLambertLightingMode = 2;
    constexpr size_t kFallbackVerticesPerBuilding = 30;
    constexpr size_t kBuildingVariantCount = 4;
    constexpr uint32_t kQuarterTurnCount = 4;
    constexpr uint32_t kQuarterTurnMask = 3u;
    constexpr int kHashOffsetX = 17;
    constexpr int kHashOffsetZ = 31;
    constexpr uint32_t kHashPrimeX = 73856093u;
    constexpr uint32_t kHashPrimeZ = 19349663u;
    constexpr uint32_t kHashMixShift = 13u;
    constexpr uint32_t kHeightHashShift = 8u;
    constexpr uint32_t kHeightHashMask = 0xFFu;
    constexpr float kHeightHashDivisor = 255.0f;
    constexpr float kMinHeightRatio = 0.82f;
    constexpr float kMaxHeightRatio = 1.22f;
    // マットな廃墟コンクリート外壁（正面フラッシュライトや敵ライトの鏡面反射による白飛びを防止）
    constexpr float kBuildingShininess = 0.0f;

    constexpr const char* kBuildingVariantPaths[kBuildingVariantCount] = {
        "resources/obj/horror/buildings/ruin_building_a.obj",
        "resources/obj/horror/buildings/ruin_building_b.obj",
        "resources/obj/horror/buildings/ruin_building_c.obj",
        "resources/obj/horror/buildings/ruin_building_d.obj"
    };
    const std::string kHorrorBuildingTexturePath = "resources/Textures/Horror/horror_building_atlas.png";
    const std::string kWhiteTextureKey = "white";
    const std::string kPsoName = "Object3D";

    struct BuildingTemplateCache {
        bool initialized = false;
        std::array<std::vector<VertexData>, kBuildingVariantCount> variants;
    };

    BuildingTemplateCache& GetBuildingTemplates() {
        static BuildingTemplateCache sCache;
        if (!sCache.initialized) {
            for (size_t i = 0; i < kBuildingVariantCount; ++i) {
                ModelData data = ModelLoader::LoadObjFile(kBuildingVariantPaths[i]);
                if (!data.vertices.empty() && !data.indices.empty()) {
                    sCache.variants[i].reserve(data.indices.size());
                    for (uint32_t idx : data.indices) {
                        if (idx < data.vertices.size()) {
                            sCache.variants[i].push_back(data.vertices[idx]);
                        }
                    }
                }
            }
            sCache.initialized = true;
        }
        return sCache;
    }

    // 90度単位回転テーブル（0, 90, 180, 270度）
    void RotateXZQuarterTurn(float x, float z, uint32_t quarterTurn, float& outX, float& outZ) {
        switch (quarterTurn & kQuarterTurnMask) {
        case 1u:
            outX = z;
            outZ = -x;
            break;
        case 2u:
            outX = -x;
            outZ = -z;
            break;
        case 3u:
            outX = -z;
            outZ = x;
            break;
        default:
            outX = x;
            outZ = z;
            break;
        }
    }

    // 廃墟ビルテンプレート頂点を指定セル座標・回転・高さへ変換してバッチ頂点列へ追加
    void AppendBuildingVariant(
        std::vector<VertexData>& vertices,
        const std::vector<VertexData>& tpl,
        float posX,
        float posZ,
        float tileSize,
        float heightScale,
        uint32_t quarterTurn) {
        const float invTile = (tileSize > kEpsilon) ? (kOne / tileSize) : kOne;
        const float invHeight = (heightScale > kEpsilon) ? (kOne / heightScale) : kOne;

        for (const VertexData& src : tpl) {
            float rx = kZero;
            float rz = kZero;
            RotateXZQuarterTurn(src.position.x, src.position.z, quarterTurn, rx, rz);

            float rnx = kZero;
            float rnz = kZero;
            RotateXZQuarterTurn(src.normal.x, src.normal.z, quarterTurn, rnx, rnz);

            // 非一様スケール（幅・高さ比）に対応した法線逆転置補正
            float nx = rnx * invTile;
            float ny = src.normal.y * invHeight;
            float nz = rnz * invTile;
            const float nLen = std::sqrt(nx * nx + ny * ny + nz * nz);
            if (nLen > kEpsilon) {
                nx /= nLen;
                ny /= nLen;
                nz /= nLen;
            } else {
                nx = kZero;
                ny = kOne;
                nz = kZero;
            }

            VertexData dst{};
            dst.position = { posX + rx * tileSize, src.position.y * heightScale, posZ + rz * tileSize, kOne };
            dst.texcoord = src.texcoord;
            dst.normal = { nx, ny, nz };
            vertices.push_back(dst);
        }
    }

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
        batchCubeObject_->Initialize(kHalfLambertLightingMode);
        batchCubeObject_->SetShininess(kBuildingShininess);
    }
    if (auto* texMgr = TextureResource::GetTextureManager()) {
        texMgr->LoadTextureByPath(kHorrorBuildingTexturePath);
    }
}

const std::string& MapBatchMesh::GetBuildingTexturePath() {
    return kHorrorBuildingTexturePath;
}

void MapBatchMesh::BuildBuildingVertices(const MapGrid& grid, std::vector<VertexData>& outVertices) {
    outVertices.clear();

    const float tileSize = grid.tileSize;
    const float buildingH = grid.buildingHeight;
    const float totalWidth = static_cast<float>(grid.width) * tileSize;
    const float totalHeight = static_cast<float>(grid.height) * tileSize;
    const float startX = -totalWidth * kHalf;
    const float startZ = -totalHeight * kHalf;

    const auto& templates = GetBuildingTemplates();
    size_t maxTemplateVerts = kFallbackVerticesPerBuilding;
    for (const auto& variant : templates.variants) {
        if (variant.size() > maxTemplateVerts) {
            maxTemplateVerts = variant.size();
        }
    }

    outVertices.reserve(grid.GetBuildingCount() * maxTemplateVerts);

    for (int gz = 0; gz < grid.height; ++gz) {
        for (int gx = 0; gx < grid.width; ++gx) {
            if (grid.GetTile(gx, gz) != kTileBuilding) continue;

            const float posX = startX + (static_cast<float>(gx) + kHalf) * tileSize;
            const float posZ = startZ + (static_cast<float>(gz) + kHalf) * tileSize;

            uint32_t hash = (static_cast<uint32_t>(gx + kHashOffsetX) * kHashPrimeX)
                ^ (static_cast<uint32_t>(gz + kHashOffsetZ) * kHashPrimeZ);
            hash ^= (hash >> kHashMixShift);

            const size_t variantIdx = static_cast<size_t>(hash % kBuildingVariantCount);
            const uint32_t quarterTurn = (hash / static_cast<uint32_t>(kBuildingVariantCount)) % kQuarterTurnCount;
            const float heightT = static_cast<float>((hash >> kHeightHashShift) & kHeightHashMask) / kHeightHashDivisor;
            const float effectiveHeight = buildingH * (kMinHeightRatio + (kMaxHeightRatio - kMinHeightRatio) * heightT);

            const auto& tpl = templates.variants[variantIdx];
            if (!tpl.empty()) {
                AppendBuildingVariant(outVertices, tpl, posX, posZ, tileSize, effectiveHeight, quarterTurn);
            } else {
                AddBuildingBox(outVertices, { posX, effectiveHeight * kHalf, posZ }, { tileSize, effectiveHeight, tileSize });
            }
        }
    }
}

void MapBatchMesh::Rebuild(const MapGrid& grid) {
    auto engine = EngineResource::GetEngine();
    if (!engine || !engine->GetDevice()) return;

    EnsureInitialized();

    std::vector<VertexData> buildingVertices;
    BuildBuildingVertices(grid, buildingVertices);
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
    batchCubeObject_->SetLightingMode(kHalfLambertLightingMode);
    batchCubeObject_->GetMaterialData()->color = color;
    batchCubeObject_->Update();

    std::string texKey = kWhiteTextureKey;
    if (auto* texMgr = TextureResource::GetTextureManager()) {
        const std::string resolvedKey = texMgr->LoadTextureByPath(kHorrorBuildingTexturePath);
        if (!resolvedKey.empty()) {
            texKey = resolvedKey;
        }
    }
    drawer->Draw(batchCubeObject_.get(), vbView_, vertexCount_, texKey, "", kPsoName);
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
