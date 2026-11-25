#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>
#include <vector>

class RouteManagerScript;
class DrawRouteCameraScript;
class EnemySpawnManagerScript;
class SpriteObject;
class Circle2DObject;
class Ring2DObject;
class Line2DObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// ルート手書きフェーズ（DrawRoute）の2Dミニマップ・ギミック凡例・カメラ切替ボタン＆操作ヒント・
/// 上部案内ガイダンス・GO/RESETボタンの描画およびマウス/キーボード入力処理を担当するスクリプトコンポーネント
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
    /// DrawRouteフェーズ中の入力（2Dミニマップ手書き、カメラ切替、RESET、GO発進）を処理します。
    /// </summary>
    /// <param name="routeMgr">ルート管理スクリプト</param>
    /// <param name="drawRouteCam">DrawRouteカメラスクリプト</param>
    /// <returns>GOボタンまたはSPACEキーでカウントダウン開始要求が発生した場合 true</returns>
    bool UpdateInput(RouteManagerScript* routeMgr, DrawRouteCameraScript* drawRouteCam);

private:
    void ResolveDependencies();
    void Ensure2DObjects();

    void Render2DMapDirectX(int currentArea, int maxAreas);
    void RenderMapLegendDirectX(float mapPanelMaxY, float targetMouseX, float targetMouseY);
    void RenderGoSignDirectX();
    void RenderGuidanceDirectX();

private:
    // 2D マップパネルのレイアウト定数 (マジックナンバー排除)
    static constexpr float kMapPanelWidth = 300.0f;           // マップ幅 (px)
    static constexpr float kMapPanelHeight = 540.0f;          // マップ高さ (px)
    static constexpr float kMapPanelMarginLeft = 32.0f;       // 左マージン (px)
    static constexpr float kMapPanelMarginBottom = 32.0f;     // 下マージン (px)
    static constexpr float kMapInnerPadding = 16.0f;          // パネル内側余白 (px)
    static constexpr float kHeaderHeight = 36.0f;             // パネルヘッダー高さ (px)
    static constexpr float kCircleDrawRadius = 10.0f;         // スタート・ゴールの2D表示半径 (px)
    static constexpr float kMapBoundaryX = 50.0f;             // ルート境界半幅 (m)
    static constexpr float kDefaultAreaLength = 120.0f;       // エリア長さフォールバック (m)
    static constexpr float kRouteLineThickness = 2.5f;        // 描画中ルート線幅 (px)
    static constexpr float kCompletedLineThickness = 3.0f;    // 完成ルート線幅 (px)

    // 2D マップ内ミニリセットボタン定数
    static constexpr float kMapResetBtnWidth = 64.0f;         // ミニリセットボタン幅 (px)
    static constexpr float kMapResetBtnHeight = 24.0f;        // ミニリセットボタン高さ (px)
    static constexpr float kMapResetBtnMarginRight = 14.0f;   // 右マージン (px)
    static constexpr float kMapResetBtnMarginTop = 10.0f;     // 上マージン (px)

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

    // 2Dミニマップ円内幾何学アイコン定数
    static constexpr float kMapEnemyCoreDotRadius = 2.8f;     // 通常敵エリア中心ドット半径 (px)
    static constexpr float kMapBossDiamondHalfSize = 5.5f;    // ボスエリア中心ひし形(◆)半サイズ (px)
    static constexpr float kMapTrapInnerRingRatio = 0.62f;    // 拘束トラップ内側リング半径比率

    // 画面右下 ギミック一覧（GIMMICK LEGEND）パネル定数
    static constexpr int kLegendItemCount = 5;
    static constexpr int kLegendCircleCount = 4;
    static constexpr int kLegendRingCount = 2;
    static constexpr int kBoxBorderCount = 4;
    static constexpr float kLegendPanelWidth = 210.0f;
    static constexpr float kLegendPanelHeight = 168.0f;
    static constexpr float kLegendMarginRight = 32.0f;
    static constexpr float kLegendPadding = 12.0f;
    static constexpr float kLegendHeaderHeight = 28.0f;
    static constexpr float kLegendRowHeight = 25.0f;
    static constexpr float kLegendIconRadius = 6.5f;
    static constexpr float kLegendHeaderFontSize = 13.0f;
    static constexpr float kLegendLabelFontSize = 13.0f;

    // カメラモード切替ボタン＆自由カメラ操作ヒント定数
    static constexpr float kCamToggleBtnHeight = 34.0f;
    static constexpr float kCamToggleBtnGap = 8.0f;
    static constexpr float kCamToggleFontSize = 13.0f;
    static constexpr float kFreeCamHintHeight = 42.0f;
    static constexpr float kFreeCamHintFontSize = 11.0f;

    // ゴール到達パルス演出定数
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

    // 2D マップ用パーツ
    std::unique_ptr<SpriteObject> mapBgSprite_;
    std::unique_ptr<SpriteObject> mapInnerSprite_;
    std::unique_ptr<Line2DObject> mapBorders_[kBoxBorderCount];
    std::unique_ptr<Line2DObject> mapInnerBorders_[kBoxBorderCount];
    std::vector<std::unique_ptr<Line2DObject>> gridLines_;
    std::unique_ptr<Circle2DObject> startCircle_;
    std::unique_ptr<Circle2DObject> goalCircle_;
    std::unique_ptr<Ring2DObject> goalPulseRing_;
    std::vector<std::unique_ptr<Line2DObject>> routeLinePool_;
    std::vector<std::unique_ptr<Circle2DObject>> mapEnemyCircles_;
    std::vector<std::unique_ptr<Ring2DObject>> mapEnemyRings_;
    std::vector<std::unique_ptr<Circle2DObject>> mapEnemyCoreDots_;
    std::vector<std::unique_ptr<Line2DObject>> mapBossDiamondLines_;
    std::vector<std::unique_ptr<Circle2DObject>> mapTrapCircles_;
    std::vector<std::unique_ptr<Ring2DObject>> mapTrapRings_;
    std::vector<std::unique_ptr<Ring2DObject>> mapTrapInnerRings_;
    std::vector<std::unique_ptr<SpriteObject>> mapBuildingSprites_;

    // ミニリセットボタン用パーツ
    std::unique_ptr<SpriteObject> mapResetBtnSprite_;
    std::unique_ptr<TextObject2D> mapResetBtnTextObj_;
    std::unique_ptr<TextTextureGenerator> mapResetBtnTextGen_;

    // GOサイン＆下部リセットボタン用パーツ
    std::unique_ptr<SpriteObject> goBtnSprite_;
    std::unique_ptr<TextObject2D> goBtnTextObj_;
    std::unique_ptr<TextTextureGenerator> goBtnTextGen_;
    std::unique_ptr<SpriteObject> resetBtnSprite_;
    std::unique_ptr<TextObject2D> resetBtnTextObj_;
    std::unique_ptr<TextTextureGenerator> resetBtnTextGen_;

    // マップタイトルテキスト
    std::unique_ptr<TextObject2D> mapTitleTextObj_;
    std::unique_ptr<TextTextureGenerator> mapTitleTextGen_;

    // ガイダンスパネル用パーツ
    std::unique_ptr<SpriteObject> guidanceBgSprite_;
    std::unique_ptr<Line2DObject> guidanceBorders_[kBoxBorderCount];
    std::unique_ptr<TextObject2D> guidanceTextObj_;
    std::unique_ptr<TextTextureGenerator> guidanceTextGen_;
    std::string lastGuidanceText_;

    // ギミック凡例パネル用パーツ
    std::unique_ptr<SpriteObject> legendBgSprite_;
    std::unique_ptr<Line2DObject> legendBorders_[kBoxBorderCount];
    std::unique_ptr<TextObject2D> legendHeaderTextObj_;
    std::unique_ptr<TextTextureGenerator> legendHeaderTextGen_;
    std::unique_ptr<Circle2DObject> legendIconCircles_[kLegendCircleCount];
    std::unique_ptr<Circle2DObject> legendEnemyCoreDot_;
    std::unique_ptr<Ring2DObject> legendIconRings_[kLegendRingCount];
    std::unique_ptr<Ring2DObject> legendTrapInnerRing_;
    std::unique_ptr<SpriteObject> legendBuildingIconSprite_;
    std::unique_ptr<TextObject2D> legendItemTextObjs_[kLegendItemCount];
    std::unique_ptr<TextTextureGenerator> legendItemTextGens_[kLegendItemCount];
    float legendItemTextHeights_[kLegendItemCount]{};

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
};
