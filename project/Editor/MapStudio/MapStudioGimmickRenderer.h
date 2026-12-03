#pragma once
#ifdef _USEIMGUI

#include "Engine/Math/MathStructs.h"
#include "Scripts/Stage/MapData.h"
#include <cstdint>
#include <memory>
#include <vector>

class BaseCamera;
class FlatRingObject;
class CylinderObject;
struct ImDrawList;

/// <summary>
/// MapStudio 上で選択・ヒットテスト対象となるギミックの種別
/// </summary>
enum class StudioGimmickKind {
    None = 0,
    EnemySpawn,
    RestraintTrap
};

/// <summary>
/// MapStudio 上で選択中（またはピッキング結果）のギミック識別子
/// </summary>
struct StudioGimmickSelection {
    StudioGimmickKind kind = StudioGimmickKind::None;
    int index = -1;

    /// <summary>有効なギミックが選択されているかを返します。</summary>
    bool IsValid() const { return kind != StudioGimmickKind::None && index >= 0; }
    /// <summary>選択状態を解除します。</summary>
    void Clear() { kind = StudioGimmickKind::None; index = -1; }
    /// <summary>同一ギミックを指しているか比較します。</summary>
    bool operator==(const StudioGimmickSelection& rhs) const {
        return kind == rhs.kind && index == rhs.index;
    }
};

/// <summary>
/// ギミック配置ツール使用時のホバーゴースト描画情報
/// </summary>
struct StudioGimmickHoverPreview {
    bool active = false;
    StudioGimmickKind kind = StudioGimmickKind::None;
    bool isBoss = false;
    bool triggerRush = true;
    bool isBlockedByBuilding = false;
    Vector3 localPos = { 0.0f, 0.0f, 0.0f };
    float radius = kDefaultSpawnRadius;
};

/// <summary>
/// MapStudio のギミック表示レイヤー設定
/// </summary>
struct StudioGimmickDisplayOptions {
    bool showEnemySpawns = true;
    bool showRestraintTraps = true;
    bool showLabels2D = true;
};

/// <summary>
/// MapStudio の 3D ビューポートにおける敵スポーン円・拘束トラップ檻・選択ハイライト・
/// ホバーゴーストの3D描画、2D投影ラベル描画、および地面座標ピッキングを担当する専用モジュール
/// </summary>
class MapStudioGimmickRenderer {
public:
    MapStudioGimmickRenderer();
    ~MapStudioGimmickRenderer();

    /// <summary>
    /// 保持している GPU プリミティブプールを安全に解放します。
    /// </summary>
    void ReleaseResources();

    /// <summary>
    /// マップ内の全ギミック・選択強調・ホバーゴーストを 3D プレビューへ半透明描画します。
    /// （MapStudioWindow::RenderPreview の不透明ビル描画後に呼び出してください）
    /// </summary>
    void Render3D(
        const MapGrid& mapGrid,
        const StudioGimmickDisplayOptions& options,
        const StudioGimmickSelection& selection,
        const StudioGimmickHoverPreview& hoverPreview);

    /// <summary>
    /// 3D プレビュー上の各ギミック位置を 2D ビューポート座標へ投影し、識別バッジを重ね描画します。
    /// </summary>
    void DrawViewportLabels(
        ImDrawList* drawList,
        const BaseCamera* camera,
        const Vector2& viewportScreenPos,
        const Vector2& viewportSize,
        const MapGrid& mapGrid,
        const StudioGimmickDisplayOptions& options,
        const StudioGimmickSelection& selection) const;

    /// <summary>
    /// 地面ローカル座標から最も近い表示中ギミックをヒットテストします。
    /// </summary>
    static StudioGimmickSelection PickGimmickAtGroundPos(
        const MapGrid& mapGrid,
        const Vector3& groundLocalPos,
        const StudioGimmickDisplayOptions& options);

private:
    struct GimmickColorSet {
        Vector4 disc;
        Vector4 ring;
        Vector4 cylinder;
        Vector4 badgeAccent;
    };

    void BeginFrame();
    FlatRingObject* AcquireDisc();
    FlatRingObject* AcquireRing();
    CylinderObject* AcquireCylinder();

    void DrawFlatDisc(const Vector3& pos, float radius, const Vector4& color);
    void DrawFlatRing(const Vector3& pos, float radius, const Vector4& color, float yawRad = 0.0f);
    void DrawVerticalCylinder(const Vector3& basePos, float radius, float height, const Vector4& color, float yawRad);
    void DrawSelectionHighlight(const Vector3& localPos, float radius);

    void DrawEnemySpawn3D(const EnemySpawnGimmickData& data, bool isSelected);
    void DrawRestraintTrap3D(const RestraintTrapGimmickData& data, bool isSelected);
    void DrawHoverPreview3D(const StudioGimmickHoverPreview& hoverPreview);

    static GimmickColorSet ResolveEnemyColorSet(const EnemySpawnGimmickData& data);
    static bool ProjectWorldToViewport(
        const Vector3& worldPos,
        const Matrix4x4& viewProj,
        const Vector2& viewportScreenPos,
        const Vector2& viewportSize,
        Vector2& outScreenPos);
    static void DrawLabelBadge(
        ImDrawList* drawList,
        const Vector2& screenPos,
        const char* text,
        const Vector4& accentColor,
        bool isSelected);

private:
    // プリミティブ分割数・基本形状定数
    static constexpr uint32_t kRingDivideCount = 32;
    static constexpr uint32_t kCylinderSubdivisions = 24;
    static constexpr int kUnlitLightingMode = 0;
    static constexpr float kUnitBaseRadius = 1.0f;
    static constexpr float kUnitBaseHeight = 1.0f;
    static constexpr float kDiscInnerRadius = 0.0f;
    static constexpr float kRingInnerRadius = 0.86f;

    // 地面グリッド厚み（最大 0.10m）より上に浮かせて Z-fighting を防止する高さ定数
    static constexpr float kGroundDiscElevation = 0.125f;
    static constexpr float kGroundRingElevation = 0.145f;
    static constexpr float kRushInnerRingElevation = 0.160f;
    static constexpr float kSelectionRingElevation = 0.175f;
    static constexpr float kHoverDiscElevation = 0.190f;
    static constexpr float kHoverRingElevation = 0.205f;

    // ピッキング・ラベル定数
    static constexpr float kMinPickRadius = 1.5f;
    static constexpr float kNearClipW = 0.05f;

    // GPU 定数バッファ競合回避用の独立インスタンスプール
    std::vector<std::unique_ptr<FlatRingObject>> discPool_;
    std::vector<std::unique_ptr<FlatRingObject>> ringPool_;
    std::vector<std::unique_ptr<CylinderObject>> cylinderPool_;
    size_t discCursor_ = 0;
    size_t ringCursor_ = 0;
    size_t cylinderCursor_ = 0;

    // プレビュー用の緩やかな演出タイマー
    float animRotationRad_ = 0.0f;
    float animBobPhase_ = 0.0f;
};

#endif // _USEIMGUI
