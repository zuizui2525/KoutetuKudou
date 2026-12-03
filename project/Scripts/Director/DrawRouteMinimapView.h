#pragma once
#include "Scripts/Director/DrawRouteSymbolRenderer.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>
#include <vector>

class SpriteObject;
class Ring2DObject;
class Line2DObject;
class TextObject2D;
class TextTextureGenerator;
class RouteManagerScript;
class EnemySpawnManagerScript;
class EnemySpawnPointScript;
class RestraintTrapScript;

/// <summary>
/// 2D タクティカルミニマップパネルの画面レイアウト座標一式（入力・描画で単一参照）
/// </summary>
struct DrawRouteMapPanelLayout {
    float panelMinX = 0.0f;
    float panelMinY = 0.0f;
    float panelMaxX = 0.0f;
    float panelMaxY = 0.0f;
    float innerMinX = 0.0f;
    float innerMinY = 0.0f;
    float innerMaxX = 0.0f;
    float innerMaxY = 0.0f;
    float innerW = 0.0f;
    float innerH = 0.0f;
    float summaryMinY = 0.0f;
    float summaryMaxY = 0.0f;
};

/// <summary>
/// DrawRoute フェーズの 2D タクティカルミニマップ描画・道路自動フォーカス 1 フレームキャッシュ・
/// 座標変換・ホバー判定・脅威サマリーバー・ホバー詳細情報カードを担当する専用モジュール
/// </summary>
class DrawRouteMinimapView {
public:
    static constexpr int kBoxBorderCount = 4;

    DrawRouteMinimapView();
    ~DrawRouteMinimapView();

    /// <summary>ミニマップ・脅威サマリー・ホバー詳細カード用の 2D オブジェクトを初期化します。</summary>
    void Initialize();

    /// <summary>保持しているすべての 2D 描画オブジェクトとテキストテクスチャを解放します。</summary>
    void ReleaseResources();

    /// <summary>文字列キャッシュおよびフレームキャッシュを初期化します（Awake 時用）。</summary>
    void ResetState();

    /// <summary>同一フレーム内の道路自動フォーカス X 範囲キャッシュを無効化します。</summary>
    void InvalidateFrameCache();

    /// <summary>ミニマップパネルの標準画面レイアウト座標を計算します。</summary>
    DrawRouteMapPanelLayout ComputeLayout() const;

    /// <summary>
    /// 道路自動フォーカス X 範囲を取得します（同一フレーム内で初回のみ算出しキャッシュを再利用）。
    /// </summary>
    void GetFocusBoundsX(
        int currentArea, float startZ, float goalZ, const DrawRouteMapPanelLayout& layout,
        EnemySpawnManagerScript* spawnMgr, float& outMinX, float& outMaxX);

    /// <summary>
    /// 2D ミニマップ内側のスクリーン座標をワールド座標 (X, 0, Z) へ逆変換します。
    /// </summary>
    Vector3 ScreenToWorld(
        const DrawRouteMapPanelLayout& layout, float screenX, float screenY,
        int currentArea, float startZ, float goalZ, EnemySpawnManagerScript* spawnMgr);

    /// <summary>
    /// 2D ミニマップ内側でのマウスホバー対象（敵スポーン地点または拘束トラップ）を判定します。
    /// </summary>
    void HitTestMap(
        int currentArea, const DrawRouteMapPanelLayout& layout,
        float targetMouseX, float targetMouseY,
        const RouteManagerScript* routeMgr, EnemySpawnManagerScript* spawnMgr,
        EnemySpawnPointScript*& outSpawn, RestraintTrapScript*& outTrap);

    /// <summary>
    /// 2D ミニマップ・建物・ギミック・ルート線・脅威サマリー・ホバー詳細カードを一括描画します。
    /// </summary>
    void Render(
        DrawRouteSymbolRenderer& symbolRenderer,
        int currentArea, int maxAreas,
        const RouteManagerScript* routeMgr,
        EnemySpawnManagerScript* spawnMgr,
        EnemySpawnPointScript*& hoveredSpawnPoint,
        RestraintTrapScript*& hoveredTrap,
        float pulseAnimTimer);

private:
    struct ThreatCounts {
        int enemyTotal = 0;
        int heavyCount = 0;
        int bomberCount = 0;
        int bossCount = 0;
        int trapCount = 0;
    };

    void ComputeFocusBoundsXInternal(
        int currentArea, float startZ, float goalZ, float innerW, float innerH,
        EnemySpawnManagerScript* spawnMgr, float& outMinX, float& outMaxX) const;

    void RenderPanelAndGrid(
        const DrawRouteMapPanelLayout& layout, int currentArea, int maxAreas,
        bool hasReachedGoal, float centerGridX);

    void RenderBuildings(
        const DrawRouteMapPanelLayout& layout, float startZ, float goalZ,
        float areaLength, float focusMinX, float focusMaxX, float focusSpanX);

    void RenderRouteLines(
        const DrawRouteMapPanelLayout& layout, const std::vector<Vector3>& activeRoutePoints,
        bool hasReachedGoal, float startZ, float areaLength, float focusMinX, float focusSpanX,
        bool& outHasBuildingCollision);

    void RenderThreatSummary(
        const DrawRouteMapPanelLayout& layout, bool hasActiveRoute,
        bool hasBuildingCollision, const ThreatCounts& counts);

    void RenderHoverDetailCard(
        const DrawRouteMapPanelLayout& layout, const Vector2& anchorMapPos,
        const EnemySpawnPointScript* hoveredSpawn, const RestraintTrapScript* hoveredTrap,
        bool hasActiveRoute, bool isTargetTriggered);

private:
    bool isInitialized_ = false;

    // 1 フレーム内での道路自動フォーカス X 範囲キャッシュ
    bool hasFocusCache_ = false;
    int cachedFocusArea_ = -1;
    float cachedFocusStartZ_ = 0.0f;
    float cachedFocusGoalZ_ = 0.0f;
    float cachedFocusMinX_ = -50.0f;
    float cachedFocusMaxX_ = 50.0f;

    // 2D マップ本体パーツ
    std::unique_ptr<SpriteObject> mapBgSprite_;
    std::unique_ptr<SpriteObject> mapInnerSprite_;
    std::unique_ptr<Line2DObject> mapBorders_[kBoxBorderCount];
    std::unique_ptr<Line2DObject> mapInnerBorders_[kBoxBorderCount];
    std::vector<std::unique_ptr<Line2DObject>> gridLines_;
    std::unique_ptr<Ring2DObject> goalPulseRing_;
    std::vector<std::unique_ptr<Line2DObject>> routeLinePool_;
    std::vector<std::unique_ptr<SpriteObject>> mapBuildingSprites_;

    // マップタイトルテキスト（変化時のみ再生成）
    std::unique_ptr<TextObject2D> mapTitleTextObj_;
    std::unique_ptr<TextTextureGenerator> mapTitleTextGen_;
    std::string lastMapTitleText_;

    // 脅威サマリーバー（マップ下部）
    std::unique_ptr<SpriteObject> threatSummaryBgSprite_;
    std::unique_ptr<Line2DObject> threatSummaryBorders_[kBoxBorderCount];
    std::unique_ptr<TextObject2D> threatSummaryTextObj_;
    std::unique_ptr<TextTextureGenerator> threatSummaryTextGen_;
    std::string lastThreatSummaryText_;
    float threatSummaryTextW_ = 0.0f;
    float threatSummaryTextH_ = 0.0f;

    // ホバー詳細情報カード（マップ右側）
    std::unique_ptr<SpriteObject> hoverCardBgSprite_;
    std::unique_ptr<SpriteObject> hoverCardAccentSprite_;
    std::unique_ptr<Line2DObject> hoverCardBorders_[kBoxBorderCount];
    std::unique_ptr<Line2DObject> hoverCardConnectorLine_;
    std::unique_ptr<TextObject2D> hoverCardTitleObj_;
    std::unique_ptr<TextTextureGenerator> hoverCardTitleGen_;
    std::unique_ptr<TextObject2D> hoverCardStatObj_;
    std::unique_ptr<TextTextureGenerator> hoverCardStatGen_;
    std::unique_ptr<TextObject2D> hoverCardTipObj_;
    std::unique_ptr<TextTextureGenerator> hoverCardTipGen_;
    std::string lastHoverCardKey_;
    float hoverCardTitleW_ = 0.0f;
    float hoverCardTitleH_ = 0.0f;
    float hoverCardStatW_ = 0.0f;
    float hoverCardStatH_ = 0.0f;
    float hoverCardTipW_ = 0.0f;
    float hoverCardTipH_ = 0.0f;
};
