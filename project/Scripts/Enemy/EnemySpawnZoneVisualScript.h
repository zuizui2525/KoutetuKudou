#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>
#include <memory>

class EnemySpawnPointScript;
class FlatRingObject;
class CylinderObject;
class TextRenderer2DComponent;

/// <summary>
/// 敵スポーン地点（EnemySpawnPointScript）の3Dハザードゾーン可視化を担当するスクリプト。
/// 6敵種カラーテーマ別の円周粒子リング・立ち昇る霊気ウィスプ・拡散波紋リング・ホバー連動ビーコン柱を
/// パーティクル主体で表現します（任意で従来の補助ガイドメッシュ併用も可能）。
/// </summary>
class EnemySpawnZoneVisualScript : public ScriptComponent {
public:
    EnemySpawnZoneVisualScript();
    ~EnemySpawnZoneVisualScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void DrawTransparent() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// トリガーリセット時にフェードアウト不透明度を完全表示状態へ戻します。
    /// </summary>
    void ResetFade() {
        triggerFadeAlpha_ = kFullVisibleAlpha;
        playPerimeterFadeAlpha_ = kFullVisibleAlpha;
    }

    /// <summary>
    /// 3Dハザードゾーン表示が有効であるかを取得します。
    /// </summary>
    bool IsShowHazardZone() const { return showHazardZone_; }

    /// <summary>
    /// 3Dハザードゾーン表示の有効/無効を設定します。
    /// </summary>
    void SetShowHazardZone(bool show) { showHazardZone_ = show; }

    /// <summary>
    /// 警戒円柱（Warning Cylinder）の高さ（m）を取得します。
    /// </summary>
    float GetCylinderHeight() const { return cylinderHeight_; }

    /// <summary>
    /// 警戒円柱（Warning Cylinder）の高さ（m）を設定します。
    /// </summary>
    void SetCylinderHeight(float h) { cylinderHeight_ = h; }

private:
    void ResolveReferences();
    void EnsureVisuals();
    bool ShouldFadeOutOnPlay() const;
    bool ResolveIsGamePlayPhase(int& outActiveArea) const;
    void EmitHazardZoneParticles(bool isGamePlay, bool didWaveWrap);
    void UpdateAndDrawGroundDisc(bool isGamePlay);
    void UpdateVisuals(bool isGamePlay);
    void DrawVisuals(bool isGamePlay);
    void UpdateText2D();

private:
    static constexpr uint32_t kRingDivideCount = 32;
    static constexpr uint32_t kCylinderSubdivisions = 32;
    static constexpr float kGroundRingElevation = 0.05f;
    static constexpr float kDefaultCylinderHeight = 3.5f;
    static constexpr float kFullVisibleAlpha = 1.0f;
    static constexpr float kTriggeredRemoteAlphaRatio = 0.85f;
    static constexpr float kRemoteZonePassMarginZ = 4.0f;
    static constexpr float kTriggerFadeOutSpeed = 0.025f;
    static constexpr float kMinVisibleAlpha = 0.005f;
    static constexpr float kWaveCycleMax = 1.0f;

    EnemySpawnPointScript* spawnPoint_ = nullptr;
    TextRenderer2DComponent* text2D_ = nullptr;

    bool showHazardZone_ = true;
    bool enableParticleVisuals_ = true;
    bool showGroundFillDisc_ = true;
    bool showGuideMeshInDrawRoute_ = false;
    float cylinderHeight_ = kDefaultCylinderHeight;
    float visualRotationAngle_ = 0.0f;
    float waveAnimPhase_ = 0.0f;
    float triggerFadeAlpha_ = kFullVisibleAlpha;
    float playPerimeterFadeAlpha_ = kFullVisibleAlpha;
    int emitFrameCounter_ = 0;

    std::unique_ptr<FlatRingObject> groundDisc_;
    std::unique_ptr<FlatRingObject> groundRing_;
    std::unique_ptr<FlatRingObject> expandWaveRing_;
    std::unique_ptr<FlatRingObject> risingAuraRing_;
    std::unique_ptr<CylinderObject> warningCylinder_;
};
