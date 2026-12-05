#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>
#include <vector>

class GamePhaseControllerScript;
class RouteManagerScript;
class AreaClearCinematicScript;
class PlayerControllerScript;
class PlayerHealthScript;
class PlayerWeaponScript;
class SpriteObject;
class Line2DObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// 走行戦闘フェーズ（Play）の2D HUD（HPバー、残弾数、エリア進行度、上部コンパス、
/// 拘束警告バナー、霊魂吸収・強化ポップアップ）および全画面オーバーレイ演出
/// （建物スモーク、白フラッシュ、新エリア明転フェードイン）を担当するスクリプト
/// </summary>
class CombatHudScript : public ScriptComponent {
public:
    CombatHudScript();
    ~CombatHudScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// シーン上でアクティブな CombatHudScript のインスタンスを取得します。
    /// </summary>
    static CombatHudScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// 霊魂吸収時・レベルアップ時などの上昇フェードHUDポップアップ通知をトリガーします。
    /// </summary>
    void TriggerHudPopup(const std::string& text, const Vector4& color);

    /// <summary>
    /// 発進時・強化決定時などの全画面白フラッシュ演出をトリガーします。
    /// </summary>
    void TriggerWhiteFlash(float alpha);

    /// <summary>
    /// 全画面白フラッシュを即時クリアします。
    /// </summary>
    void ResetWhiteFlash();

    /// <summary>
    /// ルート手書きフェーズ遷移時にフラッシュ・ポップアップ・警告テキストキャッシュを初期化します。
    /// </summary>
    void ResetForDraw();

    /// <summary>
    /// 走行戦闘フェーズ開始時にHUD点滅タイマーを初期化します。
    /// </summary>
    void ResetForPlay();

    /// <summary>
    /// 画面上部のコンパスHUD（方位バー）が有効であるかを取得します。
    /// </summary>
    bool IsCompassEnabled() const { return isCompassEnabled_; }

    /// <summary>
    /// 画面上部のコンパスHUD（方位バー）の表示有無を設定します。
    /// </summary>
    void SetCompassEnabled(bool enabled) { isCompassEnabled_ = enabled; }

    // 左下ステータスユニット（HP＋直下EXPパネル）で UpgradeHudScript と共有する配置定数
    static constexpr float kHudStatusMarginLeft = 28.0f;
    static constexpr float kHudStatusMarginBottom = 24.0f;
    static constexpr float kHudStatusPanelWidth = 280.0f;
    static constexpr float kHudExpPanelHeight = 52.0f;
    static constexpr float kHudStatusPanelGap = 6.0f;

private:
    /// <summary>
    /// シーンディレクターおよびプレイヤー関連の参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// 戦闘HUD・コンパス・拘束警告・ポップアップ・全画面オーバーレイ用DX12 2Dオブジェクトを初期化します。
    /// </summary>
    void Init2DObjects();

    /// <summary>
    /// 走行戦闘中にHPバー、残弾数、エリア進行度および上部コンパスを描画します。
    /// </summary>
    void RenderPlayHUDDirectX();

    /// <summary>
    /// 画面左下の自機HPパネルおよびHPバーを描画します。
    /// </summary>
    void RenderHpPanelDirectX(float renderHeight);

    /// <summary>
    /// 画面右下の残弾数・リロード状態パネルを描画します。
    /// </summary>
    void RenderAmmoPanelDirectX(float renderWidth, float renderHeight);

    /// <summary>
    /// 画面上部中央のエリア進行度パネルを描画します。
    /// </summary>
    void RenderAreaPanelDirectX(float renderWidth);

    /// <summary>
    /// 画面上部中央の水平スクロール式方位バー（自機進行方向基準のコンパスHUD）を描画します。
    /// </summary>
    void RenderCompassDirectX();

    /// <summary>
    /// 拘束停止円トラップ発動中のカウントダウン警告バナーおよび画面四辺パルスを描画します。
    /// </summary>
    void RenderRestraintWarningDirectX();

    /// <summary>
    /// 霊魂吸収・強化獲得時の上昇フェードHUDポップアップを描画します。
    /// </summary>
    void RenderHudPopupDirectX();

    /// <summary>
    /// 建物突入スモーク・白フラッシュ・新エリア明転黒フェードインの全画面オーバーレイを描画します。
    /// </summary>
    void RenderScreenOverlaysDirectX();

private:
    static constexpr int kBorderCount = 4;

    // 走行戦闘中HUDのレイアウト定数
    static constexpr float kHudHpPanelHeight = 58.0f;
    static constexpr float kHudHpBarPadding = 10.0f;
    static constexpr float kHudHpBarHeight = 12.0f;

    static constexpr float kHudAmmoPanelWidth = 230.0f;
    static constexpr float kHudAmmoPanelHeight = 56.0f;
    static constexpr float kHudAmmoMarginRight = 28.0f;
    static constexpr float kHudAmmoMarginBottom = 24.0f;
    static constexpr float kHudAmmoBarPadding = 10.0f;
    static constexpr float kHudAmmoBarHeight = 10.0f;

    static constexpr float kHudAreaPanelWidth = 248.0f;
    static constexpr float kHudAreaPanelHeight = 36.0f;
    static constexpr float kHudAreaMarginTop = 14.0f;
    static constexpr float kHudAreaBelowCompassGap = 6.0f;
    static constexpr float kHudAreaBarPadding = 10.0f;
    static constexpr float kHudAreaBarHeight = 5.0f;
    static constexpr float kHudAreaBarBottomPad = 5.0f;

    // 画面上部コンパスHUD（方位バー）定数
    static constexpr float kCompassBarWidth = 380.0f;
    static constexpr float kCompassBarHeight = 24.0f;
    static constexpr float kCompassBarY = 14.0f;
    static constexpr float kCompassFovDegrees = 120.0f;
    static constexpr float kCompassTickMajorHeight = 10.0f;
    static constexpr float kCompassTickMinorHeight = 6.0f;
    static constexpr int kCompassTickPoolSize = 20;

    // 拘束警告バナー定数
    static constexpr float kRestraintPanelWidth = 360.0f;
    static constexpr float kRestraintPanelHeight = 76.0f;
    static constexpr float kRestraintPanelTopMargin = 88.0f;
    static constexpr float kRestraintBarHeight = 10.0f;
    static constexpr float kRestraintBarPadding = 16.0f;
    static constexpr float kRestraintEdgeThickness = 5.0f;
    static constexpr float kRestraintTitleFontSize = 16.0f;
    static constexpr float kRestraintTimerFontSize = 22.0f;

    // ポップアップ＆フラッシュ定数
    static constexpr int kHudPopupDurationFrames = 95;
    static constexpr float kHudPopupBaseY = 146.0f;
    static constexpr float kHudPopupRiseDist = 34.0f;
    static constexpr float kFlashFadeSpeed = 2.8f;

    // 依存コンポーネント参照
    GamePhaseControllerScript* phaseCtrl_ = nullptr;
    RouteManagerScript* routeMgr_ = nullptr;
    AreaClearCinematicScript* areaClearCinematic_ = nullptr;
    PlayerControllerScript* playerScript_ = nullptr;
    PlayerHealthScript* playerHealthScript_ = nullptr;
    PlayerWeaponScript* playerWeaponScript_ = nullptr;

    // 状態変数
    bool is2DInitialized_ = false;
    bool isCompassEnabled_ = true;
    float hudBlinkTimer_ = 0.0f;
    float flashAlpha_ = 0.0f;

    std::string hudPopupText_;
    Vector4 hudPopupColor_ = { 0.35f, 0.98f, 1.0f, 1.0f };
    int hudPopupTimer_ = 0;

    // 走行戦闘HUDパーツ
    std::unique_ptr<SpriteObject> hudHpBgSprite_;
    std::unique_ptr<SpriteObject> hudHpBarBgSprite_;
    std::unique_ptr<SpriteObject> hudHpBarFillSprite_;
    std::unique_ptr<Line2DObject> hudHpBorders_[kBorderCount];
    std::unique_ptr<TextObject2D> hudHpTextObj_;
    std::unique_ptr<TextTextureGenerator> hudHpTextGen_;
    std::unique_ptr<TextObject2D> hudHpValueTextObj_;
    std::unique_ptr<TextTextureGenerator> hudHpValueTextGen_;

    std::unique_ptr<SpriteObject> hudAmmoBgSprite_;
    std::unique_ptr<SpriteObject> hudAmmoBarBgSprite_;
    std::unique_ptr<SpriteObject> hudAmmoBarFillSprite_;
    std::unique_ptr<Line2DObject> hudAmmoBorders_[kBorderCount];
    std::unique_ptr<TextObject2D> hudAmmoTextObj_;
    std::unique_ptr<TextTextureGenerator> hudAmmoTextGen_;

    std::unique_ptr<SpriteObject> hudAreaBgSprite_;
    std::unique_ptr<SpriteObject> hudAreaBarBgSprite_;
    std::unique_ptr<SpriteObject> hudAreaBarFillSprite_;
    std::unique_ptr<Line2DObject> hudAreaBorders_[kBorderCount];
    std::unique_ptr<TextObject2D> hudAreaTextObj_;
    std::unique_ptr<TextTextureGenerator> hudAreaTextGen_;

    // 画面上部コンパスHUDパーツ
    std::unique_ptr<SpriteObject> compassBgSprite_;
    std::unique_ptr<Line2DObject> compassBorders_[kBorderCount];
    std::unique_ptr<Line2DObject> compassCenterMarker_;
    std::vector<std::unique_ptr<Line2DObject>> compassTickLines_;
    struct CompassLabelItem {
        float angleDeg = 0.0f;
        std::string text;
        Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
        std::unique_ptr<TextObject2D> textObj;
        std::unique_ptr<TextTextureGenerator> textGen;
        float textWidth = 0.0f;
        float textHeight = 0.0f;
    };
    std::vector<CompassLabelItem> compassLabels_;

    // 拘束停止トラップ警告HUDパーツ
    std::unique_ptr<SpriteObject> restraintPanelBgSprite_;
    std::unique_ptr<Line2DObject> restraintPanelBorders_[kBorderCount];
    std::unique_ptr<SpriteObject> restraintBarBgSprite_;
    std::unique_ptr<SpriteObject> restraintBarFillSprite_;
    std::unique_ptr<Line2DObject> restraintScreenEdges_[kBorderCount];
    std::unique_ptr<TextObject2D> restraintTitleTextObj_;
    std::unique_ptr<TextTextureGenerator> restraintTitleTextGen_;
    std::unique_ptr<TextTextureGenerator> restraintRushTitleTextGen_;
    std::unique_ptr<TextObject2D> restraintTimerTextObj_;
    std::unique_ptr<TextTextureGenerator> restraintTimerTextGen_;
    std::string lastRenderedRestraintTimerText_;
    float cachedRestraintTitleWidth_ = 0.0f;
    float cachedRestraintTitleHeight_ = 0.0f;
    float cachedRestraintRushTitleWidth_ = 0.0f;
    float cachedRestraintRushTitleHeight_ = 0.0f;
    float cachedRestraintTimerWidth_ = 0.0f;
    float cachedRestraintTimerHeight_ = 0.0f;

    // HUDポップアップパーツ
    std::unique_ptr<SpriteObject> hudPopupBgSprite_;
    std::unique_ptr<TextObject2D> hudPopupTextObj_;
    std::unique_ptr<TextTextureGenerator> hudPopupTextGen_;

    // 全画面オーバーレイスプライト（建物スモーク・白フラッシュ・新エリア明転黒フェードイン）
    std::unique_ptr<SpriteObject> buildingBlindSprite_;
    std::unique_ptr<SpriteObject> flashSprite_;
    std::unique_ptr<SpriteObject> transitionBlackSprite_;

    static inline CombatHudScript* sInstance_ = nullptr;
};
