#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Scripts/Director/DrawRouteSymbolRenderer.h"
#include "Scripts/Director/DrawRouteMinimapView.h"
#include "Scripts/Director/DrawRouteOverheadTagRenderer.h"
#include <memory>
#include <string>
#include <vector>

class RouteManagerScript;
class DrawRouteCameraScript;
class EnemySpawnManagerScript;
class EnemySpawnPointScript;
class RestraintTrapScript;
class SpriteObject;
class Line2DObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// ルート手書きフェーズ（DrawRoute）の HUD 全体および入力処理を統括するディレクタースクリプト。
/// 共通シンボル描画は DrawRouteSymbolRenderer、2Dミニマップ＆脅威サマリー＆ホバー詳細カードは
/// DrawRouteMinimapView、3D上空IFFタグは DrawRouteOverheadTagRenderer へ委譲し、
/// 本クラスは入力統括・凡例＆カメラ切替UI・上部ガイダンス・GO/RESETボタン描画に専念します。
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
    /// 2Dミニマップまたは3D上空タグ上で現在マウスホバー中の敵スポーン地点を取得します（3D連動ハイライト用）。
    /// </summary>
    EnemySpawnPointScript* GetHoveredSpawnPoint() const { return hoveredSpawnPoint_; }

    /// <summary>
    /// 2Dミニマップまたは3D上空タグ上で現在マウスホバー中の拘束トラップを取得します（3D連動ハイライト用）。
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
    void ResolveDependencies();
    void Ensure2DObjects();
    void InvalidateFrameCaches();

    const std::vector<int>& GetActiveLegendSlots(int currentArea);
    float ComputeRightPanelWidth(const std::vector<int>& activeSlots) const;
    float ComputeLegendPanelHeight(size_t rowCount) const;
    float ComputeFreeCamHintHeight() const;

    void UpdateHoverTarget(
        int currentArea, const DrawRouteMapPanelLayout& layout,
        float targetMouseX, float targetMouseY, bool isMouseInsideView, bool isOverAnyUI);

    void RenderMapLegendDirectX(int currentArea, float mapPanelMaxY, float targetMouseX, float targetMouseY);
    void RenderGoSignDirectX(bool hasReachedGoal);
    void RenderGuidanceDirectX();

private:
    // GOサイン＆下部リセットボタン定数
    static constexpr float kGoButtonWidth = 280.0f;
    static constexpr float kGoButtonHeight = 54.0f;
    static constexpr float kGoButtonMarginBottom = 30.0f;
    static constexpr float kResetButtonWidth = 140.0f;
    static constexpr float kResetButtonHeight = 32.0f;
    static constexpr float kResetBtnSpacing = 8.0f;

    // ガイダンスパネル定数
    static constexpr float kGuidancePanelWidth = 560.0f;
    static constexpr float kGuidancePanelHeight = 44.0f;
    static constexpr float kGuidancePanelMarginTop = 28.0f;

    // 画面右下 ギミック一覧（GIMMICK LEGEND）パネル定数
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
    static constexpr float kLegendIconRadius = 8.5f;
    static constexpr float kLegendHeaderFontSize = 13.0f;
    static constexpr float kLegendLabelFontSize = 12.5f;

    // カメラモード切替ボタン＆自由カメラ操作ヒント定数
    static constexpr float kCamToggleBtnHeight = 34.0f;
    static constexpr float kCamToggleBtnGap = 8.0f;
    static constexpr float kCamToggleFontSize = 13.0f;
    static constexpr float kFreeCamHintPadY = 8.0f;
    static constexpr float kFreeCamHintLineGap = 4.0f;
    static constexpr float kFreeCamHintFontSize = 11.5f;

    // パルス演出進行定数
    static constexpr float kGoalPulseStep = 0.025f;

    // 依存スクリプト参照＆状態
    static DrawRouteHudScript* sInstance_;
    RouteManagerScript* routeMgr_ = nullptr;
    DrawRouteCameraScript* drawRouteCam_ = nullptr;
    EnemySpawnManagerScript* spawnMgr_ = nullptr;

    bool is2DInitialized_ = false;
    float pulseAnimTimer_ = 0.0f;
    EnemySpawnPointScript* hoveredSpawnPoint_ = nullptr;
    RestraintTrapScript* hoveredTrap_ = nullptr;

    // 責務分割モジュール
    DrawRouteSymbolRenderer symbolRenderer_;
    DrawRouteMinimapView minimapView_;
    DrawRouteOverheadTagRenderer overheadTagRenderer_;

    // 1 フレーム内でのアクティブ凡例スロットキャッシュ
    bool hasLegendCache_ = false;
    int cachedLegendArea_ = -1;
    std::vector<int> cachedLegendSlots_;

    // GOサイン＆下部リセットボタン用パーツ
    std::unique_ptr<SpriteObject> goBtnSprite_;
    std::unique_ptr<TextObject2D> goBtnTextObj_;
    std::unique_ptr<TextTextureGenerator> goBtnTextGen_;
    std::unique_ptr<SpriteObject> resetBtnSprite_;
    std::unique_ptr<TextObject2D> resetBtnTextObj_;
    std::unique_ptr<TextTextureGenerator> resetBtnTextGen_;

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
