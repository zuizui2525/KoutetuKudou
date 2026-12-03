#pragma once
#include "Scripts/Director/DrawRouteSymbolRenderer.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <vector>

class SpriteObject;
class TextObject2D;
class TextTextureGenerator;
class RouteManagerScript;
class EnemySpawnManagerScript;
class EnemySpawnPointScript;
class RestraintTrapScript;

/// <summary>
/// 3D ワールド空間の上空から 2D クライアント座標へ投影されたコンパクト IFF タグ情報
/// </summary>
struct DrawRouteProjectedOverheadTag {
    DrawRouteGimmickKind kind = DrawRouteGimmickKind::Normal;
    EnemySpawnPointScript* spawnPoint = nullptr;
    RestraintTrapScript* trap = nullptr;
    Vector2 groundScreenPos{};
    Vector2 tagCenter{};
    float tagW = 0.0f;
    float tagH = 0.0f;
    float clipW = 0.0f;
    bool hasValidGroundScreen = false;
    bool isTriggered = false;
    bool isHovered = false;
};

/// <summary>
/// DrawRoute 専用 3D 上空コンパクト IFF 識別タグの投影・1フレームキャッシュ・深度ソート・
/// 双方向ホバーヒット判定・DirectX 2D 描画を担当する専用モジュール
/// </summary>
class DrawRouteOverheadTagRenderer {
public:
    static constexpr int kKindCount = 7; // 通常/俊足/狙撃/爆弾/重装/BOSS/拘束

    DrawRouteOverheadTagRenderer();
    ~DrawRouteOverheadTagRenderer();

    /// <summary>7 種 IFF ラベルテクスチャを事前生成します（初回 1 回限り）。</summary>
    void Initialize();

    /// <summary>保持している 2D プールおよびテキストテクスチャを解放します。</summary>
    void ReleaseResources();

    /// <summary>毎フレームの描画開始時にプールカーソルを先頭へリセットします。</summary>
    void BeginFrame();

    /// <summary>同一フレームの投影タグキャッシュを無効化します。</summary>
    void InvalidateFrameCache();

    /// <summary>
    /// 3D 上空 IFF タグを投影・深度ソートし、マウス座標と最前面タグのヒット判定を行います。
    /// 投影結果はフレームキャッシュへ保存され、同フレームの描画で再利用されます。
    /// </summary>
    bool HitTest(
        int currentArea,
        EnemySpawnManagerScript* spawnMgr,
        const RouteManagerScript* routeMgr,
        EnemySpawnPointScript* currentHoveredSpawn,
        RestraintTrapScript* currentHoveredTrap,
        float pulseAnimTimer,
        float targetMouseX,
        float targetMouseY,
        EnemySpawnPointScript*& outSpawn,
        RestraintTrapScript*& outTrap);

    /// <summary>
    /// 現在エリアの全 3D 上空 IFF 識別タグを DirectX 2D で描画します（キャッシュ有効時は再投影を省略）。
    /// </summary>
    void Render(
        DrawRouteSymbolRenderer& symbolRenderer,
        int currentArea,
        EnemySpawnManagerScript* spawnMgr,
        const RouteManagerScript* routeMgr,
        EnemySpawnPointScript* hoveredSpawn,
        RestraintTrapScript* hoveredTrap,
        float pulseAnimTimer);

private:
    SpriteObject* AcquireTagBg();
    TextObject2D* AcquireTagTextObj();

    void CollectProjectedTags(
        int currentArea,
        EnemySpawnManagerScript* spawnMgr,
        const std::vector<Vector3>& activeRoutePoints,
        bool hasActiveRoute,
        EnemySpawnPointScript* hoveredSpawn,
        RestraintTrapScript* hoveredTrap,
        float pulseAnimTimer,
        std::vector<DrawRouteProjectedOverheadTag>& outTags) const;

private:
    bool isInitialized_ = false;
    std::unique_ptr<TextTextureGenerator> textGens_[kKindCount];
    float textWidths_[kKindCount]{};
    float textHeights_[kKindCount]{};
    std::vector<std::unique_ptr<SpriteObject>> bgPool_;
    std::vector<std::unique_ptr<TextObject2D>> textObjPool_;
    size_t bgCursor_ = 0;
    size_t textObjCursor_ = 0;

    // 同一フレーム内の HitTest と Render 間で投影結果を共有するキャッシュ
    bool hasCachedTags_ = false;
    int cachedArea_ = -1;
    bool cachedHasActiveRoute_ = false;
    EnemySpawnPointScript* cachedHoveredSpawn_ = nullptr;
    RestraintTrapScript* cachedHoveredTrap_ = nullptr;
    std::vector<DrawRouteProjectedOverheadTag> cachedTags_;
};
