#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>
#include <memory>
#include <vector>

class EnemyAIScript;
class EnemyHealthScript;
class GameObject;
class Circle2DObject;
class Ring2DObject;
class Line2DObject;

/// <summary>
/// 敵撃破後の幽霊化（AiState::Ghost）、カメラ前方8の字浮遊追従、2D視界ジャミング演出、
/// および右クリック長押しによる幽霊吸引（引き寄せ・渦巻き・成仏消滅・2Dゲージ＆ストリーム描画）を担当するスクリプト
/// </summary>
class EnemyGhostScript : public ScriptComponent {
public:
    EnemyGhostScript();
    ~EnemyGhostScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw2D() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 現在ゴースト状態（視界妨害・右クリック吸引可能）であるかを取得します。
    /// </summary>
    bool IsGhost() const;

    /// <summary>
    /// 敵撃破時に呼び出され、半透明ゴースト状態へ遷移させます。
    /// </summary>
    void EnterGhostState();

    /// <summary>
    /// 右クリック吸引ビームによる引き寄せ・吸引ゲージ蓄積を適用します。
    /// ゲージが 1.0f に達して成仏・完全消滅した瞬間に true を返します。
    /// </summary>
    /// <param name="muzzlePos">吸い込み先となる銃口先端の3Dワールド座標</param>
    /// <param name="chargeAmount">このフレームで加算する吸引ゲージ進行量 (0.0〜1.0)</param>
    /// <returns>吸引完了（成仏消滅）した瞬間 true</returns>
    bool ApplyVacuumPull(const Vector3& muzzlePos, float chargeAmount);

    /// <summary>
    /// 現在の吸引ゲージ進行度（0.0〜1.0）を取得します。
    /// </summary>
    float GetVacuumProgress() const { return vacuumProgress_; }

    /// <summary>
    /// 現在プレイヤーの吸引ビームにより引き寄せられているかを取得します。
    /// </summary>
    bool IsBeingVacuumed() const { return isBeingVacuumed_; }

private:
    /// <summary>
    /// 同一オーナー上の EnemyAIScript / EnemyHealthScript およびプレイヤー参照を解決します。
    /// </summary>
    void ResolveReferences();

    /// <summary>
    /// 他の幽霊との重なりを防ぐコンパクトな分離斥力を適用します。
    /// </summary>
    void ApplyGhostSeparation(Vector3& pos) const;

    /// <summary>
    /// 2D視界ジャミングおよび吸引ゲージ・ストリーム描画オブジェクトを初期化します。
    /// </summary>
    void EnsureGhostJammingVisuals();

    /// <summary>
    /// カメラ前方に取り憑いた幽霊による2D視界ジャミングおよび吸引ストリームを描画します。
    /// </summary>
    void DrawGhostJamming2D();

    /// <summary>
    /// 爆散跡の小さな光コアから幽霊本体へ膨張覚醒する進行度（0.0 〜 1.0）を取得します。
    /// </summary>
    float GetGhostEmergeProgress() const;

    /// <summary>
    /// 光コア出現瞬間および膨張覚醒完了瞬間の霊気・波紋・火花パーティクルを放出します。
    /// </summary>
    void EmitGhostEmergeParticles(const Vector3& pos, bool isStartBurst) const;

private:
    // 爆散跡からの小さな光→幽霊膨張覚醒フェーズ定数
    static constexpr int kGhostEmergeDurationFrames = 30;
    static constexpr float kGhostEmergeStartScaleRatio = 0.12f;
    static constexpr float kGhostEmergePeakScaleRatio = 1.20f;
    static constexpr float kGhostEmergePeakProgress = 0.78f;
    static constexpr float kGhostEmergeMinFollowMul = 0.14f;
    static constexpr float kGhostEmergeRiseSpeed = 0.032f;
    static constexpr float kGhostEmergeSpinBoost = 0.18f;
    static constexpr float kGhostEmergeRingScale = 1.05f;
    static constexpr int kGhostEmergeWispCount = 3;
    static constexpr uint32_t kGhostEmergeCompleteSparkCount = 2;

    // 幽霊化＆カメラ前方8の字浮遊定数
    static constexpr int kGhostLifeDuration = 720;
    static constexpr int kGhostFadeOutFrames = 60;
    static constexpr int kGhostSlotCount = 5;
    static constexpr int kGhostDepthLayerCount = 3;
    static constexpr float kGhostHauntDist = 2.8f;
    static constexpr float kGhostHauntDistStep = 0.25f;
    static constexpr float kGhostFollowLerpSpeed = 0.09f;
    static constexpr float kGhostSwayAmpX = 0.85f;
    static constexpr float kGhostSwayAmpY = 0.48f;
    static constexpr float kGhostSwayFreqX = 0.045f;
    static constexpr float kGhostSwayFreqY = 0.09f;
    static constexpr float kGhostBaseScaleRatio = 0.52f;
    static constexpr float kGhostWispStretchAmp = 0.14f;
    static constexpr float kGhostSpinSpeed = 0.055f;
    static constexpr float kGhostSeparationDistance = 0.85f;
    static constexpr float kGhostSeparationPushForce = 0.5f;

    // 2D視界ジャミング定数
    static constexpr float kGhostJamActivationDist = 5.2f;
    static constexpr float kGhostJamDiscRadius = 54.0f;
    static constexpr float kGhostJamRingThickness = 3.0f;
    static constexpr int kGhostGlitchLineCount = 4;
    static constexpr float kGhostGlitchHalfWidth = 72.0f;
    static constexpr float kGhostGlitchSpreadY = 48.0f;
    static constexpr float kGhostGlitchThickness = 2.2f;

    // 右クリック吸引（Ghost Vacuum）定数
    static constexpr float kGhostVacuumDecaySpeed = 0.015f;
    static constexpr float kGhostVacuumPullLerpBase = 0.14f;
    static constexpr float kGhostVacuumPullLerpMax = 0.42f;
    static constexpr float kGhostVacuumSwirlRadius = 0.36f;
    static constexpr float kGhostVacuumSwirlSpeed = 0.26f;
    static constexpr float kGhostVacuumShrinkRatio = 0.78f;
    static constexpr float kGhostVacuumSpinBoost = 0.28f;
    static constexpr uint32_t kGhostExorciseBurstCount = 4;
    static constexpr uint32_t kGhostVacuumStreamSparkCount = 1;
    static constexpr int kGhostVacuumSparkInterval = 8;
    static constexpr int kVacuumStreamLineCount = 3;
    static constexpr float kVacuumStreamThickness = 2.6f;
    static constexpr float kVacuumGaugeRingStartRadius = 56.0f;
    static constexpr float kVacuumGaugeRingEndRadius = 10.0f;
    static constexpr float kVacuumGaugeRingThickness = 3.5f;

    // 依存コンポーネント参照
    EnemyAIScript* enemyAI_ = nullptr;
    EnemyHealthScript* healthScript_ = nullptr;
    GameObject* cachedPlayer_ = nullptr;

    // 幽霊状態＆吸引状態
    bool isGhost_ = false;
    int ghostLifeTimer_ = 0;
    int ghostEmergeTimer_ = 0;
    float ghostAnimTimer_ = 0.0f;
    float ghostPhaseOffset_ = 0.0f;
    int ghostSlotIndex_ = 0;
    float vacuumProgress_ = 0.0f;
    bool isBeingVacuumed_ = false;
    int vacuumActiveFrames_ = 0;
    Vector3 vacuumTargetMuzzlePos_ = { 0.0f, 0.0f, 0.0f };

    // 2D視界ジャミング＆吸引ゲージ描画オブジェクト
    std::unique_ptr<Circle2DObject> ghostJamDisc_;
    std::unique_ptr<Ring2DObject> ghostJamRing_;
    std::unique_ptr<Line2DObject> ghostGlitchLines_[kGhostGlitchLineCount];
    std::unique_ptr<Ring2DObject> vacuumGaugeRing_;
    std::unique_ptr<Line2DObject> vacuumStreamLines_[kVacuumStreamLineCount];

    static inline int sNextGhostSlot_ = 0;
    static inline std::vector<EnemyGhostScript*> sActiveGhosts_;
};
