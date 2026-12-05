#include "Scripts/Director/UpgradeHudScript.h"
#include "Scripts/Director/Hud2DUtils.h"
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
#include "Editor/Viewport/GameViewWindow.h"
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

REGISTER_SCRIPT(UpgradeHudScript)

namespace {
    constexpr float kZero = 0.0f;
    constexpr float kHalf = 0.5f;
    constexpr float kOne = 1.0f;
    constexpr float kDouble = 2.0f;
    constexpr float kAnimStep = 1.0f / 60.0f;
    constexpr float kInvalidMouseCoord = -1.0f;
    constexpr int kLeftMouseButton = 0;
    constexpr int kTextAlignLeft = 0;
    constexpr int kTextAlignCenter = 1;

    // SE・フラッシュ演出定数
    constexpr float kLevelUpSeVolume = 0.72f;
    constexpr float kConfirmFlashAlpha = 0.28f;
    constexpr float kConfirmSeVolume = 0.70f;

    // 共通カラー定数（CombatHudScript と統一した暗闇背景向け高コントラスト配色）
    constexpr Vector4 kDxPanelBgColor = { 10.0f / 255.0f, 15.0f / 255.0f, 24.0f / 255.0f, 224.0f / 255.0f };
    constexpr Vector4 kDxPanelBorderColor = { 55.0f / 255.0f, 185.0f / 255.0f, 245.0f / 255.0f, 210.0f / 255.0f };
    constexpr Vector4 kDxTextColor = { 235.0f / 255.0f, 246.0f / 255.0f, 255.0f / 255.0f, 1.0f };
    constexpr Vector4 kDxSubTextColor = { 160.0f / 255.0f, 192.0f / 255.0f, 218.0f / 255.0f, 1.0f };
    constexpr Vector4 kPureWhite = { 1.0f, 1.0f, 1.0f, 1.0f };
    constexpr Vector4 kHighlightWhite = { 1.0f, 1.0f, 1.0f, 0.95f };
    constexpr Vector4 kDarkInkColor = { 0.04f, 0.06f, 0.10f, 1.0f };

    // EXPバー＆バフスロット＆右上ステータス用定数
    constexpr Vector4 kExpTrackColor = { 8.0f / 255.0f, 12.0f / 255.0f, 18.0f / 255.0f, 0.92f };
    constexpr Vector4 kExpFillCyan = { 0.28f, 0.90f, 1.00f, 0.96f };
    constexpr Vector4 kExpFillGold = { 1.00f, 0.85f, 0.24f, 1.00f };
    constexpr Vector4 kExpPanelBorderCyan = { 55.0f / 255.0f, 185.0f / 255.0f, 245.0f / 255.0f, 210.0f / 255.0f };
    constexpr Vector4 kLvGoldBorder = { 1.00f, 0.82f, 0.24f, 0.95f };
    constexpr Vector4 kSoulHighlightColor = { 0.42f, 0.96f, 1.00f, 1.0f };
    constexpr Vector4 kSlotOwnedBg = { 12.0f / 255.0f, 18.0f / 255.0f, 30.0f / 255.0f, 0.90f };
    constexpr Vector4 kSlotLvNormalColor = { 0.94f, 0.98f, 1.0f, 1.0f };
    constexpr float kExpGoldThresholdRatio = 0.85f;
    constexpr float kExpFillMinPixelWidth = 1.0f;
    constexpr float kExpPanelBorderThickness = 1.5f;
    constexpr float kStatsBorderThickness = 1.5f;
    constexpr float kBuffSlotBorderThickness = 1.5f;
    constexpr float kExpTextAreaTopPad = 3.0f;
    constexpr float kExpTextToBarGap = 2.0f;
    constexpr float kLvFontSize = 12.0f;
    constexpr float kExpValueFontSize = 11.5f;
    constexpr float kSlotIconSize = 24.0f;
    constexpr float kSlotIconCenterOffsetY = 17.0f;
    constexpr float kSlotLvFontSize = 9.0f;
    constexpr float kSlotLvBottomPad = 2.0f;
    constexpr float kStatsSoulFontSize = 13.5f;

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
    constexpr int kPopupBufSize = 128;

    constexpr const char* kUiFontName = "Yu Gothic UI";
    constexpr const char* kMonoFontName = "Consolas";
    constexpr const char* kWhiteTextureName = "white";
    constexpr const char* kPlayerObjectName = "Player";
}

UpgradeHudScript::UpgradeHudScript()
    : ScriptComponent("UpgradeHudScript") {
}

UpgradeHudScript::~UpgradeHudScript() {
    if (sInstance_ == this) {
        sInstance_ = nullptr;
    }
    if (!GameObject::IsBatchGpuFlushed()) {
        if (auto engine = EngineResource::GetEngine()) {
            if (auto dxCommon = engine->GetDxCommon()) {
                dxCommon->FlushGPU();
            }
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
        if (!phaseCtrl_) {
            phaseCtrl_ = scene->GetDirector()->GetScript<GamePhaseControllerScript>();
        }
        if (!countdownDirector_) {
            countdownDirector_ = scene->GetDirector()->GetScript<CountdownDirectorScript>();
        }
        if (!combatHud_) {
            combatHud_ = scene->GetDirector()->GetScript<CombatHudScript>();
        }
    }

    if (scene && (!playerUpgradeScript_ || !playerGhostVacuumScript_)) {
        for (const auto& obj : scene->GetGameObjects()) {
            if (obj && (obj->GetName() == kPlayerObjectName || obj->GetComponent<PlayerControllerScript>())) {
                if (!playerUpgradeScript_) {
                    playerUpgradeScript_ = obj->GetComponent<PlayerUpgradeScript>();
                }
                if (!playerGhostVacuumScript_) {
                    playerGhostVacuumScript_ = obj->GetComponent<PlayerGhostVacuumScript>();
                }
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

    expPanelBgSprite_ = Hud2DUtils::CreateSprite();
    expBarBgSprite_ = Hud2DUtils::CreateSprite();
    expBarFillSprite_ = Hud2DUtils::CreateSprite();
    expLvTextObj_ = Hud2DUtils::CreateText();
    expLvTextGen_ = std::make_unique<TextTextureGenerator>();
    expValueTextObj_ = Hud2DUtils::CreateText();
    expValueTextGen_ = std::make_unique<TextTextureGenerator>();

    statsPanelBgSprite_ = Hud2DUtils::CreateSprite();
    statsSoulTextObj_ = Hud2DUtils::CreateText();
    statsSoulTextGen_ = std::make_unique<TextTextureGenerator>();

    Hud2DUtils::InitBorders(expPanelBorders_, kExpPanelBorderThickness);
    Hud2DUtils::InitBorders(statsPanelBorders_, kStatsBorderThickness);
    Hud2DUtils::InitBorders(levelUpHeaderBorders_, kHeaderBorderThickness);

    for (int s = 0; s < kMaxBuffIconSlots; ++s) {
        buffSlotBgSprites_[s] = Hud2DUtils::CreateSprite();
        Hud2DUtils::InitBorders(buffSlotBorders_[s], kBuffSlotBorderThickness);
        buffSlotLvTextObjs_[s] = Hud2DUtils::CreateText();
        buffSlotLvTextGens_[s] = std::make_unique<TextTextureGenerator>();
    }

    levelUpDimSprite_ = Hud2DUtils::CreateSprite();
    levelUpHeaderBgSprite_ = Hud2DUtils::CreateSprite();
    levelUpHeaderTextObj_ = Hud2DUtils::CreateText();
    levelUpHeaderTextGen_ = std::make_unique<TextTextureGenerator>();
    levelUpSubTextObj_ = Hud2DUtils::CreateText();
    levelUpSubTextGen_ = std::make_unique<TextTextureGenerator>();

    for (int c = 0; c < kLevelUpCardCount; ++c) {
        choiceCardBgSprites_[c] = Hud2DUtils::CreateSprite();
        choiceCardTopBandSprites_[c] = Hud2DUtils::CreateSprite();
        choiceCardIconBoxSprites_[c] = Hud2DUtils::CreateSprite();
        choiceCardBtnSprites_[c] = Hud2DUtils::CreateSprite();
        Hud2DUtils::InitBorders(choiceCardBorders_[c], kCardBorderThicknessInit);
        Hud2DUtils::InitBorders(choiceCardIconBoxBorders_[c], kIconBoxBorderThickness);

        choiceCardCatTextObjs_[c] = Hud2DUtils::CreateText();
        choiceCardCatTextGens_[c] = std::make_unique<TextTextureGenerator>();
        choiceCardTitleTextObjs_[c] = Hud2DUtils::CreateText();
        choiceCardTitleTextGens_[c] = std::make_unique<TextTextureGenerator>();
        choiceCardLvTextObjs_[c] = Hud2DUtils::CreateText();
        choiceCardLvTextGens_[c] = std::make_unique<TextTextureGenerator>();
        choiceCardDesc1TextObjs_[c] = Hud2DUtils::CreateText();
        choiceCardDesc1TextGens_[c] = std::make_unique<TextTextureGenerator>();
        choiceCardDesc2TextObjs_[c] = Hud2DUtils::CreateText();
        choiceCardDesc2TextGens_[c] = std::make_unique<TextTextureGenerator>();
        choiceCardKeyTextObjs_[c] = Hud2DUtils::CreateText();
        choiceCardKeyTextGens_[c] = std::make_unique<TextTextureGenerator>();
    }

    iconLinePool_.reserve(kIconLinePoolSize);
    for (int i = 0; i < kIconLinePoolSize; ++i) {
        iconLinePool_.push_back(Hud2DUtils::CreateLine(kIconMinThickness));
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
        iconSpritePool_.push_back(Hud2DUtils::CreateSprite());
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
        drawLine(
            { centerX + r * kL2StartX, centerY + r * kL2StartY },
            { centerX + r * kL2EndX, centerY + r * kL2EndY },
            thick * kMidThickMul,
            kHighlightWhite);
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
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    const int curExp = playerUpgradeScript_->GetCurrentExp();
    const int nextExp = playerUpgradeScript_->GetExpToNextLevel();
    float expRatio = (nextExp > 0)
        ? std::clamp(static_cast<float>(curExp) / static_cast<float>(nextExp), kZero, kOne)
        : kZero;
    if (isChoosing_) {
        expRatio = kOne;
    }

    RenderBottomExpPanelDirectX(kRenderHeight, expRatio);
    RenderOwnedBuffSlotsDirectX();
    RenderStatsSummaryDirectX(kRenderWidth);
}

void UpgradeHudScript::RenderBottomExpPanelDirectX(float renderHeight, float expRatio) {
    const float panelX = CombatHudScript::kHudStatusMarginLeft;
    const float panelW = CombatHudScript::kHudStatusPanelWidth;
    const float panelH = CombatHudScript::kHudExpPanelHeight;
    const float panelY = renderHeight - CombatHudScript::kHudStatusMarginBottom - panelH;
    const bool isNearLevelUp = (expRatio >= kExpGoldThresholdRatio || isChoosing_);

    Hud2DUtils::DrawSprite(expPanelBgSprite_.get(), panelX, panelY, panelW, panelH, kDxPanelBgColor);
    Hud2DUtils::DrawBorders(
        expPanelBorders_, panelX, panelY, panelW, panelH,
        isNearLevelUp ? kLvGoldBorder : kExpPanelBorderCyan);

    // 上段テキスト領域と下段 EXP バー領域を明確に分離して重なりを防止
    const float barX = panelX + kExpPanelPadX;
    const float barFullW = panelW - kExpPanelPadX * kDouble;
    const float barY = panelY + panelH - kExpPanelBarBottomPad - kExpPanelBarHeight;
    const float textAreaY = panelY + kExpTextAreaTopPad;
    const float textAreaH = barY - textAreaY - kExpTextToBarGap;

    // 上段左: LV 表示（ゴールド強調）
    char lvBuf[kSmallBufSize];
    snprintf(lvBuf, sizeof(lvBuf), "LV.%d", playerUpgradeScript_->GetPlayerLevel());
    expLvTextGen_->Generate(lvBuf, kUiFontName, kLvFontSize, kTextAlignLeft, true, false, false);
    const float lvW = static_cast<float>(expLvTextGen_->GetWidth());
    const float lvH = static_cast<float>(expLvTextGen_->GetHeight());
    expLvTextObj_->SetSize(lvW, lvH);
    expLvTextObj_->SetPosition({ barX, textAreaY + (textAreaH - lvH) * kHalf, kZero });
    expLvTextObj_->SetColor(kExpFillGold);
    expLvTextObj_->Update();
    expLvTextObj_->Draw(expLvTextGen_->GetGpuHandle(), true);

    // 上段右: 経験値数値（現在 / 次レベル必要数）
    char expBuf[kSmallBufSize];
    if (isChoosing_) {
        snprintf(expBuf, sizeof(expBuf), "LEVEL UP!!");
    } else {
        snprintf(expBuf, sizeof(expBuf), "EXP  %d / %d",
            playerUpgradeScript_->GetCurrentExp(), playerUpgradeScript_->GetExpToNextLevel());
    }
    expValueTextGen_->Generate(expBuf, kUiFontName, kExpValueFontSize, kTextAlignLeft, true, false, false);
    const float expValW = static_cast<float>(expValueTextGen_->GetWidth());
    const float expValH = static_cast<float>(expValueTextGen_->GetHeight());
    expValueTextObj_->SetSize(expValW, expValH);
    expValueTextObj_->SetPosition({ barX + barFullW - expValW, textAreaY + (textAreaH - expValH) * kHalf, kZero });
    expValueTextObj_->SetColor(isNearLevelUp ? kExpFillGold : kDxTextColor);
    expValueTextObj_->Update();
    expValueTextObj_->Draw(expValueTextGen_->GetGpuHandle(), true);

    // 下段: EXP 進捗バー
    Hud2DUtils::DrawSprite(expBarBgSprite_.get(), barX, barY, barFullW, kExpPanelBarHeight, kExpTrackColor);
    const float fillW = barFullW * expRatio;
    if (fillW > kExpFillMinPixelWidth) {
        Hud2DUtils::DrawSprite(
            expBarFillSprite_.get(), barX, barY, fillW, kExpPanelBarHeight,
            isNearLevelUp ? kExpFillGold : kExpFillCyan);
    }
}

void UpgradeHudScript::RenderOwnedBuffSlotsDirectX() {
    const auto& ownedOrder = playerUpgradeScript_->GetOwnedUpgradeOrder();
    const int ownedCount = (std::min)(kMaxBuffIconSlots, static_cast<int>(ownedOrder.size()));
    // 未獲得の空スロットは描画せず、獲得した強化のみ左上にコンパクト表示して視界を広く保つ
    if (ownedCount <= 0) {
        return;
    }

    for (int s = 0; s < ownedCount; ++s) {
        const float slotX = kBuffBarStartX + static_cast<float>(s) * (kBuffSlotWidth + kBuffSlotGap);
        const float slotY = kBuffBarY;
        const auto info = playerUpgradeScript_->GetUpgradeCardInfo(ownedOrder[s]);

        Hud2DUtils::DrawSprite(buffSlotBgSprites_[s].get(), slotX, slotY, kBuffSlotWidth, kBuffSlotHeight, kSlotOwnedBg);
        Hud2DUtils::DrawBorders(buffSlotBorders_[s], slotX, slotY, kBuffSlotWidth, kBuffSlotHeight, info.themeColor);

        const float iconCenterX = slotX + kBuffSlotWidth * kHalf;
        const float iconCenterY = slotY + kSlotIconCenterOffsetY;
        DrawUpgradeIconDirectX(static_cast<int>(info.type), iconCenterX, iconCenterY, kSlotIconSize, info.themeColor);

        char slotLvBuf[kSmallBufSize];
        const bool isMax = (info.currentLevel >= info.maxLevel);
        if (isMax) {
            snprintf(slotLvBuf, sizeof(slotLvBuf), "MAX");
        } else {
            snprintf(slotLvBuf, sizeof(slotLvBuf), "Lv%d", info.currentLevel);
        }
        if (buffSlotLvTextGens_[s] && buffSlotLvTextObjs_[s]) {
            buffSlotLvTextGens_[s]->Generate(slotLvBuf, kMonoFontName, kSlotLvFontSize, kTextAlignCenter, true, false, false);
            const float tw = static_cast<float>(buffSlotLvTextGens_[s]->GetWidth());
            const float th = static_cast<float>(buffSlotLvTextGens_[s]->GetHeight());
            buffSlotLvTextObjs_[s]->SetSize(tw, th);
            buffSlotLvTextObjs_[s]->SetPosition({
                slotX + (kBuffSlotWidth - tw) * kHalf,
                slotY + kBuffSlotHeight - th - kSlotLvBottomPad,
                kZero
            });
            buffSlotLvTextObjs_[s]->SetColor(isMax ? kExpFillGold : kSlotLvNormalColor);
            buffSlotLvTextObjs_[s]->Update();
            buffSlotLvTextObjs_[s]->Draw(buffSlotLvTextGens_[s]->GetGpuHandle(), true);
        }
    }
}

void UpgradeHudScript::RenderStatsSummaryDirectX(float renderWidth) {
    const float statsX = renderWidth - kStatsPanelMarginRight - kStatsPanelWidth;
    const float statsY = kStatsPanelY;

    Hud2DUtils::DrawSprite(statsPanelBgSprite_.get(), statsX, statsY, kStatsPanelWidth, kStatsPanelHeight, kDxPanelBgColor);
    Hud2DUtils::DrawBorders(statsPanelBorders_, statsX, statsY, kStatsPanelWidth, kStatsPanelHeight, kDxPanelBorderColor);

    const int absorbedCount = playerGhostVacuumScript_ ? playerGhostVacuumScript_->GetAbsorbedGhostCount() : 0;
    char soulBuf[kMediumBufSize];
    snprintf(soulBuf, sizeof(soulBuf), "霊魂吸収: %d 体", absorbedCount);
    Hud2DUtils::DrawTextCentered(
        statsSoulTextObj_.get(), statsSoulTextGen_.get(), soulBuf, kUiFontName, kStatsSoulFontSize,
        statsX, statsY, kStatsPanelWidth, kStatsPanelHeight, kSoulHighlightColor);
}

void UpgradeHudScript::RenderLevelUpChoiceDirectX() {
    if (!playerUpgradeScript_ || currentUpgradeChoices_.empty()) return;

    constexpr float kRenderWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kRenderHeight = static_cast<float>(WindowApp::kClientHeight);

    // 1. 全画面ダークオーバーレイ
    Hud2DUtils::DrawSprite(levelUpDimSprite_.get(), kZero, kZero, kRenderWidth, kRenderHeight, kDimColor);

    // 2. 上部「★ LEVEL UP!! ★」見出しパネル
    float headerX = (kRenderWidth - kLevelUpHeaderWidth) * kHalf;
    float headerY = kLevelUpHeaderY;
    Hud2DUtils::DrawSprite(levelUpHeaderBgSprite_.get(), headerX, headerY, kLevelUpHeaderWidth, kLevelUpHeaderHeight, kHeaderBgColor);
    Hud2DUtils::DrawBorders(levelUpHeaderBorders_, headerX, headerY, kLevelUpHeaderWidth, kLevelUpHeaderHeight, kHeaderGoldColor);

    char headBuf[kMediumBufSize];
    snprintf(headBuf, sizeof(headBuf), "★ LEVEL UP!!  LV.%d ★", playerUpgradeScript_->GetPlayerLevel());
    float headerCursorY = headerY + kHeaderTopPad;
    float headH = Hud2DUtils::DrawTextCentered(
        levelUpHeaderTextObj_.get(), levelUpHeaderTextGen_.get(), headBuf, kUiFontName, kHeadFontSize,
        headerX, headerCursorY, kLevelUpHeaderWidth, kZero, kHeaderGoldColor);
    headerCursorY += headH + kHeaderLineGap;

    Hud2DUtils::DrawTextCentered(
        levelUpSubTextObj_.get(), levelUpSubTextGen_.get(),
        "強化を1つ選択してください  [ クリック または 1 / 2 / 3 キー ]",
        kUiFontName, kSubFontSize, headerX, headerCursorY, kLevelUpHeaderWidth, kZero, kDescTextColor);

    // 3. 画面中央の3択強化カード横並び描画
    int cardCount = static_cast<int>(currentUpgradeChoices_.size());
    float totalRowWidth = static_cast<float>(cardCount) * kChoiceCardWidth +
                          static_cast<float>((std::max)(0, cardCount - 1)) * kChoiceCardGap;
    float startX = (kRenderWidth - totalRowWidth) * kHalf;

    for (int i = 0; i < cardCount && i < kLevelUpCardCount; ++i) {
        float cardX = startX + static_cast<float>(i) * (kChoiceCardWidth + kChoiceCardGap);
        RenderUpgradeCardDirectX(i, cardX);
    }
}

void UpgradeHudScript::RenderUpgradeCardDirectX(int cardIndex, float cardX) {
    auto type = static_cast<PlayerUpgradeScript::UpgradeType>(currentUpgradeChoices_[cardIndex]);
    auto info = playerUpgradeScript_->GetUpgradeCardInfo(type);
    bool isHovered = (cardIndex == hoveredCardIndex_);
    float cardY = kChoiceCardBaseY - (isHovered ? kChoiceCardHoverLiftY : kZero);

    Hud2DUtils::DrawSprite(
        choiceCardBgSprites_[cardIndex].get(), cardX, cardY, kChoiceCardWidth, kChoiceCardHeight,
        isHovered ? kCardBgHover : kCardBgNormal);

    Vector4 bandCol = info.themeColor;
    bandCol.w = isHovered ? kCardBandAlphaHover : kCardBandAlphaNormal;
    Hud2DUtils::DrawSprite(choiceCardTopBandSprites_[cardIndex].get(), cardX, cardY, kChoiceCardWidth, kChoiceCardBandHeight, bandCol);

    Hud2DUtils::DrawTextCentered(
        choiceCardCatTextObjs_[cardIndex].get(), choiceCardCatTextGens_[cardIndex].get(),
        info.categoryLabel, kUiFontName, kCatFontSize,
        cardX, cardY, kChoiceCardWidth, kChoiceCardBandHeight, kDarkInkColor);

    Hud2DUtils::DrawBorders(
        choiceCardBorders_[cardIndex], cardX, cardY, kChoiceCardWidth, kChoiceCardHeight,
        isHovered ? kPureWhite : info.themeColor,
        isHovered ? kCardBorderThicknessHover : kCardBorderThicknessNormal);

    float iconBoxX = cardX + (kChoiceCardWidth - kChoiceCardIconBoxSize) * kHalf;
    float iconBoxY = cardY + kChoiceCardBandHeight + kIconBoxTopGap;
    Hud2DUtils::DrawSprite(
        choiceCardIconBoxSprites_[cardIndex].get(),
        iconBoxX, iconBoxY, kChoiceCardIconBoxSize, kChoiceCardIconBoxSize, kIconBoxBg);
    Hud2DUtils::DrawBorders(
        choiceCardIconBoxBorders_[cardIndex],
        iconBoxX, iconBoxY, kChoiceCardIconBoxSize, kChoiceCardIconBoxSize, info.themeColor);

    DrawUpgradeIconDirectX(
        static_cast<int>(info.type),
        iconBoxX + kChoiceCardIconBoxSize * kHalf,
        iconBoxY + kChoiceCardIconBoxSize * kHalf,
        kLargeIconSize,
        info.themeColor);

    float cursorY = iconBoxY + kChoiceCardIconBoxSize + kCardTextTopGap;
    float titleH = Hud2DUtils::DrawTextCentered(
        choiceCardTitleTextObjs_[cardIndex].get(), choiceCardTitleTextGens_[cardIndex].get(),
        info.title, kUiFontName, kTitleFontSize, cardX, cursorY, kChoiceCardWidth, kZero, kPureWhite);
    cursorY += titleH + kTitleBottomGap;

    char cardLvBuf[kMediumBufSize];
    if (info.currentLevel == 0) {
        snprintf(cardLvBuf, sizeof(cardLvBuf), "NEW!  (Lv.1 / %d)", info.maxLevel);
    } else if (info.currentLevel < info.maxLevel) {
        snprintf(cardLvBuf, sizeof(cardLvBuf), "Lv.%d  ->  Lv.%d", info.currentLevel, info.currentLevel + 1);
    } else {
        snprintf(cardLvBuf, sizeof(cardLvBuf), "BONUS! (MAX強化)");
    }
    float lvH = Hud2DUtils::DrawTextCentered(
        choiceCardLvTextObjs_[cardIndex].get(), choiceCardLvTextGens_[cardIndex].get(),
        cardLvBuf, kMonoFontName, kCardLvFontSize, cardX, cursorY, kChoiceCardWidth, kZero, info.themeColor);
    cursorY += lvH + kCardLvBottomGap;

    std::string descLine1 = info.description;
    std::string descLine2;
    size_t nlPos = info.description.find('\n');
    if (nlPos != std::string::npos) {
        descLine1 = info.description.substr(0, nlPos);
        descLine2 = info.description.substr(nlPos + 1);
    }

    if (!descLine1.empty()) {
        float d1H = Hud2DUtils::DrawTextCentered(
            choiceCardDesc1TextObjs_[cardIndex].get(), choiceCardDesc1TextGens_[cardIndex].get(),
            descLine1, kUiFontName, kDescFontSize, cardX, cursorY, kChoiceCardWidth, kZero, kDescTextColor);
        cursorY += d1H + kDescLineGap;
    }
    if (!descLine2.empty()) {
        Hud2DUtils::DrawTextCentered(
            choiceCardDesc2TextObjs_[cardIndex].get(), choiceCardDesc2TextGens_[cardIndex].get(),
            descLine2, kUiFontName, kDescFontSize, cardX, cursorY, kChoiceCardWidth, kZero, kDxSubTextColor, false);
    }

    float btnX = cardX + kBtnMarginX;
    float btnW = kChoiceCardWidth - kBtnMarginX * kDouble;
    float btnY = cardY + kChoiceCardHeight - kChoiceCardBtnHeight - kBtnBottomPad;
    Vector4 btnCol = info.themeColor;
    btnCol.w = isHovered ? kBtnAlphaHover : kBtnAlphaNormal;
    Hud2DUtils::DrawSprite(choiceCardBtnSprites_[cardIndex].get(), btnX, btnY, btnW, kChoiceCardBtnHeight, btnCol);

    char keyBuf[kSmallBufSize];
    snprintf(keyBuf, sizeof(keyBuf), "[ %d ] この強化を選択", cardIndex + 1);
    Hud2DUtils::DrawTextCentered(
        choiceCardKeyTextObjs_[cardIndex].get(), choiceCardKeyTextGens_[cardIndex].get(),
        keyBuf, kUiFontName, kBtnFontSize, btnX, btnY, btnW, kChoiceCardBtnHeight,
        isHovered ? kDarkInkColor : kHighlightWhite);
}
