#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>
#include <vector>

class RouteManagerScript;
class DrawRouteCameraScript;
class EnemySpawnManagerScript;
class EnemySpawnPointScript;
class RestraintTrapScript;
class SpriteObject;
class Circle2DObject;
class Ring2DObject;
class Line2DObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// ルート手書きフェーズ（DrawRoute）の2Dミニマップ・ギミック凡例・ホバー詳細カード・
/// 脅威サマリー・カメラ切替ボタン＆操作ヒント・上部案内ガイダンス・GO/RESETボタンの描画および入力処理を担当
/// </summary>
class DrawRouteHudScript : public ScriptComponent {
public:
    DrawRouteHudScript();
    ~DrawRouteHudScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// シーン上でアクティブな DrawRouteHudScript のインスタンスを取得します。
    /// </summary>
    static DrawRouteHudScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// 2Dミニマップ上で現在マウスホバー中の敵スポーン地点を取得します（3D連動ハイライト用）。
    /// </summary>
    EnemySpawnPointScript* GetHoveredSpawnPoint() const { return hoveredSpawnPoint_; }

    /// <summary>
    /// 2Dミニマップ上で現在マウスホバー中の拘束トラップを取得します（3D連動ハイライト用）。
    /// </summary>
    RestraintTrapScript* GetHoveredTrap() const { return hoveredTrap_; }

    /// <summary>
    /// DrawRouteフェーズ中の入力（2Dミニマップ手書き、カメラ切替、RESET、GO発進）を処理します。
    /// </summary>
    /// <param name="routeMgr">ルート管理スクリプト</param>
    /// <param name="drawRouteCam">DrawRouteカメラスクリプト</param>
    /// <returns>GOボタンまたはSPACEキーでカウントダウン開始要求が発生した場合 true</returns>
    bool UpdateInput(RouteManagerScript* routeMgr, DrawRouteCameraScript* drawRouteCam);

private:
    enum class GimmickIconKind {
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

    struct MapPanelLayout {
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

    struct ProjectedOverheadTag {
        GimmickIconKind kind = GimmickIconKind::Normal;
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

    void ResolveDependencies();
    void Ensure2DObjects();
    MapPanelLayout ComputeMapPanelLayout() const;
    void ComputeMapFocusBoundsX(int currentArea, float startZ, float goalZ, float innerW, float innerH, float& outMinX, float& outMaxX) const;
    static GimmickIconKind ClassifySpawnIconKind(const EnemySpawnPointScript* sp);
    std::vector<int> CollectActiveLegendSlots(int currentArea) const;
    float ComputeRightPanelWidth(const std::vector<int>& activeSlots) const;
    float ComputeLegendPanelHeight(size_t rowCount) const;
    float ComputeFreeCamHintHeight() const;
    void CollectProjectedOverheadTags(int currentArea, const std::vector<Vector3>& activeRoutePoints,
                                      bool hasActiveRoute, std::vector<ProjectedOverheadTag>& outTags) const;
    void UpdateHoverTarget(int currentArea, const MapPanelLayout& layout,
                           float targetMouseX, float targetMouseY, bool isMouseInsideView, bool isOverAnyUI);

    // 共通2Dプール描画ヘルパー（ミニマップ＆凡例＆3D上空IFFタグで100%同一アイコンを保証）
    Circle2DObject* AcquireIconCircle();
    Ring2DObject* AcquireIconRing();
    Line2DObject* AcquireIconLine();
    SpriteObject* AcquireOverheadTagBg();
    TextObject2D* AcquireOverheadTagTextObj();
    void DrawPooledLine(const Vector2& a, const Vector2& b, float thickness, const Vector4& color);
    void DrawPooledDot(const Vector2& center, float radius, const Vector4& color);
    void DrawPooledDiamond(const Vector2& center, float halfSize, float thickness, const Vector4& color);
    void DrawGimmickSymbol(GimmickIconKind kind, const Vector2& center, float circleRadius, float markRadius,
                           float lineThickness, float dotRadius, bool goalConnected,
                           float alphaScale, bool isRouteTriggered, bool isHovered);

    void Render3DOverheadTagsDirectX(int currentArea);
    void Render2DMapDirectX(int currentArea, int maxAreas);
    void RenderHoverDetailCardDirectX(const MapPanelLayout& layout, const Vector2& anchorMapPos,
                                      bool hasActiveRoute, bool isTargetTriggered);
    void RenderMapLegendDirectX(int currentArea, float mapPanelMaxY, float targetMouseX, float targetMouseY);
    void RenderGoSignDirectX(bool hasReachedGoal);
    void RenderGuidanceDirectX();

private:
    // 2D マップパネルのレイアウト定数 (マジックナンバー排除)
    static constexpr float kMapPanelWidth = 324.0f;           // マップ幅 (px)
    static constexpr float kMapPanelHeight = 560.0f;          // マップ高さ (px)
    static constexpr float kMapPanelMarginLeft = 28.0f;       // 左マージン (px)
    static constexpr float kMapPanelMarginBottom = 28.0f;     // 下マージン (px)
    static constexpr float kMapInnerPadding = 14.0f;          // パネル内側余白 (px)
    static constexpr float kHeaderHeight = 34.0f;             // パネルヘッダー高さ (px)
    static constexpr float kThreatSummaryHeight = 28.0f;      // 脅威サマリーバー高さ (px)
    static constexpr float kThreatSummaryGap = 8.0f;          // マップ内枠とサマリーの間隔 (px)
    static constexpr float kMapBoundaryX = 50.0f;             // ルート境界半幅 (m)
    static constexpr float kDefaultAreaLength = 120.0f;       // エリア長さフォールバック (m)
    static constexpr float kMapFocusSidePaddingTiles = 1.5f;  // 道路自動フォーカス左右余白 (タイル数)
    static constexpr float kMinMapFocusSpanX = 40.0f;         // 道路自動フォーカス最小X表示幅 (m)
    static constexpr float kMaxMapAspectStretchX = 1.25f;     // Z軸比での最大水平拡大率（円の縦横比保護）
    static constexpr float kRouteLineThickness = 2.5f;        // 描画中ルート線幅 (px)
    static constexpr float kCompletedLineThickness = 3.0f;    // 完成ルート線幅 (px)

    // GOサイン＆下部リセットボタン定数
    static constexpr float kGoButtonWidth = 280.0f;           // GOボタン幅 (px)
    static constexpr float kGoButtonHeight = 54.0f;           // GOボタン高さ (px)
    static constexpr float kGoButtonMarginBottom = 30.0f;     // 画面下マージン (px)
    static constexpr float kResetButtonWidth = 140.0f;        // リセットボタン幅 (px)
    static constexpr float kResetButtonHeight = 32.0f;        // リセットボタン高さ (px)
    static constexpr float kResetBtnSpacing = 8.0f;           // リセットとGOボタンの間隔 (px)

    // ガイダンスパネル定数
    static constexpr float kGuidancePanelWidth = 560.0f;      // ガイダンスパネル幅 (px)
    static constexpr float kGuidancePanelHeight = 44.0f;      // ガイダンスパネル高さ (px)
    static constexpr float kGuidancePanelMarginTop = 28.0f;   // 上マージン (px)

    // ホバー詳細情報カード定数
    static constexpr float kMinHoverHitRadius = 11.0f;        // 小円でもホバーしやすい最小判定半径 (px)
    static constexpr float kHoverCardOffsetX = 14.0f;         // マップ右端からの離隔距離 (px)
    static constexpr float kMinHoverCardWidth = 250.0f;       // ホバーカード最小幅 (px)
    static constexpr float kHoverCardPadX = 14.0f;            // ホバーカード左右余白 (px)
    static constexpr float kHoverCardPadY = 10.0f;            // ホバーカード上下余白 (px)
    static constexpr float kHoverCardLineGap = 5.0f;          // ホバーカード行間 (px)
    static constexpr float kHoverCardAccentBarW = 4.0f;       // 左側アクセントバー幅 (px)
    static constexpr float kHoverCardTitleFontSize = 13.5f;   // カード見出し文字サイズ
    static constexpr float kHoverCardStatFontSize = 12.0f;    // カードステータス文字サイズ
    static constexpr float kHoverCardTipFontSize = 11.5f;     // カード戦術ヒント文字サイズ

    // 3D上空コンパクト IFF 識別タグ定数（DrawRoute専用・ビル上空へ投影）
    static constexpr int kOverheadTagKindCount = 7;           // 通常/俊足/狙撃/爆弾/重装/BOSS/拘束
    static constexpr float kOverheadTagWorldY = 14.5f;        // 通常・トラップ上空タグ高度 (m: ビル12mより上)
    static constexpr float kOverheadTagPriorityWorldY = 17.0f;// 重装・ボス上空タグ高度 (m)
    static constexpr float kOverheadTagHoverLiftY = 1.6f;     // ホバー時の上空リフト量 (m)
    static constexpr float kOverheadTagFontSize = 11.5f;      // タグ文字サイズ
    static constexpr float kOverheadTagIconRadius = 6.2f;     // タグ内ミニアイコン半径 (px)
    static constexpr float kOverheadTagPadX = 7.0f;           // タグ左右余白 (px)
    static constexpr float kOverheadTagPadY = 4.0f;           // タグ上下余白 (px)
    static constexpr float kOverheadTagIconGap = 5.0f;        // タグ内アイコン〜文字間隔 (px)
    static constexpr float kMinOverheadTagWidth = 50.0f;      // タグ最小幅 (px)
    static constexpr float kMinOverheadTagHeight = 20.0f;     // タグ最小高さ (px)

    // 2Dミニマップ＆凡例 共通幾何学アイコン定数
    static constexpr float kMapTrapInnerRingRatio = 0.66f;    // 拘束トラップ内側リング半径比率

    // 画面右下 ギミック一覧（GIMMICK LEGEND）パネル定数（現在エリア動的対応＆文字幅自動計算）
    static constexpr int kLegendSlotNormal = 0;
    static constexpr int kLegendSlotFast = 1;
    static constexpr int kLegendSlotShooter = 2;
    static constexpr int kLegendSlotBomber = 3;
    static constexpr int kLegendSlotHeavy = 4;
    static constexpr int kLegendSlotBoss = 5;
    static constexpr int kLegendSlotTrap = 6;
    static constexpr int kLegendSlotStart = 7;
    static constexpr int kLegendSlotGoal = 8;
    static constexpr int kLegendSlotBuilding = 9;
    static constexpr int kLegendSlotCount = 10;
    static constexpr int kBoxBorderCount = 4;
    static constexpr float kMinLegendPanelWidth = 236.0f;
    static constexpr float kLegendMarginRight = 28.0f;
    static constexpr float kLegendPadding = 14.0f;
    static constexpr float kLegendHeaderHeight = 30.0f;
    static constexpr float kLegendRowHeight = 26.0f;
    static constexpr float kLegendBottomPadding = 10.0f;
    static constexpr float kLegendIconRadius = 8.5f;          // 幾何学マークが潰れない視認半径 (px)
    static constexpr float kLegendHeaderFontSize = 13.0f;
    static constexpr float kLegendLabelFontSize = 12.5f;

    // カメラモード切替ボタン＆自由カメラ操作ヒント定数
    static constexpr float kCamToggleBtnHeight = 34.0f;
    static constexpr float kCamToggleBtnGap = 8.0f;
    static constexpr float kCamToggleFontSize = 13.0f;
    static constexpr float kFreeCamHintPadY = 8.0f;
    static constexpr float kFreeCamHintLineGap = 4.0f;
    static constexpr float kFreeCamHintFontSize = 11.5f;

    // ゴール到達・ホバーパルス演出定数
    static constexpr float kGoalPulseStep = 0.025f;
    static constexpr float kGoalPulseSpeed = 2.5f;
    static constexpr float kGoalPulseSpread = 10.0f;
    static constexpr float kGoalPulseMaxAlpha = 220.0f;

    // 依存スクリプト参照＆状態
    static DrawRouteHudScript* sInstance_;
    RouteManagerScript* routeMgr_ = nullptr;
    DrawRouteCameraScript* drawRouteCam_ = nullptr;
    EnemySpawnManagerScript* spawnMgr_ = nullptr;

    bool is2DInitialized_ = false;
    float pulseAnimTimer_ = 0.0f;
    EnemySpawnPointScript* hoveredSpawnPoint_ = nullptr;
    RestraintTrapScript* hoveredTrap_ = nullptr;

    // 2D マップ＆脅威サマリー用パーツ
    std::unique_ptr<SpriteObject> mapBgSprite_;
    std::unique_ptr<SpriteObject> mapInnerSprite_;
    std::unique_ptr<Line2DObject> mapBorders_[kBoxBorderCount];
    std::unique_ptr<Line2DObject> mapInnerBorders_[kBoxBorderCount];
    std::vector<std::unique_ptr<Line2DObject>> gridLines_;
    std::unique_ptr<Ring2DObject> goalPulseRing_;
    std::vector<std::unique_ptr<Line2DObject>> routeLinePool_;
    std::vector<std::unique_ptr<SpriteObject>> mapBuildingSprites_;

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

    // ミニマップ＆凡例＆3D上空IFFタグ 共通シンボル描画プール（1フレーム内の複数描画を安全分離）
    std::vector<std::unique_ptr<Circle2DObject>> iconCirclePool_;
    std::vector<std::unique_ptr<Ring2DObject>> iconRingPool_;
    std::vector<std::unique_ptr<Line2DObject>> iconLinePool_;
    size_t iconCircleCursor_ = 0;
    size_t iconRingCursor_ = 0;
    size_t iconLineCursor_ = 0;

    // 3D上空コンパクト IFF 識別タグ用パーツ（7種テキスト事前生成＋描画オブジェクト動的プール）
    std::unique_ptr<TextTextureGenerator> overheadTagTextGens_[kOverheadTagKindCount];
    float overheadTagTextWidths_[kOverheadTagKindCount]{};
    float overheadTagTextHeights_[kOverheadTagKindCount]{};
    std::vector<std::unique_ptr<SpriteObject>> overheadTagBgPool_;
    std::vector<std::unique_ptr<TextObject2D>> overheadTagTextObjPool_;
    size_t overheadTagBgCursor_ = 0;
    size_t overheadTagTextObjCursor_ = 0;

    // GOサイン＆下部リセットボタン用パーツ
    std::unique_ptr<SpriteObject> goBtnSprite_;
    std::unique_ptr<TextObject2D> goBtnTextObj_;
    std::unique_ptr<TextTextureGenerator> goBtnTextGen_;
    std::unique_ptr<SpriteObject> resetBtnSprite_;
    std::unique_ptr<TextObject2D> resetBtnTextObj_;
    std::unique_ptr<TextTextureGenerator> resetBtnTextGen_;

    // マップタイトルテキスト（変化時のみ再生成）
    std::unique_ptr<TextObject2D> mapTitleTextObj_;
    std::unique_ptr<TextTextureGenerator> mapTitleTextGen_;
    std::string lastMapTitleText_;

    // ガイダンスパネル用パーツ
    std::unique_ptr<SpriteObject> guidanceBgSprite_;
    std::unique_ptr<Line2DObject> guidanceBorders_[kBoxBorderCount];
    std::unique_ptr<TextObject2D> guidanceTextObj_;
    std::unique_ptr<TextTextureGenerator> guidanceTextGen_;
    std::string lastGuidanceText_;

    // ギミック凡例パネル用パーツ（現在エリア登場種別の動的表示＆実測幅フィット）
    std::unique_ptr<SpriteObject> legendBgSprite_;
    std::unique_ptr<Line2DObject> legendBorders_[kBoxBorderCount];
    std::unique_ptr<TextObject2D> legendHeaderTextObj_;
    std::unique_ptr<TextTextureGenerator> legendHeaderTextGen_;
    float legendHeaderWidth_ = 0.0f;
    std::unique_ptr<SpriteObject> legendBuildingIconSprite_;
    std::unique_ptr<TextObject2D> legendItemTextObjs_[kLegendSlotCount];
    std::unique_ptr<TextTextureGenerator> legendItemTextGens_[kLegendSlotCount];
    float legendItemTextWidths_[kLegendSlotCount]{};
    float legendItemTextHeights_[kLegendSlotCount]{};

    // カメラモード切替ボタン＆自由カメラ操作ヒント用パーツ
    std::unique_ptr<SpriteObject> camToggleBtnSprite_;
    std::unique_ptr<Line2DObject> camToggleBtnBorders_[kBoxBorderCount];
    std::unique_ptr<TextObject2D> camToggleTextObj_;
    std::unique_ptr<TextTextureGenerator> camToggleTextAutoGen_;
    std::unique_ptr<TextTextureGenerator> camToggleTextFreeGen_;
    float camToggleAutoW_ = 0.0f;
    float camToggleAutoH_ = 0.0f;
    float camToggleFreeW_ = 0.0f;
    float camToggleFreeH_ = 0.0f;
    std::unique_ptr<SpriteObject> freeCamHintBgSprite_;
    std::unique_ptr<Line2DObject> freeCamHintBorders_[kBoxBorderCount];
    std::unique_ptr<TextObject2D> freeCamHintLine1Obj_;
    std::unique_ptr<TextTextureGenerator> freeCamHintLine1Gen_;
    std::unique_ptr<TextObject2D> freeCamHintLine2Obj_;
    std::unique_ptr<TextTextureGenerator> freeCamHintLine2Gen_;
    float freeCamHintLine1W_ = 0.0f;
    float freeCamHintLine1H_ = 0.0f;
    float freeCamHintLine2W_ = 0.0f;
    float freeCamHintLine2H_ = 0.0f;
    float cachedRightPanelWidth_ = kMinLegendPanelWidth;
    float cachedLegendPanelHeight_ = 168.0f;
};
