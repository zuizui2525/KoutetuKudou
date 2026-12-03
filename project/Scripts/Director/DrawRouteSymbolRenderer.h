#pragma once
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <vector>

class Circle2DObject;
class Ring2DObject;
class Line2DObject;
class EnemySpawnPointScript;
class RestraintTrapScript;

/// <summary>
/// DrawRoute HUD のミニマップ・凡例・3D上空IFFタグで共通使用するギミックアイコン種別
/// </summary>
enum class DrawRouteGimmickKind {
    Normal = 0,
    Fast,
    Shooter,
    Bomber,
    Heavy,
    Boss,
    Trap,
    Start,
    Goal,
    Building
};

/// <summary>
/// ギミック種別ごとのアクセント色および中心シンボルマーク色パレット
/// </summary>
struct DrawRouteIconPalette {
    Vector4 accent;
    Vector4 mark;
};

/// <summary>
/// DrawRoute HUD 共通の 2D プリミティブ動的プール管理・ギミックシンボル描画・ルート発動判定ユーティリティ
/// ミニマップ・凡例・3D上空IFFタグで 100% 同一のアイコン形状と配色を保証します。
/// </summary>
class DrawRouteSymbolRenderer {
public:
    DrawRouteSymbolRenderer();
    ~DrawRouteSymbolRenderer();

    /// <summary>保持している 2D プリミティブプールをすべて解放します。</summary>
    void ReleaseResources();

    /// <summary>毎フレームの描画開始時にプールカーソルを先頭へリセットします。</summary>
    void BeginFrame();

    /// <summary>プールから円オブジェクトを 1 つ取得します（不足時は自動確保）。</summary>
    Circle2DObject* AcquireCircle();

    /// <summary>プールからリングオブジェクトを 1 つ取得します（不足時は自動確保）。</summary>
    Ring2DObject* AcquireRing();

    /// <summary>プールから線分オブジェクトを 1 つ取得します（不足時は自動確保）。</summary>
    Line2DObject* AcquireLine();

    /// <summary>プール済み線分を用いて 2 点間にラインを描画します。</summary>
    void DrawLine(const Vector2& a, const Vector2& b, float thickness, const Vector4& color);

    /// <summary>プール済み円を用いて中心座標にドットを描画します。</summary>
    void DrawDot(const Vector2& center, float radius, const Vector4& color);

    /// <summary>プール済み線分 4 本で中心座標にひし形マークを描画します。</summary>
    void DrawDiamond(const Vector2& center, float halfSize, float thickness, const Vector4& color);

    /// <summary>プール済み線分 4 本で矩形の 4 辺枠線を描画します（上辺のみ別色指定可）。</summary>
    void DrawRectBorder(
        float minX, float minY, float maxX, float maxY,
        float thickness, const Vector4& baseColor, const Vector4& topColor);

    /// <summary>
    /// ギミック種別に応じた塗りつぶし円・リング・ハイライト枠・幾何学シンボルを一括描画します。
    /// </summary>
    void DrawGimmickSymbol(
        DrawRouteGimmickKind kind, const Vector2& center, float circleRadius, float markRadius,
        float lineThickness, float dotRadius, bool goalConnected,
        float alphaScale, bool isRouteTriggered, bool isHovered, float pulseAnimTimer);

    /// <summary>敵スポーン地点のプレハブ名・ボス設定から共通アイコン種別を判定します。</summary>
    static DrawRouteGimmickKind ClassifySpawnIconKind(const EnemySpawnPointScript* sp);

    /// <summary>ギミック種別に対応する共通カラーパレットを取得します。</summary>
    static DrawRouteIconPalette GetPalette(DrawRouteGimmickKind kind, bool goalConnected = false);

    /// <summary>描画ルートが敵スポーン地点を発動させるか判定します（EnemySpawnPointScript と完全一致）。</summary>
    static bool DoesRouteTriggerSpawn(const EnemySpawnPointScript* sp, const std::vector<Vector3>& routePts);

    /// <summary>描画ルートが拘束トラップを発動させるか判定します（RestraintTrapScript と完全一致）。</summary>
    static bool DoesRouteTriggerTrap(const RestraintTrapScript* trap, const std::vector<Vector3>& routePts);

private:
    std::vector<std::unique_ptr<Circle2DObject>> circlePool_;
    std::vector<std::unique_ptr<Ring2DObject>> ringPool_;
    std::vector<std::unique_ptr<Line2DObject>> linePool_;
    size_t circleCursor_ = 0;
    size_t ringCursor_ = 0;
    size_t lineCursor_ = 0;
};
