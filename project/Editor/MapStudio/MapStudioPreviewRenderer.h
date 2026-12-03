#pragma once
#ifdef _USEIMGUI

#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/Texture/RenderTexture.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Objects/Light/Directional/DirectionalLight.h"
#include "Engine/Graphics/Objects/Light/Point/PointLight.h"
#include "Engine/Graphics/Objects/Light/Spot/SpotLight.h"
#include "Editor/MapStudio/MapStudioGimmickRenderer.h"
#include "Editor/MapStudio/MapStudioGimmickEditor.h"
#include "Scripts/Stage/MapData.h"
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <memory>

class CubeObject;
class BaseCamera;

/// <summary>
/// MapStudio の 3D プレビュー描画に必要なフレーム状態スナップショット
/// </summary>
struct MapStudioRenderContext {
    const BaseCamera* camera = nullptr;
    const MapGrid* mapGrid = nullptr;
    MapStudioGimmickRenderer* gimmickRenderer = nullptr;
    StudioGimmickDisplayOptions gimmickDisplayOptions{};
    StudioGimmickSelection selectedGimmick{};
    StudioGimmickHoverPreview gimmickHoverPreview{};
    StudioTool activeTool = StudioTool::BuildingPlace;
    bool showBuildings = true;
    bool isHoveredValid = false;
    int hoveredGridX = -1;
    int hoveredGridZ = -1;
    int bgColorIndex = 0;
};

/// <summary>
/// MapStudio の独立オフスクリーン 3D プレビュー描画（レンダーテクスチャ／DSV、
/// 専用カメラ・ライト定数バッファ、グリッド・境界線・ビル・ホバー枠のバッチ構築および描画）を
/// 担当する専用レンダラー。SceneHierarchy / CameraManager / LightManager に一切干渉しません。
/// </summary>
class MapStudioPreviewRenderer {
public:
    static constexpr uint32_t kDefaultPreviewWidth  = 1280;
    static constexpr uint32_t kDefaultPreviewHeight = 720;
    static constexpr UINT kStudioSrvHeapIndex = TextureManager::kReservedMapStudioIndex; // 予約スロット 5

    MapStudioPreviewRenderer();
    ~MapStudioPreviewRenderer();

    /// <summary>
    /// オフスクリーン描画ターゲット・専用定数バッファ・3Dバッチ用オブジェクトを初期化します。
    /// </summary>
    bool Initialize(const MapGrid& initialGrid);

    /// <summary>
    /// 保持している全 GPU リソースを安全に解放します。
    /// </summary>
    void ReleaseResources();

    /// <summary>
    /// グリッド線・境界線・START/GOALライン・コーナーポストの頂点バッファを再構築します。
    /// </summary>
    void RebuildGridAndBorderMeshes(const MapGrid& mapGrid);

    /// <summary>
    /// ビル配置メッシュの再構築フラグを立てます。
    /// </summary>
    void MarkBuildingMeshDirty() { isBuildingMeshDirty_ = true; }

    /// <summary>
    /// 3Dプレビューをオフスクリーン RenderTexture へ描画します。
    /// </summary>
    void Render(ID3D12GraphicsCommandList* cmdList, const MapStudioRenderContext& ctx);

    /// <summary>オフスクリーンプレビューリソースが初期化済みかを返します。</summary>
    bool IsInitialized() const { return isInitialized_; }
    /// <summary>ImGui 表示用のプレビューレンダーテクスチャ SRV GPU ハンドルを取得します。</summary>
    D3D12_GPU_DESCRIPTOR_HANDLE GetSrvGpuHandle() const { return srvGpuHandle_; }

    /// <summary>
    /// 背景色プリセット選択肢の配列と件数を取得します。
    /// </summary>
    static const char* const* GetBgColorPresetNames(int& outCount);

private:
    void InitializeStudioBuffers(ID3D12Device* device);
    void SyncStudioCameraBuffer(const BaseCamera* camera);
    void ApplyBackgroundColorIfChanged(int bgColorIndex);
    void RebuildBuildingMesh(const MapGrid& mapGrid);
    void RenderGridAndBorders(ID3D12GraphicsCommandList* cmdList, const MapStudioRenderContext& ctx);

private:
    bool isInitialized_ = false;
    int appliedBgColorIndex_ = 0;

    // プレビュー専用レンダーターゲット & 深度ステンシル
    std::unique_ptr<RenderTexture> previewRenderTexture_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvHeap_;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_{};
    D3D12_CPU_DESCRIPTOR_HANDLE srvCpuHandle_{};
    D3D12_GPU_DESCRIPTOR_HANDLE srvGpuHandle_{};

    Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap_;
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_{};

    // スタジオ独立 GPU 定数バッファ（メインシーンの CameraManager / LightManager と完全分離）
    Microsoft::WRL::ComPtr<ID3D12Resource> studioCameraResource_;
    CameraManager::CameraForGPU* studioCameraData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> studioDirLightResource_;
    DirectionalLightGroup* studioDirLightData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> studioPointLightResource_;
    PointLightGroup* studioPointLightData_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> studioSpotLightResource_;
    SpotLightGroup* studioSpotLightData_ = nullptr;

    // 独立 3D オブジェクト（全インスタンス SetAutoRegisterHierarchy(false) でヒエラルキー非登録）
    std::unique_ptr<CubeObject> previewGroundBase_;
    std::unique_ptr<CubeObject> previewStageGround_;
    std::unique_ptr<CubeObject> previewBuildingCube_;
    std::unique_ptr<CubeObject> previewHoverCube_;

    std::unique_ptr<CubeObject> gridBatchObject_;
    std::unique_ptr<CubeObject> majorGridBatchObject_;
    std::unique_ptr<CubeObject> borderBatchObject_;
    std::unique_ptr<CubeObject> startLineBatchObject_;
    std::unique_ptr<CubeObject> goalLineBatchObject_;
    std::unique_ptr<CubeObject> hoverBorderBatchObject_;

    Microsoft::WRL::ComPtr<ID3D12Resource> gridVbResource_;
    D3D12_VERTEX_BUFFER_VIEW gridVbView_{};
    uint32_t gridVertexCount_ = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> majorGridVbResource_;
    D3D12_VERTEX_BUFFER_VIEW majorGridVbView_{};
    uint32_t majorGridVertexCount_ = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> borderVbResource_;
    D3D12_VERTEX_BUFFER_VIEW borderVbView_{};
    uint32_t borderVertexCount_ = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> startLineVbResource_;
    D3D12_VERTEX_BUFFER_VIEW startLineVbView_{};
    uint32_t startLineVertexCount_ = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> goalLineVbResource_;
    D3D12_VERTEX_BUFFER_VIEW goalLineVbView_{};
    uint32_t goalLineVertexCount_ = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> hoverBorderVbResource_;
    D3D12_VERTEX_BUFFER_VIEW hoverBorderVbView_{};
    uint32_t hoverBorderVertexCount_ = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> buildingVbResource_;
    D3D12_VERTEX_BUFFER_VIEW buildingVbView_{};
    uint32_t buildingVertexCount_ = 0;
    bool isBuildingMeshDirty_ = true;

    int cachedGridWidth_ = -1;
    int cachedGridHeight_ = -1;
    float cachedTileSize_ = -1.0f;
};

#endif // _USEIMGUI
