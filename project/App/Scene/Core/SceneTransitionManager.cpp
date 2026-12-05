#define NOMINMAX
#include "App/Scene/Core/SceneTransitionManager.h"
#include "Engine/Base/WindowApp/WindowApp.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/PostProcess/PostProcess.h"
#include "Engine/Base/Log/Log.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <format>

namespace {
    // 定数定義
    constexpr const char* kTransitionsConfigFilePath = "resources/Config/Transitions.json";
    constexpr const char* kOverlayWhiteTextureKey = "white";
    constexpr float kEpsilon = 0.0001f;
    constexpr float kZeroCoord = 0.0f;
    constexpr float kColorChannelMin = 0.0f;
    constexpr float kColorChannelMax = 1.0f;
    constexpr Vector4 kOpaqueBlackColor = { 0.0f, 0.0f, 0.0f, 1.0f };
    constexpr int32_t kMinGaussianRadius = 1;
    constexpr float kEaseCoeffA = 3.0f;
    constexpr float kEaseCoeffB = 2.0f;
    constexpr Vector2 kRadialBlurCenter = { 0.5f, 0.5f };

    // 単体設定をストリームに書き込むヘルパー
    void WriteSingleSetting(std::ofstream& ofs, const std::string& prefix, const SingleTransitionSetting& s) {
        ofs << prefix << "enabled=" << (s.enabled ? 1 : 0) << "\n";
        ofs << prefix << "type=" << static_cast<int32_t>(s.effectType) << "\n";
        ofs << prefix << "duration=" << s.duration << "\n";
        ofs << prefix << "colorR=" << s.color.x << "\n";
        ofs << prefix << "colorG=" << s.color.y << "\n";
        ofs << prefix << "colorB=" << s.color.z << "\n";
        ofs << prefix << "colorA=" << s.color.w << "\n";
        ofs << prefix << "blurStrength=" << s.blurStrength << "\n";
        ofs << prefix << "edgeColorR=" << s.edgeColor.x << "\n";
        ofs << prefix << "edgeColorG=" << s.edgeColor.y << "\n";
        ofs << prefix << "edgeColorB=" << s.edgeColor.z << "\n";
        ofs << prefix << "edgeWidth=" << s.edgeWidth << "\n";
    }

    // 単体設定をキー・値からパースするヘルパー
    void ParseSingleSetting(const std::string& key, const std::string& val, const std::string& prefix, SingleTransitionSetting& s) {
        if (key.rfind(prefix, 0) != 0) return;
        std::string subKey = key.substr(prefix.length());
        try {
            if (subKey == "enabled") {
                s.enabled = (std::stoi(val) != 0);
            } else if (subKey == "type") {
                s.effectType = static_cast<TransitionEffectType>(std::stoi(val));
            } else if (subKey == "duration") {
                s.duration = std::stof(val);
            } else if (subKey == "colorR") {
                s.color.x = std::stof(val);
            } else if (subKey == "colorG") {
                s.color.y = std::stof(val);
            } else if (subKey == "colorB") {
                s.color.z = std::stof(val);
            } else if (subKey == "colorA") {
                s.color.w = std::stof(val);
            } else if (subKey == "blurStrength") {
                s.blurStrength = std::stof(val);
            } else if (subKey == "edgeColorR") {
                s.edgeColor.x = std::stof(val);
            } else if (subKey == "edgeColorG") {
                s.edgeColor.y = std::stof(val);
            } else if (subKey == "edgeColorB") {
                s.edgeColor.z = std::stof(val);
            } else if (subKey == "edgeWidth") {
                s.edgeWidth = std::stof(val);
            }
        } catch (...) {}
    }
}

SceneTransitionManager::~SceneTransitionManager() = default;

SceneTransitionManager* SceneTransitionManager::GetInstance() {
    static SceneTransitionManager instance;
    return &instance;
}

void SceneTransitionManager::Finalize() {
    overlaySprite_.reset();
}

void SceneTransitionManager::Initialize() {
    sceneConfigs_.clear();

    if (std::filesystem::exists(kTransitionsConfigFilePath)) {
        std::ifstream ifs(kTransitionsConfigFilePath);
        if (ifs.is_open()) {
            std::string line;
            std::string currentScene;
            SceneTransitionConfig config;

            while (std::getline(ifs, line)) {
                if (line.rfind("[", 0) == 0 && line.find("]") != std::string::npos) {
                    if (!currentScene.empty()) {
                        sceneConfigs_[currentScene] = config;
                    }
                    currentScene = line.substr(1, line.find("]") - 1);
                    config = SceneTransitionConfig(); // リセット
                } else if (!currentScene.empty()) {
                    std::stringstream ss(line);
                    std::string key;
                    if (std::getline(ss, key, '=')) {
                        std::string val;
                        std::getline(ss, val);
                        ParseSingleSetting(key, val, "out_", config.outSetting);
                        ParseSingleSetting(key, val, "in_", config.inSetting);

                        // 旧フォーマットの後方互換フォールバック
                        if (key == "type" && !config.outSetting.enabled && !config.inSetting.enabled) {
                            int t = std::stoi(val);
                            if (t != 0) {
                                config.outSetting.enabled = true;
                                config.outSetting.effectType = static_cast<TransitionEffectType>(t);
                                config.inSetting.enabled = true;
                                config.inSetting.effectType = static_cast<TransitionEffectType>(t);
                            }
                        }
                    }
                }
            }
            if (!currentScene.empty()) {
                sceneConfigs_[currentScene] = config;
            }
        }
    }
}

void SceneTransitionManager::SaveConfigToFile(const std::string& sceneName) {
    if (!sceneConfigs_.contains(sceneName)) return;

    std::filesystem::path dir = std::filesystem::path(kTransitionsConfigFilePath).parent_path();
    if (!std::filesystem::exists(dir)) {
        std::filesystem::create_directories(dir);
    }

    std::ofstream ofs(kTransitionsConfigFilePath);
    if (!ofs.is_open()) return;

    for (const auto& [name, cfg] : sceneConfigs_) {
        ofs << "[" << name << "]\n";
        WriteSingleSetting(ofs, "out_", cfg.outSetting);
        WriteSingleSetting(ofs, "in_", cfg.inSetting);
        ofs << "\n";
    }
}

void SceneTransitionManager::LoadConfigFromFile(const std::string& sceneName) {
    Initialize();
}

SceneTransitionConfig SceneTransitionManager::GetConfig(const std::string& sceneName) {
    if (sceneConfigs_.contains(sceneName)) {
        return sceneConfigs_[sceneName];
    }
    return SceneTransitionConfig();
}

void SceneTransitionManager::SetConfig(const std::string& sceneName, const SceneTransitionConfig& config) {
    sceneConfigs_[sceneName] = config;
    SaveConfigToFile(sceneName);
}

void SceneTransitionManager::StartTransition(const std::string& fromSceneName, const std::string& toSceneName) {
    // すでに退場演出またはロード遷移が進行中であれば、連打によるタイマー初期化を防止して無視する
    if (currentPhase_ == TransitionPhase::FadeOut || currentPhase_ == TransitionPhase::Loading) {
        return;
    }

    pendingSceneName_ = toSceneName;

    activeOutSetting_ = GetConfig(fromSceneName).outSetting;
    activeInSetting_ = GetConfig(toSceneName).inSetting;

    bool hasOut = activeOutSetting_.IsActive();
    bool hasIn = activeInSetting_.IsActive();

    // どちらの演出も無効なら即座に切り替え
    if (!hasOut && !hasIn) {
        if (onSceneSwitchCallback_) {
            onSceneSwitchCallback_(pendingSceneName_);
        }
        currentPhase_ = TransitionPhase::Idle;
        currentProgress_ = kMinProgress;
        return;
    }

    // OUT演出がある場合はFadeOutから開始
    if (hasOut) {
        currentActiveSetting_ = activeOutSetting_;
        currentPhase_ = TransitionPhase::FadeOut;
        timer_ = kZeroTime;
        currentProgress_ = kMinProgress;
        hasTriggeredSceneSwitch_ = false;
        loadingBlackoutFrames_ = 0;
    } else {
        // OUT演出がなくIN演出のみの場合も、先に完全暗転フレームを描画してから裏でシーンを切り替える
        currentPhase_ = TransitionPhase::Loading;
        timer_ = kZeroTime;
        currentProgress_ = kMaxProgress;
        hasTriggeredSceneSwitch_ = false;
        loadingBlackoutFrames_ = 0;
    }
}

void SceneTransitionManager::TriggerPreviewOut(const SingleTransitionSetting& setting) {
    activeOutSetting_ = setting;
    activeInSetting_ = SingleTransitionSetting(); // INなし
    currentActiveSetting_ = setting;

    if (!currentActiveSetting_.IsActive() || currentActiveSetting_.duration <= kEpsilon) {
        return;
    }

    currentPhase_ = TransitionPhase::PreviewFadeOut;
    timer_ = kZeroTime;
    currentProgress_ = kMinProgress;
}

void SceneTransitionManager::TriggerPreviewIn(const SingleTransitionSetting& setting) {
    activeOutSetting_ = SingleTransitionSetting(); // OUTなし
    activeInSetting_ = setting;
    currentActiveSetting_ = setting;

    if (!currentActiveSetting_.IsActive() || currentActiveSetting_.duration <= kEpsilon) {
        return;
    }

    currentPhase_ = TransitionPhase::PreviewFadeIn;
    timer_ = kZeroTime;
    currentProgress_ = kMaxProgress;
}

void SceneTransitionManager::TriggerPreviewFull(const SingleTransitionSetting& outSetting, const SingleTransitionSetting& inSetting) {
    activeOutSetting_ = outSetting;
    activeInSetting_ = inSetting;

    if (activeOutSetting_.IsActive()) {
        currentActiveSetting_ = activeOutSetting_;
        currentPhase_ = TransitionPhase::PreviewFadeOut;
        timer_ = kZeroTime;
        currentProgress_ = kMinProgress;
    } else if (activeInSetting_.IsActive()) {
        currentActiveSetting_ = activeInSetting_;
        currentPhase_ = TransitionPhase::PreviewFadeIn;
        timer_ = kZeroTime;
        currentProgress_ = kMaxProgress;
    }
}

bool SceneTransitionManager::IsTransitioning() const {
    return currentPhase_ != TransitionPhase::Idle;
}

float SceneTransitionManager::CalculateEaseInOut(float t) const {
    float clamped = (std::clamp)(t, kMinProgress, kMaxProgress);
    return clamped * clamped * (kEaseCoeffA - kEaseCoeffB * clamped);
}

void SceneTransitionManager::Update(float deltaTime) {
    if (currentPhase_ == TransitionPhase::Idle) return;

    timer_ += deltaTime;
    float currentDuration = (std::max)(kEpsilon, currentActiveSetting_.duration);

    if (currentPhase_ == TransitionPhase::FadeOut || currentPhase_ == TransitionPhase::PreviewFadeOut) {
        float ratio = (std::clamp)(timer_ / currentDuration, kMinProgress, kMaxProgress);
        currentProgress_ = CalculateEaseInOut(ratio);
        ApplyPostEffects(currentProgress_, currentActiveSetting_, true);

        // 前半終了（完全暗転 / ピーク到達）
        if (timer_ >= currentDuration) {
            timer_ = kZeroTime;

            if (currentPhase_ == TransitionPhase::FadeOut) {
                // 完全暗転（Loadingステート）へ移行し、まずは真っ黒画面を画面反映させる
                // （同一フレームで即座に同期ロードへ入ると TV ノイズ途中で画面が止まって見えるため）
                ResetPostEffects();
                currentPhase_ = TransitionPhase::Loading;
                timer_ = kZeroTime;
                currentProgress_ = kMaxProgress;
                hasTriggeredSceneSwitch_ = false;
                loadingBlackoutFrames_ = 0;
            } else {
                // 通しプレビューでIN演出があればPreviewFadeInへ移行、なければ終了
                if (activeInSetting_.IsActive()) {
                    currentActiveSetting_ = activeInSetting_;
                    currentPhase_ = TransitionPhase::PreviewFadeIn;
                    currentProgress_ = kMaxProgress;
                    ApplyPostEffects(currentProgress_, currentActiveSetting_, false);
                } else {
                    ResetPostEffects();
                    currentPhase_ = TransitionPhase::Idle;
                    currentProgress_ = kMinProgress;
                }
            }
        }
    }
    else if (currentPhase_ == TransitionPhase::Loading) {
        // 1. まず完全暗転フレームが画面へ出力されるまで待機してからシーン切替を実行する
        if (!hasTriggeredSceneSwitch_) {
            const bool blackoutPresented = (loadingBlackoutFrames_ >= kRequiredBlackoutFramesBeforeSwitch);
            const bool fallbackReached = (timer_ >= kBlackoutFallbackWaitSec);
            if (blackoutPresented || fallbackReached) {
                hasTriggeredSceneSwitch_ = true;
                timer_ = kZeroTime;
                if (onSceneSwitchCallback_) {
                    onSceneSwitchCallback_(pendingSceneName_);
                }
            }
            return;
        }

        // 2. シーン切替＆初期化完了後、最低暗転安定化時間を満たしたら FadeIn へ移行
        if (timer_ < kDefaultLoadingDuration) {
            return;
        }

        if (activeInSetting_.IsActive()) {
            currentActiveSetting_ = activeInSetting_;
            currentPhase_ = TransitionPhase::FadeIn;
            timer_ = kZeroTime;
            currentProgress_ = kMaxProgress;
            ApplyPostEffects(currentProgress_, currentActiveSetting_, false);
        } else {
            ResetPostEffects();
            currentPhase_ = TransitionPhase::Idle;
            currentProgress_ = kMinProgress;
        }
    }
    else if (currentPhase_ == TransitionPhase::FadeIn || currentPhase_ == TransitionPhase::PreviewFadeIn) {
        float ratio = (std::clamp)(timer_ / currentDuration, kMinProgress, kMaxProgress);
        currentProgress_ = CalculateEaseInOut(kMaxProgress - ratio);
        ApplyPostEffects(currentProgress_, currentActiveSetting_, false);

        // 後半終了（通常動作へ復帰）
        if (timer_ >= currentDuration) {
            timer_ = kZeroTime;
            currentProgress_ = kMinProgress;
            ResetPostEffects();
            currentPhase_ = TransitionPhase::Idle;
        }
    }
}

void SceneTransitionManager::ApplyPostEffects(float progress, const SingleTransitionSetting& setting, bool isFadeOut) {
    if (!postProcess_) return;

    switch (setting.effectType) {
    case TransitionEffectType::Dissolve:
        postProcess_->SetDissolveActive(true);
        postProcess_->SetDissolveParams(progress, setting.edgeWidth, setting.edgeColor);
        break;

    case TransitionEffectType::RadialBlur:
        postProcess_->SetRadialBlurActive(true);
        postProcess_->SetRadialBlurParams(
            kRadialBlurCenter,
            progress * TransitionConstants::kMaxRadialBlurWidth * setting.blurStrength
        );
        break;

    case TransitionEffectType::GaussianBlur: {
        postProcess_->SetGaussianBlurActive(true);
        const int32_t scaledRadius = static_cast<int32_t>(
            progress * TransitionConstants::kMaxGaussianRadius * setting.blurStrength);
        int32_t radius = (std::max)(kMinGaussianRadius, scaledRadius);
        float sigma = progress * TransitionConstants::kMaxGaussianSigma * setting.blurStrength;
        postProcess_->SetGaussianBlurParams(radius, sigma);
        break;
    }

    case TransitionEffectType::TVNoise:
        postProcess_->SetTVNoiseActive(true);
        postProcess_->SetTVNoiseStrength(progress * setting.blurStrength);
        break;

    case TransitionEffectType::GrayscaleFade:
        postProcess_->SetGrayscaleActive(progress > kEpsilon);
        break;

    default:
        break;
    }
}

void SceneTransitionManager::ResetPostEffects() {
    if (postProcess_) {
        // トランジションで有効化していたエフェクトのみを解除（シーン固有のVignette等は維持）
        postProcess_->SetDissolveActive(false);
        postProcess_->SetRadialBlurActive(false);
        postProcess_->SetGaussianBlurActive(false);
        postProcess_->SetTVNoiseActive(false);
        postProcess_->SetGrayscaleActive(false);
    }
}

void SceneTransitionManager::EnsureOverlaySprite() {
    if (overlaySprite_) {
        return;
    }
    overlaySprite_ = std::make_unique<SpriteObject>();
    overlaySprite_->Initialize();
    SceneHierarchy::GetInstance()->Unregister(overlaySprite_.get());
}

void SceneTransitionManager::DrawOverlayRect(float x, float y, float width, float height, const Vector4& color) {
    if (!overlaySprite_ || width <= kEpsilon || height <= kEpsilon) {
        return;
    }
    overlaySprite_->SetPosition({ x, y, kZeroCoord });
    overlaySprite_->SetSize(width, height);
    if (Material* mat = overlaySprite_->GetMaterialData()) {
        mat->color = color;
    }
    overlaySprite_->Update();
    overlaySprite_->Draw(kOverlayWhiteTextureKey, true);
}

void SceneTransitionManager::DrawOverlay2D() {
    if (currentPhase_ == TransitionPhase::Idle) {
        return;
    }

    EnsureOverlaySprite();
    if (!overlaySprite_) {
        return;
    }

    constexpr float kScreenWidth = static_cast<float>(WindowApp::kClientWidth);
    constexpr float kScreenHeight = static_cast<float>(WindowApp::kClientHeight);

    // Loading フェーズ: 全 2D / UI 文字の上から完全不透明な黒板で覆う
    if (currentPhase_ == TransitionPhase::Loading) {
        DrawOverlayRect(kZeroCoord, kZeroCoord, kScreenWidth, kScreenHeight, kOpaqueBlackColor);
        if (!hasTriggeredSceneSwitch_) {
            loadingBlackoutFrames_++;
        }
        return;
    }

    // 設定された最大アルファ値と進行度を乗算
    const float currentAlpha = (std::clamp)(currentActiveSetting_.color.w * currentProgress_, kMinProgress, kMaxProgress);
    if (currentAlpha <= kEpsilon) {
        return;
    }

    const Vector4 overlayColor = {
        (std::clamp)(currentActiveSetting_.color.x, kColorChannelMin, kColorChannelMax),
        (std::clamp)(currentActiveSetting_.color.y, kColorChannelMin, kColorChannelMax),
        (std::clamp)(currentActiveSetting_.color.z, kColorChannelMin, kColorChannelMax),
        currentAlpha
    };

    switch (currentActiveSetting_.effectType) {
    case TransitionEffectType::WipeLeft: {
        const float wipeWidth = kScreenWidth * currentProgress_;
        const float wipeX = kScreenWidth - wipeWidth;
        DrawOverlayRect(wipeX, kZeroCoord, wipeWidth, kScreenHeight, overlayColor);
        break;
    }

    case TransitionEffectType::WipeRight: {
        const float wipeWidth = kScreenWidth * currentProgress_;
        DrawOverlayRect(kZeroCoord, kZeroCoord, wipeWidth, kScreenHeight, overlayColor);
        break;
    }

    case TransitionEffectType::ColorFade:
    default:
        // ポストプロセス系演出（TVNoise, RadialBlur, GaussianBlur, Dissolve, GrayscaleFade）でも、
        // 設定カラー（colorA > 0）がある場合は最前面 2D アルファブレンドで全テキストごと滑らかに暗転・明転する
        DrawOverlayRect(kZeroCoord, kZeroCoord, kScreenWidth, kScreenHeight, overlayColor);
        break;
    }
}
