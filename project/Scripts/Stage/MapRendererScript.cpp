#include "Scripts/Stage/MapRendererScript.h"
#include "Scripts/Stage/MapCollisionService.h"
#include "Scripts/Stage/MapBatchMesh.h"
#include "Scripts/Stage/MapGimmickDeployer.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/Components/BoxColliderComponent.h"
#include "Engine/Component/ScriptRegistry.h"
#include "Engine/Debug/DebugEditor.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Generic/GenericScene.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <filesystem>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

REGISTER_SCRIPT(MapRendererScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalfFactor = 0.5f;
    constexpr float kBoundaryWallThickness = 2.0f;
    constexpr float kBoundaryWallHeightBoost = 2.0f;
    constexpr float kFullWidthButton = -1.0f;
    constexpr float kStudioButtonHeight = 28.0f;
    constexpr Vector3 kZeroVec3 = { 0.0f, 0.0f, 0.0f };
    constexpr Vector3 kUnitColliderScale = { 1.0f, 1.0f, 1.0f };
    constexpr Vector3 kZeroColliderOffset = { 0.0f, 0.0f, 0.0f };

    std::string ToLowerAscii(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

    std::string NormalizePathKey(const std::string& rawPath) {
        if (rawPath.empty()) return "";
        std::error_code ec;
        std::filesystem::path p(rawPath);
        std::filesystem::path canonical = std::filesystem::weakly_canonical(p, ec);
        std::string normalized = ec ? p.lexically_normal().generic_string() : canonical.generic_string();
        return ToLowerAscii(normalized);
    }

    bool IsSameMapAssetPath(const std::string& pathA, const std::string& pathB) {
        if (pathA.empty() || pathB.empty()) return false;
        const std::string normA = NormalizePathKey(pathA);
        const std::string normB = NormalizePathKey(pathB);
        if (!normA.empty() && normA == normB) {
            return true;
        }
        const std::string fileA = ToLowerAscii(std::filesystem::path(pathA).filename().string());
        const std::string fileB = ToLowerAscii(std::filesystem::path(pathB).filename().string());
        return !fileA.empty() && fileA == fileB;
    }
}

MapRendererScript::MapRendererScript()
    : ScriptComponent("MapRendererScript")
    , batchMesh_(std::make_unique<MapBatchMesh>())
    , gimmickDeployer_(std::make_unique<MapGimmickDeployer>()) {
}

MapRendererScript::~MapRendererScript() {
    UnregisterInstance();
    if (batchMesh_) {
        batchMesh_->Release();
    }
    boundaryColliders_.clear();
    if (gimmickDeployer_) {
        gimmickDeployer_->ResetTracking();
    }
}

size_t MapRendererScript::GetSpawnedGimmickCount() const {
    return gimmickDeployer_ ? gimmickDeployer_->GetDeployedCount() : 0;
}

void MapRendererScript::RegisterInstance() {
    if (std::find(sInstances_.begin(), sInstances_.end(), this) == sInstances_.end()) {
        sInstances_.push_back(this);
    }
    if (!sInstance_) {
        sInstance_ = this;
    }
}

void MapRendererScript::UnregisterInstance() {
    auto it = std::find(sInstances_.begin(), sInstances_.end(), this);
    if (it != sInstances_.end()) {
        sInstances_.erase(it);
    }
    if (sInstance_ == this) {
        sInstance_ = sInstances_.empty() ? nullptr : sInstances_.front();
    }
}

void MapRendererScript::Awake() {
    sInstance_ = this;
    RegisterInstance();

    if (batchMesh_) {
        batchMesh_->EnsureInitialized();
    }
    if (!isMapLoaded_ && !mapAssetPath_.empty()) {
        LoadMapAsset(mapAssetPath_);
    }
}

void MapRendererScript::Start() {
    RegisterInstance();

    if (batchMesh_) {
        batchMesh_->EnsureInitialized();
    }
    if (!isMapLoaded_ && !mapAssetPath_.empty()) {
        LoadMapAsset(mapAssetPath_);
    }
}

void MapRendererScript::OnUpdate() {
    if (isMeshDirty_ && batchMesh_) {
        batchMesh_->Rebuild(mapGrid_);
        isMeshDirty_ = false;
    }
}

void MapRendererScript::Draw() {
    if (!owner_ || !owner_->IsVisible() || !isActive_ || !isMapLoaded_ || !batchMesh_) return;

    // 距離カリング判定（現在エリア±1エリアのみ描画）
    if (auto* phaseCtrl = GamePhaseControllerScript::GetInstance()) {
        int curArea = phaseCtrl->GetCurrentArea();
        float centerZ = owner_->GetPosition().z;
        constexpr float kHalfAreaSpan = kAreaSpanZ * kHalfFactor;
        int myArea = static_cast<int>(std::floor((centerZ + kHalfAreaSpan) / kAreaSpanZ));
        if (myArea < 0) {
            myArea = 0;
        }

        if (std::abs(myArea - curArea) > kMaxVisibleAreaDelta) {
            return;
        }
    }

    if (isMeshDirty_) {
        batchMesh_->Rebuild(mapGrid_);
        isMeshDirty_ = false;
    }

    batchMesh_->Draw(owner_->GetPosition(), owner_->GetRotate(), owner_->GetScale(), mapGrid_.buildingColor);
}

void MapRendererScript::OnDestroy() {
    UnregisterInstance();
    if (batchMesh_) {
        batchMesh_->Release();
    }
    ClearMapGeometry();
}

int MapRendererScript::ResolveAreaIndex() const {
    if (!owner_) return kMinAreaIndex;
    const float centerZ = owner_->GetPosition().z;
    const int areaIdx = static_cast<int>(std::floor(centerZ / kAreaSpanZ));
    return std::clamp(areaIdx, kMinAreaIndex, kMaxAreaIndex);
}

bool MapRendererScript::LoadMapAsset(const std::string& filePath) {
    std::string targetPath = filePath.empty() ? mapAssetPath_ : filePath;
    std::string resolvedPath;
    if (!MapCollisionService::LoadFromFile(targetPath, mapGrid_, resolvedPath)) {
        return false;
    }

    mapAssetPath_ = resolvedPath;
    isMapLoaded_ = true;
    BuildMapGeometry();
    return true;
}

size_t MapRendererScript::ReloadMatchingMapAsset(const std::string& savedFilePath) {
    if (savedFilePath.empty()) return 0;

    size_t reloadedCount = 0;
    const auto instancesSnapshot = sInstances_;
    for (auto* renderer : instancesSnapshot) {
        if (!renderer) continue;
        if (IsSameMapAssetPath(renderer->GetMapAssetPath(), savedFilePath)) {
            if (renderer->LoadMapAsset(savedFilePath)) {
                ++reloadedCount;
            }
        }
    }
    return reloadedCount;
}

size_t MapRendererScript::ReloadAllMapAssets() {
    size_t reloadedCount = 0;
    const auto instancesSnapshot = sInstances_;
    for (auto* renderer : instancesSnapshot) {
        if (!renderer || renderer->GetMapAssetPath().empty()) continue;
        if (renderer->LoadMapAsset(renderer->GetMapAssetPath())) {
            ++reloadedCount;
        }
    }
    return reloadedCount;
}

void MapRendererScript::ClearMapGeometry() {
    ClearBoundaryColliders();
    ClearSpawnedGimmicks();
}

void MapRendererScript::BuildMapGeometry() {
    ClearMapGeometry();
    if (batchMesh_) {
        batchMesh_->Rebuild(mapGrid_);
    }
    isMeshDirty_ = false;
    if (generateColliders_) {
        BuildBoundaryColliders();
    }
    if (spawnGimmicks_) {
        RebuildGimmicksFromMapGrid();
    }
}

void MapRendererScript::BuildBoundaryColliders() {
    ClearBoundaryColliders();
    if (!generateColliders_ || !owner_) return;

    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (!scene) return;

    Vector3 basePos = owner_->GetPosition();
    const float tileSize = mapGrid_.tileSize;
    const float buildingH = mapGrid_.buildingHeight;
    const float totalWidth = static_cast<float>(mapGrid_.width) * tileSize;
    const float totalHeight = static_cast<float>(mapGrid_.height) * tileSize;
    const float halfWidth = totalWidth * kHalfFactor;

    auto leftWall = std::make_unique<GameObject>("MapBoundary_Left");
    leftWall->SetHideInHierarchy(true);
    leftWall->SetTransient(true);
    leftWall->SetPosition({ basePos.x - halfWidth - kBoundaryWallThickness * kHalfFactor, basePos.y + buildingH * kHalfFactor, basePos.z });
    leftWall->SetScale({ kBoundaryWallThickness, buildingH * kBoundaryWallHeightBoost, totalHeight });
    auto* colLeft = leftWall->AddComponent<BoxColliderComponent>();
    colLeft->SetSize(kUnitColliderScale);
    colLeft->SetCenterOffset(kZeroColliderOffset);
    colLeft->SetShowDebugGizmo(false);
    boundaryColliders_.push_back(leftWall.get());
    scene->AddGameObject(std::move(leftWall));

    auto rightWall = std::make_unique<GameObject>("MapBoundary_Right");
    rightWall->SetHideInHierarchy(true);
    rightWall->SetTransient(true);
    rightWall->SetPosition({
        basePos.x + halfWidth + kBoundaryWallThickness * kHalfFactor,
        basePos.y + buildingH * kHalfFactor,
        basePos.z
    });
    rightWall->SetScale({ kBoundaryWallThickness, buildingH * kBoundaryWallHeightBoost, totalHeight });
    auto* colRight = rightWall->AddComponent<BoxColliderComponent>();
    colRight->SetSize(kUnitColliderScale);
    colRight->SetCenterOffset(kZeroColliderOffset);
    colRight->SetShowDebugGizmo(false);
    boundaryColliders_.push_back(rightWall.get());
    scene->AddGameObject(std::move(rightWall));
}

void MapRendererScript::ClearBoundaryColliders() {
    auto* scene = dynamic_cast<GenericScene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene) {
        for (auto* obj : boundaryColliders_) {
            if (obj) {
                scene->DestroyGameObject(obj);
            }
        }
    }
    boundaryColliders_.clear();
}

void MapRendererScript::RebuildGimmicksFromMapGrid() {
    if (!gimmickDeployer_) return;
    if (!spawnGimmicks_ || !owner_) {
        gimmickDeployer_->ClearDeployed();
        return;
    }
    gimmickDeployer_->DeployFromMapGrid(mapGrid_, owner_->GetPosition(), ResolveAreaIndex());
}

void MapRendererScript::ClearSpawnedGimmicks() {
    if (gimmickDeployer_) {
        gimmickDeployer_->ClearDeployed();
    }
}

Vector3 MapRendererScript::GetMapWorldMin() const {
    auto* owner = GetOwner();
    Vector3 basePos = owner ? owner->GetPosition() : kZeroVec3;
    return MapCollisionService::ComputeWorldMin(mapGrid_, basePos);
}

Vector3 MapRendererScript::GetMapWorldMax() const {
    auto* owner = GetOwner();
    Vector3 basePos = owner ? owner->GetPosition() : kZeroVec3;
    return MapCollisionService::ComputeWorldMax(mapGrid_, basePos);
}

bool MapRendererScript::IsInsideBuilding(const Vector3& worldPos, float radius) {
    for (auto* renderer : sInstances_) {
        if (!renderer || !renderer->isMapLoaded_) continue;
        auto* owner = renderer->GetOwner();
        Vector3 basePos = owner ? owner->GetPosition() : kZeroVec3;
        if (MapCollisionService::IsInsideGrid(renderer->mapGrid_, basePos, worldPos, radius)) {
            return true;
        }
    }
    return false;
}

Vector3 MapRendererScript::GetBuildingPushout(const Vector3& worldPos, float radius) {
    Vector3 totalPushout = kZeroVec3;
    if (radius <= kZero) return totalPushout;

    for (auto* renderer : sInstances_) {
        if (!renderer || !renderer->isMapLoaded_) continue;
        auto* owner = renderer->GetOwner();
        Vector3 basePos = owner ? owner->GetPosition() : kZeroVec3;
        Vector3 gridPush = MapCollisionService::ComputeGridPushout(renderer->mapGrid_, basePos, worldPos, radius);
        totalPushout.x += gridPush.x;
        totalPushout.y += gridPush.y;
        totalPushout.z += gridPush.z;
    }
    return totalPushout;
}

bool MapRendererScript::HasLineOfSightXZ(const Vector3& fromWorld, const Vector3& toWorld, float radius) {
    for (auto* renderer : sInstances_) {
        if (!renderer || !renderer->isMapLoaded_) continue;
        auto* owner = renderer->GetOwner();
        Vector3 basePos = owner ? owner->GetPosition() : kZeroVec3;
        if (!MapCollisionService::HasDirectLineOfSight(renderer->mapGrid_, basePos, fromWorld, toWorld, radius)) {
            return false;
        }
    }
    return true;
}

bool MapRendererScript::TryGetNextNavigationWaypoint(const Vector3& fromWorld, const Vector3& toWorld, Vector3& outNextWorld) {
    MapRendererScript* bestRenderer = nullptr;
    float bestDistZ = kZero;

    for (auto* renderer : sInstances_) {
        if (!renderer || !renderer->isMapLoaded_) continue;
        auto* owner = renderer->GetOwner();
        Vector3 basePos = owner ? owner->GetPosition() : kZeroVec3;
        const Vector3 worldMin = MapCollisionService::ComputeWorldMin(renderer->mapGrid_, basePos);
        const Vector3 worldMax = MapCollisionService::ComputeWorldMax(renderer->mapGrid_, basePos);

        // fromWorld を直接包含するエリアがあれば最優先で採用
        if (fromWorld.z >= worldMin.z && fromWorld.z <= worldMax.z) {
            bestRenderer = renderer;
            break;
        }

        const float distZ = std::abs(fromWorld.z - basePos.z);
        if (!bestRenderer || distZ < bestDistZ) {
            bestRenderer = renderer;
            bestDistZ = distZ;
        }
    }

    if (!bestRenderer) {
        return false;
    }

    auto* owner = bestRenderer->GetOwner();
    Vector3 basePos = owner ? owner->GetPosition() : kZeroVec3;
    return MapCollisionService::ComputeNextPathWaypoint(bestRenderer->mapGrid_, basePos, fromWorld, toWorld, outNextWorld);
}

void MapRendererScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 0.3f, 0.8f, 1.0f, 1.0f };
    constexpr ImVec4 kStatusOkColor = { 0.2f, 1.0f, 0.3f, 1.0f };
    constexpr ImVec4 kStatusErrColor = { 1.0f, 0.3f, 0.3f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【マップレンダラー (MapRenderer - バッチ高速化版)】");
    ImGui::Separator();

    char pathBuf[kMaxPathBufferLength] = {};
    strcpy_s(pathBuf, mapAssetPath_.c_str());
    if (ImGui::InputText("マップアセット##MapAssetPath", pathBuf, sizeof(pathBuf))) {
        mapAssetPath_ = pathBuf;
    }

    if (ImGui::Button("再読込 (Reload)")) {
        LoadMapAsset(mapAssetPath_);
    }
    ImGui::SameLine();
    if (ImGui::Button("クリア (Clear)")) {
        ClearMapGeometry();
        if (batchMesh_) {
            batchMesh_->Release();
        }
        isMapLoaded_ = false;
    }

    if (ImGui::Checkbox("境界コライダー自動生成 (BoxCollider)", &generateColliders_)) {
        if (generateColliders_) {
            BuildBoundaryColliders();
        } else {
            ClearBoundaryColliders();
        }
    }

    if (ImGui::Checkbox("マップJSONギミック自動展開", &spawnGimmicks_)) {
        if (spawnGimmicks_) {
            RebuildGimmicksFromMapGrid();
        } else {
            ClearSpawnedGimmicks();
        }
    }

    ImGui::Spacing();
    if (isMapLoaded_) {
        uint32_t vertCount = batchMesh_ ? batchMesh_->GetVertexCount() : 0;
        ImGui::TextColored(kStatusOkColor, "状態: ロード完了 (%d x %d マス)", mapGrid_.width, mapGrid_.height);
        ImGui::Text("タイルサイズ: %.1f m / ビル高さ: %.1f m", mapGrid_.tileSize, mapGrid_.buildingHeight);
        ImGui::Text("結合バッチ頂点数: %u (Drawコール: 1回)", vertCount);
        ImGui::Text("外枠コライダー数: %zu 個 (軽量化済み)", boundaryColliders_.size());
        ImGui::Text("展開済みギミック: 敵 %zu / トラップ %zu (計 %zu 個)",
            mapGrid_.enemySpawns.size(), mapGrid_.restraintTraps.size(), GetSpawnedGimmickCount());
    } else {
        ImGui::TextColored(kStatusErrColor, "状態: 未ロード");
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button("Map Studio で編集... (Edit in Studio)", ImVec2(kFullWidthButton, kStudioButtonHeight))) {
        if (auto* editor = DebugEditor::GetInstance()) {
            editor->OpenMapStudio(mapAssetPath_);
        }
    }
#endif
}
