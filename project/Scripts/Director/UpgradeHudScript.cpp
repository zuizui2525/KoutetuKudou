#include "Scripts/Director/UpgradeHudScript.h"
#include "Scripts/Director/GamePhaseControllerScript.h"
#include "Scripts/Director/CountdownDirectorScript.h"
#include "Scripts/Director/CombatHudScript.h"
#include "Scripts/Player/PlayerControllerScript.h"
#include "Scripts/Player/PlayerUpgradeScript.h"
#include "Scripts/Player/PlayerGhostVacuumScript.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Circle/Circle2DObject.h"
#include "Engine/Graphics/Objects/2d/Ring/Ring2DObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Debug/GameViewWindow.h"
#include "Engine/Input/Input.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Base/DxCommon/DxCommon.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Zuizui.h"
#include "Engine/Component/GameObject.h"
#include "Engine/Component/ScriptRegistry.h"
#include "App/Scene/Core/SceneManager.h"
#include "App/Scene/Core/Scene.h"
#include "App/Scene/Core/SceneDirector.h"
#include <algorithm>
#include <cstdio>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDouble = 2.0f;
    constexpr float kAnimStep = 1.0f / 60.0f;
    constexpr float kInvalidMouseCoord = -1.0f;
    constexpr int kLeftMouseButton = 0;
    constexpr int kFontWeightMedium = 1;
    constexpr int kMinVisibleBuffSlots = 4;

    // SE・フラッシュ演出定数
    constexpr float kLevelUpSeVolume = 0.72f;
    constexpr float kConfirmFlashAlpha = 0.28f;
    constexpr float kConfirmSeVolume = 0.70f;

    // 共通カラー定数
    constexpr Vector4 kDxPanelBgColor = { 14.0f / 255.0f, 18.0f / 255.0f, 28.0f / 255.0f, 230.0f / 255.0f };
    constexpr Vector4 kDxPanelBorderColor = { 35.0f / 255.0f, 170.0f / 255.0f, 245.0f / 255.0f, 220.0f / 255.0f };
    constexpr Vector4 kDxTextColor = { 220.0f / 255.0f, 240.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxSubTextColor = { 140.0f / 255.0f, 170.0f / 255.0f, 195.0f / 255.0f, 1.0f };
    constexpr Vector4 kPureWhite = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kHighlightWhite = { 1.0f, 1.0f, 1.0f, 0.95f };
    constexpr Vector4 kDarkInkColor = { 0.04f, 0.06f, 0.10f, 1.0f };

    // EXPバー＆バフスロット用定数
    constexpr Vector4 kExpTrackColor = { 10.0f / 255.0f, 16.0f / 255.0f, 26.0f / 255.0f, 0.90f };
    constexpr Vector4 kExpFillCyan = { 0.22f, 0.92f, 1.00f, 0.96f };
    constexpr Vector4 kExpFillGold = { 1.00f, 0.85f, 0.22f, 1.00f };
    constexpr Vector4 kExpBottomLineColor = { 0.25f, 0.82f, 1.0f, 0.55f };
    constexpr Vector4 kLvGoldBorder = { 1.00f, 0.82f, 0.24f, 0.95f };
    constexpr Vector4 kSlotEmptyBg = { 12.0f / 255.0f, 16.0f / 255.0f, 24.0f / 255.0f, 0.50f };
    constexpr Vector4 kSlotEmptyEdge = { 55.0f / 255.0f, 75.0f / 255.0f, 100.0f / 255.0f, 0.42f };
    constexpr Vector4 kSlotOwnedBg = { 14.0f / 255.0f, 20.0f / 255.0f, 34.0f / 255.0f, 0.90f };
    constexpr Vector4 kSlotLvNormalColor = { 0.94f, 0.98f, 1.0f, 1.0f };
    constexpr float kExpGoldThresholdRatio = 0.85f;
    constexpr float kExpFillMinPixelWidth = 1.0f;
    constexpr float kMiniExpFillMinPixelWidth = 0.5f;
    constexpr float kExpBottomLineThickness = 1.5f;
    constexpr float kLvBadgeBorderThickness = 2.0f;
    constexpr float kStatsBorderThickness = 1.5f;
    constexpr float kBuffSlotBorderThickness = 1.5f;
    constexpr float kLvFontSize = 12.5f;
    constexpr float kLvTextBottomMargin = 2.0f;
    constexpr float kSlotIconSize = 24.0f;
    constexpr float kSlotIconCenterOffsetY = 16.0f;
    constexpr float kSlotLvFontSize = 8.5f;
    constexpr float kSlotLvBottomPad = 2.0f;
    constexpr float kStatsFontSize = 12.0f;

    // 3択カード選択画面用定数
    constexpr Vector4 kDimColor = { 0.02f, 0.04f, 0.08f, 0.78f };
    constexpr Vector4 kHeaderBgColor = { 0.06f, 0.09f, 0.16f, 0.94f };
    constexpr Vector4 kHeaderGoldColor = { 1.00f, 0.85f, 0.24f, 1.00f };
    constexpr Vector4 kCardBgNormal = { 0.06f, 0.08f, 0.14f, 0.94f };
    constexpr Vector4 kCardBgHover = { 0.11f, 0.15f, 0.25f, 0.98f };
    constexpr Vector4 kIconBoxBg = { 0.03f, 0.05f, 0.09f, 0.95f };
    constexpr Vector4 kDescTextColor = { 0.84f, 0.92f, 1.00f, 1.00f };
    constexpr float kHeaderBorderThickness = 2.5f;
    constexpr float kCardBorderThicknessNormal = 2.0f;
    constexpr float kCardBorderThicknessInit = 2.2f;
    constexpr float kCardBorderThicknessHover = 3.2f;
    constexpr float kIconBoxBorderThickness = 1.8f;
    constexpr float kHeaderTopPad = 6.0f;
    constexpr float kHeaderLineGap = 2.0f;
    constexpr float kHeadFontSize = 20.0f;
    constexpr float kSubFontSize = 11.5f;
    constexpr float kCatFontSize = 13.0f;
    constexpr float kCardBandAlphaHover = 0.95f;
    constexpr float kCardBandAlphaNormal = 0.76f;
    constexpr float kIconBoxTopGap = 22.0f;
    constexpr float kLargeIconSize = 66.0f;
    constexpr float kCardTextTopGap = 14.0f;
    constexpr float kTitleFontSize = 17.0f;
    constexpr float kTitleBottomGap = 4.0f;
    constexpr float kCardLvFontSize = 12.5f;
    constexpr float kCardLvBottomGap = 12.0f;
    constexpr float kDescFontSize = 12.5f;
    constexpr float kDescLineGap = 4.0f;
    constexpr float kBtnMarginX = 18.0f;
    constexpr float kBtnBottomPad = 16.0f;
    constexpr float kBtnAlphaHover = 0.96f;
    constexpr float kBtnAlphaNormal = 0.35f;
    constexpr float kBtnFontSize = 14.0f;

    // ベクターアイコン描画定数
    constexpr float kIconRadiusRatio = 0.44f;
    constexpr float kIconMinThickness = 1.8f;
    constexpr float kIconThicknessRatio = 0.085f;
    constexpr float kMinRingInnerRadius = 1.0f;

    // テキストバッファ長
    constexpr int kSmallBufSize = 32;
    constexpr int kMediumBufSize = 64;
    constexpr int kStatsBufSize = 96;
    constexpr int kPopupBufSize = 128;

    constexpr const char* kUiFontName = "Yu Gothic UI";
    constexpr const char* kMonoFontName = "Consolas";
    constexpr const char* kWhiteTextureName = "white";
    constexpr const char* kPlayerObjectName = "Player";
}

REGISTER_SCRIPT(UpgradeHudScript)

UpgradeHudScript::UpgradeHudScript()
    : ScriptComponent("UpgradeHudScript") {
}

UpgradeHudScript::~UpgradeHudScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
    if (auto engine = EngineResource::GetEngine()) {
        if (auto dxCommon = engine->GetDxCommon()) {
            dxCommon->FlushGPU();
        }
    }
}

void UpgradeHudScript::Awake() {
    sInstance_ = this;
    Reset();
}

void UpgradeHudScript::Start() {
    ResolveReferences();
    Init2DObjects();
}

void UpgradeHudScript::OnUpdate() {
    ResolveReferences();
}

void UpgradeHudScript::Reset() {
    isChoosing_ = false;
    inputGuardTimer_ = 0;
    hoveredCardIndex_ = kNoHoverIndex;
    animTimer_ = kZero;
    currentUpgradeChoices_.clear();
}

void UpgradeHudScript::ResolveReferences() {
    if (!phaseCtrl_) {
        phaseCtrl_ = GamePhaseControllerScript::GetInstance();
    }
    if (!countdownDirector_) {
        countdownDirector_ = CountdownDirectorScript::GetInstance();
    }
    if (!combatHud_) {
        combatHud_ = CombatHudScript::GetInstance();
    }

    auto* scene = dynamic_cast<Scene*>(SceneManager::GetInstance()->GetCurrentScene());
    if (scene && scene->GetDirector()) {
        if (!phaseCtrl_) phaseCtrl_ = scene->GetDirector()->GetScript<GamePhaseControllerScript>();
        if (!countdownDirector_) countdownDirector_ = scene->GetDirector()->GetScript<CountdownDirectorScript>();
        if (!combatHud_) combatHud_ = scene->GetDirector()->GetScript<CombatHudScript>();
    }

    if (scene && (!playerUpgradeScript_ || !playerGhostVacuumScript_)) {
        for (const auto& obj : scene->GetGameObjects()) {
            if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                if (!playerUpgradeScript_) playerUpgradeScript_ = obj->GetComponent<PlayerUpgradeScript>();
                if (!playerGhostVacuumScript_) playerGhostVacuumScript_ = obj->GetComponent<PlayerGhostVacuumScript>();
                break;
            }
        }
    }
}

void UpgradeHudScript::OpenLevelUpChoice() {
    ResolveReferences();
    if (!playerUpgradeScript_) return;

    isChoosing_ = true;
    inputGuardTimer_ = kLevelUpInputGuardFrames;
    hoveredCardIndex_ = kNoHoverIndex;
    animTimer_ = kZero;
    currentUpgradeChoices_.clear();

    auto choices = playerUpgradeScript_->RollUpgradeChoices();
    for (auto type : choices) {
        currentUpgradeChoices_.push_back(static_cast<int>(type));
    }

    // 選択中は照準レティクルを隠してカード選択に集中させる
    if (phaseCtrl_) {
        phaseCtrl_->SetReticleVisible(false);
    }

    // レベルアップ通知音（軽快なシグナルSE）
    if (countdownDirector_) {
        countdownDirector_->PlayStartSignalSe(kLevelUpSeVolume);
    }
}

void UpgradeHudScript::UpdateLevelUpChoice() {
    animTimer_ += kAnimStep;

    if (inputGuardTimer_ > 0) {
        inputGuardTimer_--;
    }

    auto* input = InputResource::GetInput();
    if (!input || currentUpgradeChoices_.empty()) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);
    Vector2 viewSize = GameViewWindow::GetGameViewSize();
    Vector2 mousePos = GameViewWindow::GetMousePosition();

    float targetMouseX = kInvalidMouseCoord;
    float targetMouseY = kInvalidMouseCoord;
    if (viewSize.x > kZero && viewSize.y > kZero) {
        targetMouseX = mousePos.x * (kRenderWidth / viewSize.x);
        targetMouseY = mousePos.y * (kRenderHeight / viewSize.y);
    }

    int cardCount = static_cast<int>(currentUpgradeChoices_.size());
    float totalRowWidth = static_cast<float>(cardCount) * kChoiceCardWidth +
                          static_cast<float>((std::max)(0, cardCount - 1)) * kChoiceCardGap;
    float startX = (kRenderWidth - totalRowWidth) * kHalf;

    hoveredCardIndex_ = kNoHoverIndex;
    for (int i = 0; i < cardCount; ++i) {
        float cardX = startX + static_cast<float>(i) * (kChoiceCardWidth + kChoiceCardGap);
        float cardY = kChoiceCardBaseY;
        if (targetMouseX >= cardX && targetMouseX <= cardX + kChoiceCardWidth &&
            targetMouseY >= cardY - kChoiceCardHoverLiftY && targetMouseY <= cardY + kChoiceCardHeight) {
            hoveredCardIndex_ = i;
            break;
        }
    }

    // 誤クリック防止ガード期間中は決定入力を受け付けない
    if (inputGuardTimer_ > 0) {
        return;
    }

    // キーボード 1 / 2 / 3 キーによる即時選択
    constexpr BYTE kChoiceKeys[kLevelUpCardCount] = { DIK_1, DIK_2, DIK_3 };
    for (int i = 0; i < cardCount && i < kLevelUpCardCount; ++i) {
        if (input->Trigger(kChoiceKeys[i])) {
            ConfirmLevelUpChoice(i);
            return;
        }
    }

    // マウス左クリックによるホバー中カードの決定
    if (hoveredCardIndex_ >= 0 && input->MouseTrigger(kLeftMouseButton)) {
        ConfirmLevelUpChoice(hoveredCardIndex_);
    }
}

void UpgradeHudScript::ConfirmLevelUpChoice(int choiceIndex) {
    ResolveReferences();
    if (!playerUpgradeScript_) return;
    if (choiceIndex < 0 || choiceIndex >= static_cast<int>(currentUpgradeChoices_.size())) return;

    auto selectedType = static_cast<PlayerUpgradeScript::UpgradeType>(currentUpgradeChoices_[choiceIndex]);
    playerUpgradeScript_->ApplyUpgradeChoice(selectedType);

    auto info = playerUpgradeScript_->GetUpgradeCardInfo(selectedType);
    char popBuf[kPopupBufSize];
    snprintf(popBuf, sizeof(popBuf), "POWER UP!!  %s Lv.%d", info.title.c_str(), info.currentLevel);

    if (combatHud_) {
        combatHud_->TriggerHudPopup(popBuf, info.themeColor);
        combatHud_->TriggerWhiteFlash(kConfirmFlashAlpha);
    }

    if (countdownDirector_) {
        countdownDirector_->PlayBeepSe(kConfirmSeVolume);
    }

    // 複数レベル同時上昇が残っている場合は続けて次の3択を展開
    if (playerUpgradeScript_->HasPendingLevelUp()) {
        OpenLevelUpChoice();
        return;
    }

    Reset();
    if (phaseCtrl_) {
        phaseCtrl_->SetReticleVisible(true);
    }
}

void UpgradeHudScript::Draw2D() {
    if (!is2DInitialized_) {
        Init2DObjects();
    }
    ResolveReferences();
    if (!phaseCtrl_ || phaseCtrl_->GetCurrentPhase() != GamePhaseControllerScript::Phase::Play) {
        return;
    }

    // 共通ベクターアイコン描画プールのフレーム内カーソルをリセット
    iconLineCursor_ = 0;
    iconCircleCursor_ = 0;
    iconRingCursor_ = 0;
    iconSpriteCursor_ = 0;

    if (isChoosing_) {
        // 3択選択中は暗転オーバーレイ＋見出し＆3択カードを描画し、その上に最上部EXPバー＆所持バフバーを重ねる
        RenderLevelUpChoiceDirectX();
        RenderExpAndBuffBarDirectX();
    } else {
        RenderExpAndBuffBarDirectX();
    }
}

void UpgradeHudScript::OnInspectorGUI() {
#ifdef _USEIMGUI
    constexpr ImVec4 kHeaderColor = { 1.0f, 0.85f, 0.24f, 1.0f };

    ImGui::TextColored(kHeaderColor, "【アップグレードUI・バフバー】");
    ImGui::Separator();
    ImGui::Text("3択選択中: %s | 候補数: %d | ホバー中: %d",
        isChoosing_ ? "はい" : "いいえ",
        static_cast<int>(currentUpgradeChoices_.size()),
        hoveredCardIndex_);
#endif
}

void UpgradeHudScript::Init2DObjects() {
    if (is2DInitialized_) return;

    expBarBgSprite_ = std::make_unique<SpriteObject>();
    expBarBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(expBarBgSprite_.get());

    expBarFillSprite_ = std::make_unique<SpriteObject>();
    expBarFillSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(expBarFillSprite_.get());

    expBarBottomLine_ = std::make_unique<Line2DObject>();
    expBarBottomLine_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(expBarBottomLine_.get());
    expBarBottomLine_->SetThickness(kExpBottomLineThickness);

    lvBadgeBgSprite_ = std::make_unique<SpriteObject>();
    lvBadgeBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(lvBadgeBgSprite_.get());
    lvExpBarBgSprite_ = std::make_unique<SpriteObject>();
    lvExpBarBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(lvExpBarBgSprite_.get());
    lvExpBarFillSprite_ = std::make_unique<SpriteObject>();
    lvExpBarFillSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(lvExpBarFillSprite_.get());
    lvBadgeTextObj_ = std::make_unique<TextObject2D>();
    lvBadgeTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(lvBadgeTextObj_.get());
    lvBadgeTextGen_ = std::make_unique<TextTextureGenerator>();

    statsPanelBgSprite_ = std::make_unique<SpriteObject>();
    statsPanelBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(statsPanelBgSprite_.get());
    statsPanelTextObj_ = std::make_unique<TextObject2D>();
    statsPanelTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(statsPanelTextObj_.get());
    statsPanelTextGen_ = std::make_unique<TextTextureGenerator>();

    for (int i = 0; i < kBorderCount; ++i) {
        lvBadgeBorders_[i] = std::make_unique<Line2DObject>();
        lvBadgeBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(lvBadgeBorders_[i].get());
        lvBadgeBorders_[i]->SetThickness(kLvBadgeBorderThickness);

        statsPanelBorders_[i] = std::make_unique<Line2DObject>();
        statsPanelBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(statsPanelBorders_[i].get());
        statsPanelBorders_[i]->SetThickness(kStatsBorderThickness);

        levelUpHeaderBorders_[i] = std::make_unique<Line2DObject>();
        levelUpHeaderBorders_[i]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(levelUpHeaderBorders_[i].get());
        levelUpHeaderBorders_[i]->SetThickness(kHeaderBorderThickness);
    }

    for (int s = 0; s < kMaxBuffIconSlots; ++s) {
        buffSlotBgSprites_[s] = std::make_unique<SpriteObject>();
        buffSlotBgSprites_[s]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(buffSlotBgSprites_[s].get());

        for (int b = 0; b < kBorderCount; ++b) {
            buffSlotBorders_[s][b] = std::make_unique<Line2DObject>();
            buffSlotBorders_[s][b]->Initialize();
            SceneHierarchy::GetInstance()->Unregister(buffSlotBorders_[s][b].get());
            buffSlotBorders_[s][b]->SetThickness(kBuffSlotBorderThickness);
        }

        buffSlotLvTextObjs_[s] = std::make_unique<TextObject2D>();
        buffSlotLvTextObjs_[s]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(buffSlotLvTextObjs_[s].get());
        buffSlotLvTextGens_[s] = std::make_unique<TextTextureGenerator>();
    }

    levelUpDimSprite_ = std::make_unique<SpriteObject>();
    levelUpDimSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(levelUpDimSprite_.get());

    levelUpHeaderBgSprite_ = std::make_unique<SpriteObject>();
    levelUpHeaderBgSprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(levelUpHeaderBgSprite_.get());

    levelUpHeaderTextObj_ = std::make_unique<TextObject2D>();
    levelUpHeaderTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(levelUpHeaderTextObj_.get());
    levelUpHeaderTextGen_ = std::make_unique<TextTextureGenerator>();

    levelUpSubTextObj_ = std::make_unique<TextObject2D>();
    levelUpSubTextObj_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(levelUpSubTextObj_.get());
    levelUpSubTextGen_ = std::make_unique<TextTextureGenerator>();

    for (int c = 0; c < kLevelUpCardCount; ++c) {
        choiceCardBgSprites_[c] = std::make_unique<SpriteObject>();
        choiceCardBgSprites_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardBgSprites_[c].get());

        choiceCardTopBandSprites_[c] = std::make_unique<SpriteObject>();
        choiceCardTopBandSprites_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardTopBandSprites_[c].get());

        choiceCardIconBoxSprites_[c] = std::make_unique<SpriteObject>();
        choiceCardIconBoxSprites_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardIconBoxSprites_[c].get());

        choiceCardBtnSprites_[c] = std::make_unique<SpriteObject>();
        choiceCardBtnSprites_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardBtnSprites_[c].get());

        for (int b = 0; b < kBorderCount; ++b) {
            choiceCardBorders_[c][b] = std::make_unique<Line2DObject>();
            choiceCardBorders_[c][b]->Initialize();
            SceneHierarchy::GetInstance()->Unregister(choiceCardBorders_[c][b].get());
            choiceCardBorders_[c][b]->SetThickness(kCardBorderThicknessInit);

            choiceCardIconBoxBorders_[c][b] = std::make_unique<Line2DObject>();
            choiceCardIconBoxBorders_[c][b]->Initialize();
            SceneHierarchy::GetInstance()->Unregister(choiceCardIconBoxBorders_[c][b].get());
            choiceCardIconBoxBorders_[c][b]->SetThickness(kIconBoxBorderThickness);
        }

        choiceCardCatTextObjs_[c] = std::make_unique<TextObject2D>();
        choiceCardCatTextObjs_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardCatTextObjs_[c].get());
        choiceCardCatTextGens_[c] = std::make_unique<TextTextureGenerator>();

        choiceCardTitleTextObjs_[c] = std::make_unique<TextObject2D>();
        choiceCardTitleTextObjs_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardTitleTextObjs_[c].get());
        choiceCardTitleTextGens_[c] = std::make_unique<TextTextureGenerator>();

        choiceCardLvTextObjs_[c] = std::make_unique<TextObject2D>();
        choiceCardLvTextObjs_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardLvTextObjs_[c].get());
        choiceCardLvTextGens_[c] = std::make_unique<TextTextureGenerator>();

        choiceCardDesc1TextObjs_[c] = std::make_unique<TextObject2D>();
        choiceCardDesc1TextObjs_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardDesc1TextObjs_[c].get());
        choiceCardDesc1TextGens_[c] = std::make_unique<TextTextureGenerator>();

        choiceCardDesc2TextObjs_[c] = std::make_unique<TextObject2D>();
        choiceCardDesc2TextObjs_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardDesc2TextObjs_[c].get());
        choiceCardDesc2TextGens_[c] = std::make_unique<TextTextureGenerator>();

        choiceCardKeyTextObjs_[c] = std::make_unique<TextObject2D>();
        choiceCardKeyTextObjs_[c]->Initialize();
        SceneHierarchy::GetInstance()->Unregister(choiceCardKeyTextObjs_[c].get());
        choiceCardKeyTextGens_[c] = std::make_unique<TextTextureGenerator>();
    }

    iconLinePool_.reserve(kIconLinePoolSize);
    for (int i = 0; i < kIconLinePoolSize; ++i) {
        auto ln = std::make_unique<Line2DObject>();
        ln->Initialize();
        SceneHierarchy::GetInstance()->Unregister(ln.get());
        iconLinePool_.push_back(std::move(ln));
    }
    iconCirclePool_.reserve(kIconCirclePoolSize);
    for (int i = 0; i < kIconCirclePoolSize; ++i) {
        auto cr = std::make_unique<Circle2DObject>();
        cr->Initialize();
        SceneHierarchy::GetInstance()->Unregister(cr.get());
        iconCirclePool_.push_back(std::move(cr));
    }
    iconRingPool_.reserve(kIconRingPoolSize);
    for (int i = 0; i < kIconRingPoolSize; ++i) {
        auto rg = std::make_unique<Ring2DObject>();
        rg->Initialize();
        SceneHierarchy::GetInstance()->Unregister(rg.get());
        iconRingPool_.push_back(std::move(rg));
    }
    iconSpritePool_.reserve(kIconSpritePoolSize);
    for (int i = 0; i < kIconSpritePoolSize; ++i) {
        auto sp = std::make_unique<SpriteObject>();
        sp->Initialize();
        SceneHierarchy::GetInstance()->Unregister(sp.get());
        iconSpritePool_.push_back(std::move(sp));
    }

    is2DInitialized_ = true;
}

void UpgradeHudScript::DrawUpgradeIconDirectX(
    int upgradeTypeIdx, float centerX, float centerY, float iconSize, const Vector4& themeColor) {

    auto drawLine = [&](const Vector2& a, const Vector2& b, float thickness, const Vector4& col) {
        if (iconLineCursor_ >= iconLinePool_.size()) return;
        auto& ln = iconLinePool_[iconLineCursor_++];
        ln->SetPoints(a, b);
        ln->SetThickness(thickness);
        ln->GetMaterialData()->color = col;
        ln->Update();
        ln->Draw(kWhiteTextureName, true);
    };
    auto drawCircle = [&](float cx, float cy, float r, const Vector4& col) {
        if (iconCircleCursor_ >= iconCirclePool_.size()) return;
        auto& cr = iconCirclePool_[iconCircleCursor_++];
        cr->SetRadius(r);
        cr->SetPosition({ cx - r, cy - r, kZero });
        cr->GetMaterialData()->color = col;
        cr->Update();
        cr->Draw(kWhiteTextureName, true);
    };
    auto drawRing = [&](float cx, float cy, float outerR, float innerR, const Vector4& col) {
        if (iconRingCursor_ >= iconRingPool_.size()) return;
        auto& rg = iconRingPool_[iconRingCursor_++];
        rg->SetRadii(outerR, (std::max)(kMinRingInnerRadius, innerR));
        rg->SetPosition({ cx - outerR, cy - outerR, kZero });
        rg->GetMaterialData()->color = col;
        rg->Update();
        rg->Draw(kWhiteTextureName, true);
    };
    auto drawRect = [&](float x, float y, float w, float h, const Vector4& col) {
        if (iconSpriteCursor_ >= iconSpritePool_.size()) return;
        auto& sp = iconSpritePool_[iconSpriteCursor_++];
        sp->SetPosition({ x, y, kZero });
        sp->SetSize(w, h);
        sp->GetMaterialData()->color = col;
        sp->Update();
        sp->Draw(kWhiteTextureName, true);
    };

    float r = iconSize * kIconRadiusRatio;
    float thick = (std::max)(kIconMinThickness, iconSize * kIconThicknessRatio);

    auto type = static_cast<PlayerUpgradeScript::UpgradeType>(upgradeTypeIdx);
    switch (type) {
    case PlayerUpgradeScript::UpgradeType::MultiShot: {
        constexpr float kBaseY = 0.72f;
        constexpr float kCenterTipY = 0.82f;
        constexpr float kSideX = 0.78f;
        constexpr float kSideTipY = 0.58f;
        constexpr float kCoreR = 0.22f;
        drawLine({ centerX, centerY + r * kBaseY }, { centerX, centerY - r * kCenterTipY }, thick, kHighlightWhite);
        drawLine({ centerX, centerY + r * kBaseY }, { centerX - r * kSideX, centerY - r * kSideTipY }, thick, themeColor);
        drawLine({ centerX, centerY + r * kBaseY }, { centerX + r * kSideX, centerY - r * kSideTipY }, thick, themeColor);
        drawCircle(centerX, centerY + r * kBaseY, r * kCoreR, kHighlightWhite);
        break;
    }

    case PlayerUpgradeScript::UpgradeType::PiercingLaser: {
        constexpr float kRingOuter = 0.62f;
        constexpr float kRingInner = 0.42f;
        constexpr float kBeamSpan = 0.92f;
        constexpr float kBeamThickMul = 1.1f;
        constexpr float kArrowBackX = 0.48f;
        constexpr float kArrowWingY = 0.36f;
        drawRing(centerX, centerY, r * kRingOuter, r * kRingInner, themeColor);
        drawLine({ centerX - r * kBeamSpan, centerY }, { centerX + r * kBeamSpan, centerY }, thick * kBeamThickMul, kHighlightWhite);
        drawLine({ centerX + r * kArrowBackX, centerY - r * kArrowWingY }, { centerX + r * kBeamSpan, centerY }, thick, themeColor);
        drawLine({ centerX + r * kArrowBackX, centerY + r * kArrowWingY }, { centerX + r * kBeamSpan, centerY }, thick, themeColor);
        break;
    }

    case PlayerUpgradeScript::UpgradeType::HighPower: {
        constexpr float kSpanX = 0.72f;
        constexpr float kOuterY = 0.68f;
        constexpr float kInnerY = 0.08f;
        constexpr float kThickMul = 1.15f;
        drawLine({ centerX - r * kSpanX, centerY + r * kInnerY }, { centerX, centerY - r * kOuterY }, thick * kThickMul, kHighlightWhite);
        drawLine({ centerX + r * kSpanX, centerY + r * kInnerY }, { centerX, centerY - r * kOuterY }, thick * kThickMul, kHighlightWhite);
        drawLine({ centerX - r * kSpanX, centerY + r * kOuterY }, { centerX, centerY - r * kInnerY }, thick * kThickMul, themeColor);
        drawLine({ centerX + r * kSpanX, centerY + r * kOuterY }, { centerX, centerY - r * kInnerY }, thick * kThickMul, themeColor);
        break;
    }

    case PlayerUpgradeScript::UpgradeType::RapidFire: {
        constexpr float kMidThickMul = 1.1f;
        constexpr float kL1StartX = -0.72f, kL1StartY = 0.15f, kL1EndX = 0.32f, kL1EndY = -0.72f;
        constexpr float kL2StartX = -0.46f, kL2StartY = 0.48f, kL2EndX = 0.62f, kL2EndY = -0.42f;
        constexpr float kL3StartX = -0.18f, kL3StartY = 0.78f, kL3EndX = 0.80f, kL3EndY = -0.06f;
        drawLine({ centerX + r * kL1StartX, centerY + r * kL1StartY }, { centerX + r * kL1EndX, centerY + r * kL1EndY }, thick, themeColor);
        drawLine({ centerX + r * kL2StartX, centerY + r * kL2StartY }, { centerX + r * kL2EndX, centerY + r * kL2EndY }, thick * kMidThickMul, kHighlightWhite);
        drawLine({ centerX + r * kL3StartX, centerY + r * kL3StartY }, { centerX + r * kL3EndX, centerY + r * kL3EndY }, thick, themeColor);
        break;
    }

    case PlayerUpgradeScript::UpgradeType::ExtendedMag: {
        constexpr float kBarWidthMul = 0.34f;
        constexpr float kBarHeightMul = 1.25f;
        constexpr float kBarGapMul = 0.54f;
        constexpr float kSideOffsetY = 0.42f;
        constexpr float kCenterOffsetY = 0.52f;
        float barW = r * kBarWidthMul;
        float barH = r * kBarHeightMul;
        float gap = r * kBarGapMul;
        drawRect(centerX - gap - barW * kHalf, centerY - barH * kSideOffsetY, barW, barH, themeColor);
        drawRect(centerX - barW * kHalf, centerY - barH * kCenterOffsetY, barW, barH, kHighlightWhite);
        drawRect(centerX + gap - barW * kHalf, centerY - barH * kSideOffsetY, barW, barH, themeColor);
        break;
    }

    case PlayerUpgradeScript::UpgradeType::QuickReload: {
        constexpr float kRingOuter = 0.74f;
        constexpr float kRingInner = 0.48f;
        constexpr float kTopX = 0.25f, kTopY = -0.76f;
        constexpr float kTipX = 0.80f, kTipY = -0.40f;
        constexpr float kLowX = 0.36f, kLowY = -0.14f;
        drawRing(centerX, centerY, r * kRingOuter, r * kRingInner, themeColor);
        drawLine({ centerX + r * kTopX, centerY + r * kTopY }, { centerX + r * kTipX, centerY + r * kTipY }, thick, kHighlightWhite);
        drawLine({ centerX + r * kTipX, centerY + r * kTipY }, { centerX + r * kLowX, centerY + r * kLowY }, thick, kHighlightWhite);
        break;
    }

    case PlayerUpgradeScript::UpgradeType::ArmorRepair: {
        constexpr float kArmWidthMul = 0.46f;
        constexpr float kArmLengthMul = 1.48f;
        constexpr float kInnerHalfW = 0.24f;
        constexpr float kInnerHalfL = 0.38f;
        constexpr float kInnerFullW = 0.48f;
        constexpr float kInnerFullL = 0.76f;
        float armW = r * kArmWidthMul;
        float armL = r * kArmLengthMul;
        drawRect(centerX - armW * kHalf, centerY - armL * kHalf, armW, armL, themeColor);
        drawRect(centerX - armL * kHalf, centerY - armW * kHalf, armL, armW, themeColor);
        drawRect(centerX - armW * kInnerHalfW, centerY - armL * kInnerHalfL, armW * kInnerFullW, armL * kInnerFullL, kHighlightWhite);
        drawRect(centerX - armL * kInnerHalfL, centerY - armW * kInnerHalfW, armL * kInnerFullL, armW * kInnerFullW, kHighlightWhite);
        break;
    }

    case PlayerUpgradeScript::UpgradeType::SoulVacuumBoost: {
        constexpr float kOuterRingO = 0.82f, kOuterRingI = 0.64f;
        constexpr float kInnerRingO = 0.46f, kInnerRingI = 0.32f;
        constexpr float kCoreR = 0.20f;
        constexpr float kRayOuter = 0.92f, kRayInner = 0.46f;
        constexpr float kRayThickMul = 0.8f;
        drawRing(centerX, centerY, r * kOuterRingO, r * kOuterRingI, themeColor);
        drawRing(centerX, centerY, r * kInnerRingO, r * kInnerRingI, kHighlightWhite);
        drawCircle(centerX, centerY, r * kCoreR, kHighlightWhite);
        drawLine({ centerX - r * kRayOuter, centerY }, { centerX - r * kRayInner, centerY }, thick * kRayThickMul, themeColor);
        drawLine({ centerX + r * kRayOuter, centerY }, { centerX + r * kRayInner, centerY }, thick * kRayThickMul, themeColor);
        drawLine({ centerX, centerY - r * kRayOuter }, { centerX, centerY - r * kRayInner }, thick * kRayThickMul, themeColor);
        drawLine({ centerX, centerY + r * kRayOuter }, { centerX, centerY + r * kRayInner }, thick * kRayThickMul, themeColor);
        break;
    }

    default:
        drawCircle(centerX, centerY, r * kHalf, themeColor);
        break;
    }
}

void UpgradeHudScript::RenderExpAndBuffBarDirectX() {
    if (!playerUpgradeScript_) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);

    int curExp = playerUpgradeScript_->GetCurrentExp();
    int nextExp = playerUpgradeScript_->GetExpToNextLevel();
    float expRatio = (nextExp > 0) ? std::clamp(static_cast<float>(curExp) / static_cast<float>(nextExp), kZero, kOne) : kZero;
    if (isChoosing_) {
        expRatio = kOne;
    }

    // 1. 画面最上部 フルワイド EXP ゲージバー
    if (expBarBgSprite_) {
        expBarBgSprite_->SetPosition({ kZero, kZero, kZero });
        expBarBgSprite_->SetSize(kRenderWidth, kTopExpBarHeight);
        expBarBgSprite_->GetMaterialData()->color = kExpTrackColor;
        expBarBgSprite_->Update();
        expBarBgSprite_->Draw(kWhiteTextureName, true);
    }
    float fillW = kRenderWidth * expRatio;
    if (expBarFillSprite_ && fillW > kExpFillMinPixelWidth) {
        Vector4 barColor = (expRatio >= kExpGoldThresholdRatio || isChoosing_) ? kExpFillGold : kExpFillCyan;
        expBarFillSprite_->SetPosition({ kZero, kZero, kZero });
        expBarFillSprite_->SetSize(fillW, kTopExpBarHeight);
        expBarFillSprite_->GetMaterialData()->color = barColor;
        expBarFillSprite_->Update();
        expBarFillSprite_->Draw(kWhiteTextureName, true);
    }
    if (expBarBottomLine_) {
        expBarBottomLine_->SetPoints({ kZero, kTopExpBarHeight }, { kRenderWidth, kTopExpBarHeight });
        expBarBottomLine_->GetMaterialData()->color = kExpBottomLineColor;
        expBarBottomLine_->Update();
        expBarBottomLine_->Draw(kWhiteTextureName, true);
    }

    // 2. 画面上部・左: LVバッジ
    if (lvBadgeBgSprite_) {
        lvBadgeBgSprite_->SetPosition({ kLvBadgeX, kLvBadgeY, kZero });
        lvBadgeBgSprite_->SetSize(kLvBadgeWidth, kLvBadgeHeight);
        lvBadgeBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
        lvBadgeBgSprite_->Update();
        lvBadgeBgSprite_->Draw(kWhiteTextureName, true);
    }
    lvBadgeBorders_[0]->SetPoints({ kLvBadgeX, kLvBadgeY }, { kLvBadgeX + kLvBadgeWidth, kLvBadgeY });
    lvBadgeBorders_[1]->SetPoints({ kLvBadgeX, kLvBadgeY + kLvBadgeHeight }, { kLvBadgeX + kLvBadgeWidth, kLvBadgeY + kLvBadgeHeight });
    lvBadgeBorders_[2]->SetPoints({ kLvBadgeX, kLvBadgeY }, { kLvBadgeX, kLvBadgeY + kLvBadgeHeight });
    lvBadgeBorders_[3]->SetPoints({ kLvBadgeX + kLvBadgeWidth, kLvBadgeY }, { kLvBadgeX + kLvBadgeWidth, kLvBadgeY + kLvBadgeHeight });
    for (int i = 0; i < kBorderCount; ++i) {
        lvBadgeBorders_[i]->GetMaterialData()->color = kLvGoldBorder;
        lvBadgeBorders_[i]->Update();
        lvBadgeBorders_[i]->Draw(kWhiteTextureName, true);
    }

    char lvBuf[kSmallBufSize];
    snprintf(lvBuf, sizeof(lvBuf), "LV.%d", playerUpgradeScript_->GetPlayerLevel());
    if (lvBadgeTextGen_ && lvBadgeTextObj_) {
        lvBadgeTextGen_->Generate(lvBuf, kUiFontName, kLvFontSize, kFontWeightMedium, true, false, false);
        float tw = static_cast<float>(lvBadgeTextGen_->GetWidth());
        float th = static_cast<float>(lvBadgeTextGen_->GetHeight());
        float textAreaH = kLvBadgeHeight - kLvBadgeGaugeHeight - kLvBadgeGaugeBottomPad - kLvTextBottomMargin;
        lvBadgeTextObj_->SetSize(tw, th);
        lvBadgeTextObj_->SetPosition({ kLvBadgeX + (kLvBadgeWidth - tw) * kHalf, kLvBadgeY + (textAreaH - th) * kHalf, kZero });
        lvBadgeTextObj_->SetColor(kExpFillGold);
        lvBadgeTextObj_->Update();
        lvBadgeTextObj_->Draw(lvBadgeTextGen_->GetGpuHandle(), true);
    }

    float miniBarX = kLvBadgeX + kLvBadgeGaugePadX;
    float miniBarY = kLvBadgeY + kLvBadgeHeight - kLvBadgeGaugeBottomPad - kLvBadgeGaugeHeight;
    float miniBarFullW = kLvBadgeWidth - kLvBadgeGaugePadX * kDouble;
    if (lvExpBarBgSprite_) {
        lvExpBarBgSprite_->SetPosition({ miniBarX, miniBarY, kZero });
        lvExpBarBgSprite_->SetSize(miniBarFullW, kLvBadgeGaugeHeight);
        lvExpBarBgSprite_->GetMaterialData()->color = kExpTrackColor;
        lvExpBarBgSprite_->Update();
        lvExpBarBgSprite_->Draw(kWhiteTextureName, true);
    }
    float miniBarFillW = miniBarFullW * expRatio;
    if (lvExpBarFillSprite_ && miniBarFillW > kMiniExpFillMinPixelWidth) {
        Vector4 miniFillColor = (expRatio >= kExpGoldThresholdRatio || isChoosing_) ? kExpFillGold : kExpFillCyan;
        lvExpBarFillSprite_->SetPosition({ miniBarX, miniBarY, kZero });
        lvExpBarFillSprite_->SetSize(miniBarFillW, kLvBadgeGaugeHeight);
        lvExpBarFillSprite_->GetMaterialData()->color = miniFillColor;
        lvExpBarFillSprite_->Update();
        lvExpBarFillSprite_->Draw(kWhiteTextureName, true);
    }

    // 3. 画面上部・左: 所持バフアイコンバー（最大8スロット横並び）
    const auto& ownedOrder = playerUpgradeScript_->GetOwnedUpgradeOrder();
    int ownedCount = static_cast<int>(ownedOrder.size());
    int displaySlots = (std::min)(kMaxBuffIconSlots, (std::max)(kMinVisibleBuffSlots, ownedCount));

    for (int s = 0; s < displaySlots; ++s) {
        float slotX = kBuffBarStartX + static_cast<float>(s) * (kBuffSlotWidth + kBuffSlotGap);
        float slotY = kLvBadgeY;
        bool hasBuff = (s < ownedCount);

        Vector4 bgCol = kSlotEmptyBg;
        Vector4 edgeCol = kSlotEmptyEdge;
        PlayerUpgradeScript::UpgradeCardInfo info{};

        if (hasBuff) {
            info = playerUpgradeScript_->GetUpgradeCardInfo(ownedOrder[s]);
            bgCol = kSlotOwnedBg;
            edgeCol = info.themeColor;
        }

        if (buffSlotBgSprites_[s]) {
            buffSlotBgSprites_[s]->SetPosition({ slotX, slotY, kZero });
            buffSlotBgSprites_[s]->SetSize(kBuffSlotWidth, kBuffSlotHeight);
            buffSlotBgSprites_[s]->GetMaterialData()->color = bgCol;
            buffSlotBgSprites_[s]->Update();
            buffSlotBgSprites_[s]->Draw(kWhiteTextureName, true);
        }

        buffSlotBorders_[s][0]->SetPoints({ slotX, slotY }, { slotX + kBuffSlotWidth, slotY });
        buffSlotBorders_[s][1]->SetPoints({ slotX, slotY + kBuffSlotHeight }, { slotX + kBuffSlotWidth, slotY + kBuffSlotHeight });
        buffSlotBorders_[s][2]->SetPoints({ slotX, slotY }, { slotX, slotY + kBuffSlotHeight });
        buffSlotBorders_[s][3]->SetPoints({ slotX + kBuffSlotWidth, slotY }, { slotX + kBuffSlotWidth, slotY + kBuffSlotHeight });
        for (int b = 0; b < kBorderCount; ++b) {
            buffSlotBorders_[s][b]->GetMaterialData()->color = edgeCol;
            buffSlotBorders_[s][b]->Update();
            buffSlotBorders_[s][b]->Draw(kWhiteTextureName, true);
        }

        if (hasBuff) {
            float iconCenterX = slotX + kBuffSlotWidth * kHalf;
            float iconCenterY = slotY + kSlotIconCenterOffsetY;
            DrawUpgradeIconDirectX(static_cast<int>(info.type), iconCenterX, iconCenterY, kSlotIconSize, info.themeColor);

            char slotLvBuf[kSmallBufSize];
            bool isMax = (info.currentLevel >= info.maxLevel);
            if (isMax) {
                snprintf(slotLvBuf, sizeof(slotLvBuf), "MAX");
            } else {
                snprintf(slotLvBuf, sizeof(slotLvBuf), "Lv%d", info.currentLevel);
            }
            if (buffSlotLvTextGens_[s] && buffSlotLvTextObjs_[s]) {
                buffSlotLvTextGens_[s]->Generate(slotLvBuf, kMonoFontName, kSlotLvFontSize, kFontWeightMedium, true, false, false);
                float tw = static_cast<float>(buffSlotLvTextGens_[s]->GetWidth());
                float th = static_cast<float>(buffSlotLvTextGens_[s]->GetHeight());
                buffSlotLvTextObjs_[s]->SetSize(tw, th);
                buffSlotLvTextObjs_[s]->SetPosition({ slotX + (kBuffSlotWidth - tw) * kHalf, slotY + kBuffSlotHeight - th - kSlotLvBottomPad, kZero });
                buffSlotLvTextObjs_[s]->SetColor(isMax ? kExpFillGold : kSlotLvNormalColor);
                buffSlotLvTextObjs_[s]->Update();
                buffSlotLvTextObjs_[s]->Draw(buffSlotLvTextGens_[s]->GetGpuHandle(), true);
            }
        }
    }

    // 4. 画面上部・右: 霊魂カウント ＆ 武器スペック要約パネル
    float statsX = kRenderWidth - kStatsPanelMarginRight - kStatsPanelWidth;
    float statsY = kLvBadgeY;

    if (statsPanelBgSprite_) {
        statsPanelBgSprite_->SetPosition({ statsX, statsY, kZero });
        statsPanelBgSprite_->SetSize(kStatsPanelWidth, kStatsPanelHeight);
        statsPanelBgSprite_->GetMaterialData()->color = kDxPanelBgColor;
        statsPanelBgSprite_->Update();
        statsPanelBgSprite_->Draw(kWhiteTextureName, true);
    }
    statsPanelBorders_[0]->SetPoints({ statsX, statsY }, { statsX + kStatsPanelWidth, statsY });
    statsPanelBorders_[1]->SetPoints({ statsX, statsY + kStatsPanelHeight }, { statsX + kStatsPanelWidth, statsY + kStatsPanelHeight });
    statsPanelBorders_[2]->SetPoints({ statsX, statsY }, { statsX, statsY + kStatsPanelHeight });
    statsPanelBorders_[3]->SetPoints({ statsX + kStatsPanelWidth, statsY }, { statsX + kStatsPanelWidth, statsY + kStatsPanelHeight });
    for (int i = 0; i < kBorderCount; ++i) {
        statsPanelBorders_[i]->GetMaterialData()->color = kDxPanelBorderColor;
        statsPanelBorders_[i]->Update();
        statsPanelBorders_[i]->Draw(kWhiteTextureName, true);
    }

    char statsBuf[kStatsBufSize];
    int absorbedCount = playerGhostVacuumScript_ ? playerGhostVacuumScript_->GetAbsorbedGhostCount() : 0;
    snprintf(statsBuf, sizeof(statsBuf), "SOULS:%d | DMG:%d  x%d  PRC:%d",
        absorbedCount,
        playerUpgradeScript_->GetBulletDamage(),
        playerUpgradeScript_->GetMultiShotCount(),
        playerUpgradeScript_->GetBulletPierceCount());

    if (statsPanelTextGen_ && statsPanelTextObj_) {
        statsPanelTextGen_->Generate(statsBuf, kMonoFontName, kStatsFontSize, kFontWeightMedium, true, false, false);
        float tw = static_cast<float>(statsPanelTextGen_->GetWidth());
        float th = static_cast<float>(statsPanelTextGen_->GetHeight());
        statsPanelTextObj_->SetSize(tw, th);
        statsPanelTextObj_->SetPosition({ statsX + (kStatsPanelWidth - tw) * kHalf, statsY + (kStatsPanelHeight - th) * kHalf, kZero });
        statsPanelTextObj_->SetColor(kDxTextColor);
        statsPanelTextObj_->Update();
        statsPanelTextObj_->Draw(statsPanelTextGen_->GetGpuHandle(), true);
    }
}

void UpgradeHudScript::RenderLevelUpChoiceDirectX() {
    if (!playerUpgradeScript_ || currentUpgradeChoices_.empty()) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    // 1. 全画面ダークオーバーレイ
    if (levelUpDimSprite_) {
        levelUpDimSprite_->SetPosition({ kZero, kZero, kZero });
        levelUpDimSprite_->SetSize(kRenderWidth, kRenderHeight);
        levelUpDimSprite_->GetMaterialData()->color = kDimColor;
        levelUpDimSprite_->Update();
        levelUpDimSprite_->Draw(kWhiteTextureName, true);
    }

    // 2. 上部「★ LEVEL UP!! ★」見出しパネル
    float headerX = (kRenderWidth - kLevelUpHeaderWidth) * kHalf;
    float headerY = kLevelUpHeaderY;
    if (levelUpHeaderBgSprite_) {
        levelUpHeaderBgSprite_->SetPosition({ headerX, headerY, kZero });
        levelUpHeaderBgSprite_->SetSize(kLevelUpHeaderWidth, kLevelUpHeaderHeight);
        levelUpHeaderBgSprite_->GetMaterialData()->color = kHeaderBgColor;
        levelUpHeaderBgSprite_->Update();
        levelUpHeaderBgSprite_->Draw(kWhiteTextureName, true);
    }
    levelUpHeaderBorders_[0]->SetPoints({ headerX, headerY }, { headerX + kLevelUpHeaderWidth, headerY });
    levelUpHeaderBorders_[1]->SetPoints({ headerX, headerY + kLevelUpHeaderHeight }, { headerX + kLevelUpHeaderWidth, headerY + kLevelUpHeaderHeight });
    levelUpHeaderBorders_[2]->SetPoints({ headerX, headerY }, { headerX, headerY + kLevelUpHeaderHeight });
    levelUpHeaderBorders_[3]->SetPoints({ headerX + kLevelUpHeaderWidth, headerY }, { headerX + kLevelUpHeaderWidth, headerY + kLevelUpHeaderHeight });
    for (int i = 0; i < kBorderCount; ++i) {
        levelUpHeaderBorders_[i]->GetMaterialData()->color = kHeaderGoldColor;
        levelUpHeaderBorders_[i]->Update();
        levelUpHeaderBorders_[i]->Draw(kWhiteTextureName, true);
    }

    char headBuf[kMediumBufSize];
    snprintf(headBuf, sizeof(headBuf), "★ LEVEL UP!!  LV.%d ★", playerUpgradeScript_->GetPlayerLevel());
    float headerCursorY = headerY + kHeaderTopPad;
    if (levelUpHeaderTextGen_ && levelUpHeaderTextObj_) {
        levelUpHeaderTextGen_->Generate(headBuf, kUiFontName, kHeadFontSize, kFontWeightMedium, true, false, false);
        float tw = static_cast<float>(levelUpHeaderTextGen_->GetWidth());
        float th = static_cast<float>(levelUpHeaderTextGen_->GetHeight());
        levelUpHeaderTextObj_->SetSize(tw, th);
        levelUpHeaderTextObj_->SetPosition({ headerX + (kLevelUpHeaderWidth - tw) * kHalf, headerCursorY, kZero });
        levelUpHeaderTextObj_->SetColor(kHeaderGoldColor);
        levelUpHeaderTextObj_->Update();
        levelUpHeaderTextObj_->Draw(levelUpHeaderTextGen_->GetGpuHandle(), true);
        headerCursorY += th + kHeaderLineGap;
    }

    if (levelUpSubTextGen_ && levelUpSubTextObj_) {
        levelUpSubTextGen_->Generate("強化を1つ選択してください  [ クリック または 1 / 2 / 3 キー ]", kUiFontName, kSubFontSize, kFontWeightMedium, true, false, false);
        float tw = static_cast<float>(levelUpSubTextGen_->GetWidth());
        float th = static_cast<float>(levelUpSubTextGen_->GetHeight());
        levelUpSubTextObj_->SetSize(tw, th);
        levelUpSubTextObj_->SetPosition({ headerX + (kLevelUpHeaderWidth - tw) * kHalf, headerCursorY, kZero });
        levelUpSubTextObj_->SetColor(kDescTextColor);
        levelUpSubTextObj_->Update();
        levelUpSubTextObj_->Draw(levelUpSubTextGen_->GetGpuHandle(), true);
    }

    // 3. 画面中央の3択強化カード横並び描画
    int cardCount = static_cast<int>(currentUpgradeChoices_.size());
    float totalRowWidth = static_cast<float>(cardCount) * kChoiceCardWidth +
                          static_cast<float>((std::max)(0, cardCount - 1)) * kChoiceCardGap;
    float startX = (kRenderWidth - totalRowWidth) * kHalf;

    for (int i = 0; i < cardCount && i < kLevelUpCardCount; ++i) {
        auto type = static_cast<PlayerUpgradeScript::UpgradeType>(currentUpgradeChoices_[i]);
        auto info = playerUpgradeScript_->GetUpgradeCardInfo(type);
        bool isHovered = (i == hoveredCardIndex_);

        float cardX = startX + static_cast<float>(i) * (kChoiceCardWidth + kChoiceCardGap);
        float cardY = kChoiceCardBaseY - (isHovered ? kChoiceCardHoverLiftY : kZero);

        if (choiceCardBgSprites_[i]) {
            choiceCardBgSprites_[i]->SetPosition({ cardX, cardY, kZero });
            choiceCardBgSprites_[i]->SetSize(kChoiceCardWidth, kChoiceCardHeight);
            choiceCardBgSprites_[i]->GetMaterialData()->color = isHovered ? kCardBgHover : kCardBgNormal;
            choiceCardBgSprites_[i]->Update();
            choiceCardBgSprites_[i]->Draw(kWhiteTextureName, true);
        }

        if (choiceCardTopBandSprites_[i]) {
            Vector4 bandCol = info.themeColor;
            bandCol.w = isHovered ? kCardBandAlphaHover : kCardBandAlphaNormal;
            choiceCardTopBandSprites_[i]->SetPosition({ cardX, cardY, kZero });
            choiceCardTopBandSprites_[i]->SetSize(kChoiceCardWidth, kChoiceCardBandHeight);
            choiceCardTopBandSprites_[i]->GetMaterialData()->color = bandCol;
            choiceCardTopBandSprites_[i]->Update();
            choiceCardTopBandSprites_[i]->Draw(kWhiteTextureName, true);
        }

        if (choiceCardCatTextGens_[i] && choiceCardCatTextObjs_[i]) {
            choiceCardCatTextGens_[i]->Generate(info.categoryLabel, kUiFontName, kCatFontSize, kFontWeightMedium, true, false, false);
            float tw = static_cast<float>(choiceCardCatTextGens_[i]->GetWidth());
            float th = static_cast<float>(choiceCardCatTextGens_[i]->GetHeight());
            choiceCardCatTextObjs_[i]->SetSize(tw, th);
            choiceCardCatTextObjs_[i]->SetPosition({ cardX + (kChoiceCardWidth - tw) * kHalf, cardY + (kChoiceCardBandHeight - th) * kHalf, kZero });
            choiceCardCatTextObjs_[i]->SetColor(kDarkInkColor);
            choiceCardCatTextObjs_[i]->Update();
            choiceCardCatTextObjs_[i]->Draw(choiceCardCatTextGens_[i]->GetGpuHandle(), true);
        }

        Vector4 cardBorderCol = isHovered ? kPureWhite : info.themeColor;
        choiceCardBorders_[i][0]->SetPoints({ cardX, cardY }, { cardX + kChoiceCardWidth, cardY });
        choiceCardBorders_[i][1]->SetPoints({ cardX, cardY + kChoiceCardHeight }, { cardX + kChoiceCardWidth, cardY + kChoiceCardHeight });
        choiceCardBorders_[i][2]->SetPoints({ cardX, cardY }, { cardX, cardY + kChoiceCardHeight });
        choiceCardBorders_[i][3]->SetPoints({ cardX + kChoiceCardWidth, cardY }, { cardX + kChoiceCardWidth, cardY + kChoiceCardHeight });
        for (int b = 0; b < kBorderCount; ++b) {
            choiceCardBorders_[i][b]->SetThickness(isHovered ? kCardBorderThicknessHover : kCardBorderThicknessNormal);
            choiceCardBorders_[i][b]->GetMaterialData()->color = cardBorderCol;
            choiceCardBorders_[i][b]->Update();
            choiceCardBorders_[i][b]->Draw(kWhiteTextureName, true);
        }

        float iconBoxX = cardX + (kChoiceCardWidth - kChoiceCardIconBoxSize) * kHalf;
        float iconBoxY = cardY + kChoiceCardBandHeight + kIconBoxTopGap;
        if (choiceCardIconBoxSprites_[i]) {
            choiceCardIconBoxSprites_[i]->SetPosition({ iconBoxX, iconBoxY, kZero });
            choiceCardIconBoxSprites_[i]->SetSize(kChoiceCardIconBoxSize, kChoiceCardIconBoxSize);
            choiceCardIconBoxSprites_[i]->GetMaterialData()->color = kIconBoxBg;
            choiceCardIconBoxSprites_[i]->Update();
            choiceCardIconBoxSprites_[i]->Draw(kWhiteTextureName, true);
        }
        choiceCardIconBoxBorders_[i][0]->SetPoints({ iconBoxX, iconBoxY }, { iconBoxX + kChoiceCardIconBoxSize, iconBoxY });
        choiceCardIconBoxBorders_[i][1]->SetPoints({ iconBoxX, iconBoxY + kChoiceCardIconBoxSize }, { iconBoxX + kChoiceCardIconBoxSize, iconBoxY + kChoiceCardIconBoxSize });
        choiceCardIconBoxBorders_[i][2]->SetPoints({ iconBoxX, iconBoxY }, { iconBoxX, iconBoxY + kChoiceCardIconBoxSize });
        choiceCardIconBoxBorders_[i][3]->SetPoints({ iconBoxX + kChoiceCardIconBoxSize, iconBoxY }, { iconBoxX + kChoiceCardIconBoxSize, iconBoxY + kChoiceCardIconBoxSize });
        for (int b = 0; b < kBorderCount; ++b) {
            choiceCardIconBoxBorders_[i][b]->GetMaterialData()->color = info.themeColor;
            choiceCardIconBoxBorders_[i][b]->Update();
            choiceCardIconBoxBorders_[i][b]->Draw(kWhiteTextureName, true);
        }

        DrawUpgradeIconDirectX(
            static_cast<int>(info.type),
            iconBoxX + kChoiceCardIconBoxSize * kHalf,
            iconBoxY + kChoiceCardIconBoxSize * kHalf,
            kLargeIconSize,
            info.themeColor);

        float cursorY = iconBoxY + kChoiceCardIconBoxSize + kCardTextTopGap;

        if (choiceCardTitleTextGens_[i] && choiceCardTitleTextObjs_[i]) {
            choiceCardTitleTextGens_[i]->Generate(info.title, kUiFontName, kTitleFontSize, kFontWeightMedium, true, false, false);
            float tw = static_cast<float>(choiceCardTitleTextGens_[i]->GetWidth());
            float th = static_cast<float>(choiceCardTitleTextGens_[i]->GetHeight());
            choiceCardTitleTextObjs_[i]->SetSize(tw, th);
            choiceCardTitleTextObjs_[i]->SetPosition({ cardX + (kChoiceCardWidth - tw) * kHalf, cursorY, kZero });
            choiceCardTitleTextObjs_[i]->SetColor(kPureWhite);
            choiceCardTitleTextObjs_[i]->Update();
            choiceCardTitleTextObjs_[i]->Draw(choiceCardTitleTextGens_[i]->GetGpuHandle(), true);
            cursorY += th + kTitleBottomGap;
        }

        char cardLvBuf[kMediumBufSize];
        if (info.currentLevel == 0) {
            snprintf(cardLvBuf, sizeof(cardLvBuf), "NEW!  (Lv.1 / %d)", info.maxLevel);
        } else if (info.currentLevel < info.maxLevel) {
            snprintf(cardLvBuf, sizeof(cardLvBuf), "Lv.%d  ->  Lv.%d", info.currentLevel, info.currentLevel + 1);
        } else {
            snprintf(cardLvBuf, sizeof(cardLvBuf), "BONUS! (MAX強化)");
        }
        if (choiceCardLvTextGens_[i] && choiceCardLvTextObjs_[i]) {
            choiceCardLvTextGens_[i]->Generate(cardLvBuf, kMonoFontName, kCardLvFontSize, kFontWeightMedium, true, false, false);
            float tw = static_cast<float>(choiceCardLvTextGens_[i]->GetWidth());
            float th = static_cast<float>(choiceCardLvTextGens_[i]->GetHeight());
            choiceCardLvTextObjs_[i]->SetSize(tw, th);
            choiceCardLvTextObjs_[i]->SetPosition({ cardX + (kChoiceCardWidth - tw) * kHalf, cursorY, kZero });
            choiceCardLvTextObjs_[i]->SetColor(info.themeColor);
            choiceCardLvTextObjs_[i]->Update();
            choiceCardLvTextObjs_[i]->Draw(choiceCardLvTextGens_[i]->GetGpuHandle(), true);
            cursorY += th + kCardLvBottomGap;
        }

        std::string descLine1 = info.description;
        std::string descLine2;
        size_t nlPos = info.description.find('\n');
        if (nlPos != std::string::npos) {
            descLine1 = info.description.substr(0, nlPos);
            descLine2 = info.description.substr(nlPos + 1);
        }

        if (choiceCardDesc1TextGens_[i] && choiceCardDesc1TextObjs_[i] && !descLine1.empty()) {
            choiceCardDesc1TextGens_[i]->Generate(descLine1, kUiFontName, kDescFontSize, kFontWeightMedium, true, false, false);
            float tw = static_cast<float>(choiceCardDesc1TextGens_[i]->GetWidth());
            float th = static_cast<float>(choiceCardDesc1TextGens_[i]->GetHeight());
            choiceCardDesc1TextObjs_[i]->SetSize(tw, th);
            choiceCardDesc1TextObjs_[i]->SetPosition({ cardX + (kChoiceCardWidth - tw) * kHalf, cursorY, kZero });
            choiceCardDesc1TextObjs_[i]->SetColor(kDescTextColor);
            choiceCardDesc1TextObjs_[i]->Update();
            choiceCardDesc1TextObjs_[i]->Draw(choiceCardDesc1TextGens_[i]->GetGpuHandle(), true);
            cursorY += th + kDescLineGap;
        }
        if (choiceCardDesc2TextGens_[i] && choiceCardDesc2TextObjs_[i] && !descLine2.empty()) {
            choiceCardDesc2TextGens_[i]->Generate(descLine2, kUiFontName, kDescFontSize, kFontWeightMedium, false, false, false);
            float tw = static_cast<float>(choiceCardDesc2TextGens_[i]->GetWidth());
            float th = static_cast<float>(choiceCardDesc2TextGens_[i]->GetHeight());
            choiceCardDesc2TextObjs_[i]->SetSize(tw, th);
            choiceCardDesc2TextObjs_[i]->SetPosition({ cardX + (kChoiceCardWidth - tw) * kHalf, cursorY, kZero });
            choiceCardDesc2TextObjs_[i]->SetColor(kDxSubTextColor);
            choiceCardDesc2TextObjs_[i]->Update();
            choiceCardDesc2TextObjs_[i]->Draw(choiceCardDesc2TextGens_[i]->GetGpuHandle(), true);
        }

        float btnX = cardX + kBtnMarginX;
        float btnW = kChoiceCardWidth - kBtnMarginX * kDouble;
        float btnY = cardY + kChoiceCardHeight - kChoiceCardBtnHeight - kBtnBottomPad;
        if (choiceCardBtnSprites_[i]) {
            Vector4 btnCol = info.themeColor;
            btnCol.w = isHovered ? kBtnAlphaHover : kBtnAlphaNormal;
            choiceCardBtnSprites_[i]->SetPosition({ btnX, btnY, kZero });
            choiceCardBtnSprites_[i]->SetSize(btnW, kChoiceCardBtnHeight);
            choiceCardBtnSprites_[i]->GetMaterialData()->color = btnCol;
            choiceCardBtnSprites_[i]->Update();
            choiceCardBtnSprites_[i]->Draw(kWhiteTextureName, true);
        }

        char keyBuf[kSmallBufSize];
        snprintf(keyBuf, sizeof(keyBuf), "[ %d ] この強化を選択", i + 1);
        if (choiceCardKeyTextGens_[i] && choiceCardKeyTextObjs_[i]) {
            choiceCardKeyTextGens_[i]->Generate(keyBuf, kUiFontName, kBtnFontSize, kFontWeightMedium, true, false, false);
            float tw = static_cast<float>(choiceCardKeyTextGens_[i]->GetWidth());
            float th = static_cast<float>(choiceCardKeyTextGens_[i]->GetHeight());
            choiceCardKeyTextObjs_[i]->SetSize(tw, th);
            choiceCardKeyTextObjs_[i]->SetPosition({ btnX + (btnW - tw) * kHalf, btnY + (kChoiceCardBtnHeight - th) * kHalf, kZero });
            choiceCardKeyTextObjs_[i]->SetColor(isHovered ? kDarkInkColor : kHighlightWhite);
            choiceCardKeyTextObjs_[i]->Update();
            choiceCardKeyTextObjs_[i]->Draw(choiceCardKeyTextGens_[i]->GetGpuHandle(), true);
        }
    }
}
