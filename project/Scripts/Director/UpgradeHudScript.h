#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>
#include <vector>

class GamePhaseControllerScript;
class CountdownDirectorScript;
class CombatHudScript;
class PlayerControllerScript;
class PlayerUpgradeScript;
class PlayerGhostVacuumScript;
class SpriteObject;
class Circle2DObject;
class Ring2DObject;
class Line2DObject;
class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// 最上部フルワイドEXPゲージ、画面左上のLVバッジ＆所持バフアイコンバー、
/// 画面右上のステータス要約パネル、およびダダサバイバー風のレベルアップ3択カード選択UIを担当するスクリプト
/// </summary>
class UpgradeHudScript : public ScriptComponent {
public:
    UpgradeHudScript();
    ~UpgradeHudScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// シーン上でアクティブな UpgradeHudScript のインスタンスを取得します。
    /// </summary>
    static UpgradeHudScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// 現在レベルアップ3択アップグレード選択中（戦闘ポーズ中）であるかを取得します。
    /// </summary>
    bool IsChoosing() const { return isChoosing_; }

    /// <summary>
    /// レベルアップ3択アップグレード画面を開き、戦闘を一時停止してランダム3択を選出します。
    /// </summary>
    void OpenLevelUpChoice();

    /// <summary>
    /// 3択カード選択中のマウスホバー・左クリック・1/2/3キー入力を処理します。
    /// </summary>
    void UpdateLevelUpChoice();

    /// <summary>
    /// エリア切替・DrawRoute復帰時に3択選択状態をリセットします。
    /// </summary>
    void Reset();

private:
    /// <summary>
    /// シーンディレクターおよびプレイヤー関連の参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// EXPバー・バフアイコンバー・3択カード・ベクターアイコンプール用DX12 2Dオブジェクトを初期化します。
    /// </summary>
    void Init2DObjects();

    /// <summary>
    /// 指定スロットの強化を適用し、祝福演出とともに戦闘へ復帰します。
    /// </summary>
    void ConfirmLevelUpChoice(int choiceIndex);

    /// <summary>
    /// 最上部フルワイドEXPバー、上部左のLV＆所持バフアイコンバー、上部右のステータス要約を描画します。
    /// </summary>
    void RenderExpAndBuffBarDirectX();

    /// <summary>
    /// 画面最上部のフルワイドEXPゲージバーを描画します。
    /// </summary>
    void RenderTopExpBarDirectX(float renderWidth, float expRatio);

    /// <summary>
    /// 画面左上のLVバッジおよび内蔵ミニEXPゲージを描画します。
    /// </summary>
    void RenderLvBadgeDirectX(float expRatio);

    /// <summary>
    /// 画面左上の所持バフアイコンバー（最大8スロット）を描画します。
    /// </summary>
    void RenderOwnedBuffSlotsDirectX();

    /// <summary>
    /// 画面右上の霊魂カウント＆武器スペック要約パネルを描画します。
    /// </summary>
    void RenderStatsSummaryDirectX(float renderWidth);

    /// <summary>
    /// ダダサバイバー風の3択アップグレードカード選択画面を描画します。
    /// </summary>
    void RenderLevelUpChoiceDirectX();

    /// <summary>
    /// 指定スロットのアップグレード選択カード1枚を描画します。
    /// </summary>
    void RenderUpgradeCardDirectX(int cardIndex, float cardX);

    /// <summary>
    /// 全8種の強化に対応するDX12幾何学ベクターアイコンを任意の中心・サイズで描画します。
    /// </summary>
    void DrawUpgradeIconDirectX(int upgradeTypeIdx, float centerX, float centerY, float iconSize, const Vector4& themeColor);

private:
    static constexpr int kBorderCount = 4;
    static constexpr int kMaxBuffIconSlots = 8;
    static constexpr int kLevelUpCardCount = 3;
    static constexpr int kNoHoverIndex = -1;
    static constexpr int kLevelUpInputGuardFrames = 15;

    // EXPバー・LVバッジ・所持バフアイコンバー・ステータス要約レイアウト定数
    static constexpr float kTopExpBarHeight = 12.0f;
    static constexpr float kLvBadgeX = 20.0f;
    static constexpr float kLvBadgeY = 20.0f;
    static constexpr float kLvBadgeWidth = 74.0f;
    static constexpr float kLvBadgeHeight = 56.0f;
    static constexpr float kLvBadgeGaugePadX = 6.0f;
    static constexpr float kLvBadgeGaugeHeight = 8.0f;
    static constexpr float kLvBadgeGaugeBottomPad = 7.0f;
    static constexpr float kBuffBarStartX = 102.0f;
    static constexpr float kBuffSlotWidth = 38.0f;
    static constexpr float kBuffSlotHeight = 56.0f;
    static constexpr float kBuffSlotGap = 5.0f;
    static constexpr float kStatsPanelWidth = 320.0f;
    static constexpr float kStatsPanelHeight = 36.0f;
    static constexpr float kStatsPanelMarginRight = 20.0f;

    // 3択アップグレード画面レイアウト定数
    static constexpr float kLevelUpHeaderWidth = 580.0f;
    static constexpr float kLevelUpHeaderHeight = 88.0f;
    static constexpr float kLevelUpHeaderY = 86.0f;
    static constexpr float kChoiceCardWidth = 310.0f;
    static constexpr float kChoiceCardHeight = 440.0f;
    static constexpr float kChoiceCardGap = 28.0f;
    static constexpr float kChoiceCardBaseY = 196.0f;
    static constexpr float kChoiceCardHoverLiftY = 10.0f;
    static constexpr float kChoiceCardBandHeight = 36.0f;
    static constexpr float kChoiceCardIconBoxSize = 84.0f;
    static constexpr float kChoiceCardBtnHeight = 40.0f;

    // 共通ベクターアイコン描画プール定数
    static constexpr int kIconLinePoolSize = 96;
    static constexpr int kIconCirclePoolSize = 28;
    static constexpr int kIconRingPoolSize = 28;
    static constexpr int kIconSpritePoolSize = 40;

    // 依存コンポーネント参照
    GamePhaseControllerScript* phaseCtrl_ = nullptr;
    CountdownDirectorScript* countdownDirector_ = nullptr;
    CombatHudScript* combatHud_ = nullptr;
    PlayerUpgradeScript* playerUpgradeScript_ = nullptr;
    PlayerGhostVacuumScript* playerGhostVacuumScript_ = nullptr;

    // 状態変数
    bool is2DInitialized_ = false;
    bool isChoosing_ = false;
    int inputGuardTimer_ = 0;
    int hoveredCardIndex_ = kNoHoverIndex;
    float animTimer_ = 0.0f;
    std::vector<int> currentUpgradeChoices_;

    // 1. 最上部EXPバー ＆ LVバッジ ＆ 所持バフアイコンバー ＆ 右上ステータス要約パーツ
    std::unique_ptr<SpriteObject> expBarBgSprite_;
    std::unique_ptr<SpriteObject> expBarFillSprite_;
    std::unique_ptr<Line2DObject> expBarBottomLine_;

    std::unique_ptr<SpriteObject> lvBadgeBgSprite_;
    std::unique_ptr<SpriteObject> lvExpBarBgSprite_;
    std::unique_ptr<SpriteObject> lvExpBarFillSprite_;
    std::unique_ptr<Line2DObject> lvBadgeBorders_[kBorderCount];
    std::unique_ptr<TextObject2D> lvBadgeTextObj_;
    std::unique_ptr<TextTextureGenerator> lvBadgeTextGen_;

    std::unique_ptr<SpriteObject> buffSlotBgSprites_[kMaxBuffIconSlots];
    std::unique_ptr<Line2DObject> buffSlotBorders_[kMaxBuffIconSlots][kBorderCount];
    std::unique_ptr<TextObject2D> buffSlotLvTextObjs_[kMaxBuffIconSlots];
    std::unique_ptr<TextTextureGenerator> buffSlotLvTextGens_[kMaxBuffIconSlots];

    std::unique_ptr<SpriteObject> statsPanelBgSprite_;
    std::unique_ptr<Line2DObject> statsPanelBorders_[kBorderCount];
    std::unique_ptr<TextObject2D> statsPanelTextObj_;
    std::unique_ptr<TextTextureGenerator> statsPanelTextGen_;

    // 2. 3択アップグレード選択画面パーツ
    std::unique_ptr<SpriteObject> levelUpDimSprite_;
    std::unique_ptr<SpriteObject> levelUpHeaderBgSprite_;
    std::unique_ptr<Line2DObject> levelUpHeaderBorders_[kBorderCount];
    std::unique_ptr<TextObject2D> levelUpHeaderTextObj_;
    std::unique_ptr<TextTextureGenerator> levelUpHeaderTextGen_;
    std::unique_ptr<TextObject2D> levelUpSubTextObj_;
    std::unique_ptr<TextTextureGenerator> levelUpSubTextGen_;

    std::unique_ptr<SpriteObject> choiceCardBgSprites_[kLevelUpCardCount];
    std::unique_ptr<SpriteObject> choiceCardTopBandSprites_[kLevelUpCardCount];
    std::unique_ptr<SpriteObject> choiceCardIconBoxSprites_[kLevelUpCardCount];
    std::unique_ptr<SpriteObject> choiceCardBtnSprites_[kLevelUpCardCount];
    std::unique_ptr<Line2DObject> choiceCardBorders_[kLevelUpCardCount][kBorderCount];
    std::unique_ptr<Line2DObject> choiceCardIconBoxBorders_[kLevelUpCardCount][kBorderCount];
    std::unique_ptr<TextObject2D> choiceCardCatTextObjs_[kLevelUpCardCount];
    std::unique_ptr<TextTextureGenerator> choiceCardCatTextGens_[kLevelUpCardCount];
    std::unique_ptr<TextObject2D> choiceCardTitleTextObjs_[kLevelUpCardCount];
    std::unique_ptr<TextTextureGenerator> choiceCardTitleTextGens_[kLevelUpCardCount];
    std::unique_ptr<TextObject2D> choiceCardLvTextObjs_[kLevelUpCardCount];
    std::unique_ptr<TextTextureGenerator> choiceCardLvTextGens_[kLevelUpCardCount];
    std::unique_ptr<TextObject2D> choiceCardDesc1TextObjs_[kLevelUpCardCount];
    std::unique_ptr<TextTextureGenerator> choiceCardDesc1TextGens_[kLevelUpCardCount];
    std::unique_ptr<TextObject2D> choiceCardDesc2TextObjs_[kLevelUpCardCount];
    std::unique_ptr<TextTextureGenerator> choiceCardDesc2TextGens_[kLevelUpCardCount];
    std::unique_ptr<TextObject2D> choiceCardKeyTextObjs_[kLevelUpCardCount];
    std::unique_ptr<TextTextureGenerator> choiceCardKeyTextGens_[kLevelUpCardCount];

    // 3. 共通ベクターアイコン描画プール
    std::vector<std::unique_ptr<Line2DObject>> iconLinePool_;
    std::vector<std::unique_ptr<Circle2DObject>> iconCirclePool_;
    std::vector<std::unique_ptr<Ring2DObject>> iconRingPool_;
    std::vector<std::unique_ptr<SpriteObject>> iconSpritePool_;
    size_t iconLineCursor_ = 0;
    size_t iconCircleCursor_ = 0;
    size_t iconRingCursor_ = 0;
    size_t iconSpriteCursor_ = 0;

    static inline UpgradeHudScript* sInstance_ = nullptr;
};
