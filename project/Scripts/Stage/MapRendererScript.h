#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Scripts/Stage/MapData.h"
#include <memory>
#include <string>
#include <vector>

class GameObject;
class MapBatchMesh;
class MapGimmickDeployer;

/// <summary>
/// マップアセット（JSON）を統括し、空間衝突クエリ（MapCollisionService）・
/// 静的バッチ描画（MapBatchMesh）・コース外枠境界コライダー・ランタイムギミック展開（MapGimmickDeployer）を
/// 連携させるスクリプトコンポーネント
/// </summary>
class MapRendererScript : public ScriptComponent {
public:
    MapRendererScript();
    ~MapRendererScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void OnDestroy() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 代表となる MapRendererScript のアクティブインスタンスを取得します。
    /// </summary>
    static MapRendererScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// シーン上に存在するすべての MapRendererScript インスタンス一覧を取得します。
    /// </summary>
    static const std::vector<MapRendererScript*>& GetAllInstances() { return sInstances_; }

    /// <summary>
    /// マップJSONアセットを指定して読み込み、静的バッチメッシュおよび境界コライダーを構築します。
    /// </summary>
    bool LoadMapAsset(const std::string& filePath);

    /// <summary>
    /// 現在展開されている境界コライダーをシーンから削除します。
    /// </summary>
    void ClearMapGeometry();

    /// <summary>
    /// ロード済みのマップグリッドデータ（ビル配置・ギミック一覧）を取得します。
    /// </summary>
    const MapGrid& GetMapGrid() const { return mapGrid_; }

    /// <summary>
    /// 現在設定されているマップJSONアセットファイルパスを取得します。
    /// </summary>
    const std::string& GetMapAssetPath() const { return mapAssetPath_; }

    /// <summary>
    /// 読み込み対象のマップJSONアセットファイルパスを設定します。
    /// </summary>
    void SetMapAssetPath(const std::string& path) { mapAssetPath_ = path; }

    /// <summary>
    /// マップアセットの読み込みが完了しているかを取得します。
    /// </summary>
    bool IsMapLoaded() const { return isMapLoaded_; }

    /// <summary>
    /// コース外枠の境界コライダー自動生成の有効/無効を設定します。
    /// </summary>
    void SetGenerateColliders(bool enable) { generateColliders_ = enable; }

    /// <summary>
    /// コース外枠の境界コライダー自動生成が有効であるかを取得します。
    /// </summary>
    bool IsGenerateColliders() const { return generateColliders_; }

    /// <summary>
    /// マップJSON定義からのステージギミック自動展開の有効/無効を設定します。
    /// </summary>
    void SetSpawnGimmicks(bool enable) { spawnGimmicks_ = enable; }

    /// <summary>
    /// マップJSON定義からのステージギミック自動展開が有効であるかを取得します。
    /// </summary>
    bool IsSpawnGimmicks() const { return spawnGimmicks_; }

    /// <summary>
    /// このマップレンダラーが展開しているステージギミック数を取得します。
    /// </summary>
    size_t GetSpawnedGimmickCount() const;

    /// <summary>
    /// 指定されたマップJSONファイルパスに一致する全ロード済み MapRendererScript をホットリロードします。
    /// （ビルバッチメッシュ・境界コライダー・敵スポーン／拘束トラップを即時再展開）
    /// </summary>
    static size_t ReloadMatchingMapAsset(const std::string& savedFilePath);

    /// <summary>
    /// シーン上に存在するすべての MapRendererScript のマップJSONを再読込・再展開します。
    /// </summary>
    static size_t ReloadAllMapAssets();

    /// <summary>
    /// このマップグリッドのワールド空間最小座標（Min）を取得します。
    /// </summary>
    Vector3 GetMapWorldMin() const;

    /// <summary>
    /// このマップグリッドのワールド空間最大座標（Max）を取得します。
    /// </summary>
    Vector3 GetMapWorldMax() const;

    /// <summary>
    /// 指定された3Dワールド座標が全ロード済みエリアのビル内部（またはマージン半径内）にあるかを判定します。
    /// </summary>
    static bool IsInsideBuilding(const Vector3& worldPos, float radius = 0.0f);

    /// <summary>
    /// 指定されたワールド座標がビルと干渉している場合、道路方向への押し返しベクトルを計算します。
    /// </summary>
    static Vector3 GetBuildingPushout(const Vector3& worldPos, float radius);

    /// <summary>
    /// 全ロード済みエリアのビル群に対し、2点間のXZ水平直通視線（ビル遮蔽なし）があるかを判定します。
    /// </summary>
    static bool HasLineOfSightXZ(const Vector3& fromWorld, const Vector3& toWorld, float radius = 0.0f);

    /// <summary>
    /// ビルグリッド上の最短BFS経路に基づき、fromWorld から toWorld へ壁を迂回するための次ウェイポイント座標を取得します。
    /// </summary>
    static bool TryGetNextNavigationWaypoint(const Vector3& fromWorld, const Vector3& toWorld, Vector3& outNextWorld);

private:
    void RegisterInstance();
    void UnregisterInstance();
    int ResolveAreaIndex() const;
    void BuildMapGeometry();
    void BuildBoundaryColliders();
    void ClearBoundaryColliders();
    void RebuildGimmicksFromMapGrid();
    void ClearSpawnedGimmicks();

private:
    static constexpr size_t kMaxPathBufferLength = 256;
    static constexpr float kAreaSpanZ = 120.0f;
    static constexpr int kMinAreaIndex = 0;
    static constexpr int kMaxAreaIndex = 3;
    static constexpr int kMaxVisibleAreaDelta = 1;

    std::string mapAssetPath_ = "resources/Maps/Stage1_Area0.json";
    bool generateColliders_ = true;
    bool spawnGimmicks_ = true;
    bool isMapLoaded_ = false;
    bool isMeshDirty_ = false;

    MapGrid mapGrid_;
    std::unique_ptr<MapBatchMesh> batchMesh_;
    std::unique_ptr<MapGimmickDeployer> gimmickDeployer_;
    std::vector<GameObject*> boundaryColliders_;

    static inline MapRendererScript* sInstance_ = nullptr;
    static inline std::vector<MapRendererScript*> sInstances_;
};
