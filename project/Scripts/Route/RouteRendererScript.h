#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <cstdint>
#include <memory>
#include <vector>

class CubeObject;
class LineObject;
class ModelObject;
class RouteManagerScript;

/// <summary>
/// 手書きルート曲線およびスタート／ゴールサークルを3Dパーティクル主体で可視化レンダリングするスクリプト
/// </summary>
class RouteRendererScript : public ScriptComponent {
public:
    RouteRendererScript();
    ~RouteRendererScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void OnInspectorGUI() override;

private:
    /// <summary>
    /// RouteManagerScript への参照を解決します。
    /// </summary>
    void ResolveRouteManager();

    /// <summary>
    /// 現在のフェーズとルート状態に応じて、ルート線およびスタート／ゴール円のパーティクルを放出します。
    /// </summary>
    void EmitRouteAndCircleParticles(bool isPlayPhase);

    /// <summary>
    /// スタート／ゴール地点の円周輪郭および上昇ウィスプパーティクルを放出します。
    /// </summary>
    void EmitAreaCircleParticles(
        const Vector3& center,
        float radius,
        const Vector4& color,
        bool isGoal,
        bool isPlayPhase);

    /// <summary>
    /// スタート／ゴール3Dゲートの門柱・アーチ・ポータル開口・頂上ビーコンから発光パーティクルを放出します。
    /// </summary>
    void EmitGateParticles(
        const Vector3& center,
        const Vector4& color,
        bool isGoal,
        bool isPlayPhase);

    /// <summary>
    /// 手書き中の生点列に沿って軌跡パーティクルとドラッグ先端スパークを放出します。
    /// </summary>
    void EmitDrawingRouteParticles(bool isPlayPhase);

    /// <summary>
    /// 確定済みの補間ルートに沿ってベース導光粒子および進行方向フローストリームを放出します。
    /// </summary>
    void EmitCompletedRouteParticles(bool isPlayPhase);

    /// <summary>
    /// ゴール到達瞬間の達成バースト（スパーク＋拡散リング）を放出します。
    /// </summary>
    void EmitGoalSnapBurst(const Vector3& goalCenter);

    /// <summary>
    /// スタート／ゴール 3Dゲートモデルおよび発光ビーコンオブジェクトを必要時に初期化します。
    /// </summary>
    void EnsureGateVisuals();

    /// <summary>
    /// 現在エリアのスタート／ゴール座標へ 3Dゲートモデルと発光ビーコンを同期描画します。
    /// </summary>
    void DrawStartAndGoalGates(bool isPlayPhase);

    /// <summary>
    /// 連続する3D頂点列をラインプール経由で地面オフセット付き線分描画します（補助ガイド用）。
    /// </summary>
    void DrawPolyline(const std::vector<Vector3>& points, const Vector4& color, float thickness, size_t& linePoolIdx);

    /// <summary>
    /// 指定中心・半径の3D円弧（スタート／ゴール領域）を多角形近似で描画します（補助ガイド用）。
    /// </summary>
    void DrawCircle(const Vector3& center, float radius, const Vector4& color, float thickness, size_t& linePoolIdx);

    /// <summary>
    /// 指定インデックスの LineObject をプールから取得（不足時は動的生成）します。
    /// </summary>
    LineObject* GetOrCreateLine(size_t index);

    /// <summary>
    /// 始点・終点を保持しつつ指定最小間隔で点列をダウンサンプリングします。
    /// </summary>
    std::vector<Vector3> DownsamplePoints(const std::vector<Vector3>& points, float minSpacing) const;

private:
    // ルート描画・パーティクル定数
    static constexpr int kCircleSegments = 32;           // 補助ガイド円の分割数
    static constexpr float kGroundYOffset = 0.05f;       // 地面とのZファイティング防止オフセット
    static constexpr float kParticleElevation = 0.14f;   // 地面からわずかに浮かせるパーティクル基準高さ (m)
    static constexpr float kRenderMinSpacing = 1.0f;     // 補助ガイド描画ラインのサンプリング間隔 (m)
    static constexpr size_t kInitialLinePoolSize = 160;

    // ビジュアルパラメータ（インスペクター調整可能）
    bool enableParticleVisuals_ = true;                  // パーティクル表現の有効/無効
    bool showGateModels_ = true;                         // スタート／ゴール 3Dゲートモデル表示
    bool showGuideLinesInDrawRoute_ = false;             // DrawRoute中の極薄補助ライン併用トグル
    float gateScale_ = 1.0f;                             // スタート／ゴール 3Dゲート全体スケール
    float completedPathThickness_ = 0.16f;               // 補助ガイド完成ルート線幅
    float drawingPathThickness_ = 0.12f;                 // 補助ガイド描画中ルート線幅
    float circleThickness_ = 0.14f;                      // 補助ガイドサークル枠幅
    float guideLineAlpha_ = 0.28f;                       // 補助ガイド線の不透明度

    Vector4 completedPathColor_ = { 0.12f, 0.88f, 1.0f, 1.0f }; // 鮮やかなシアン
    Vector4 drawingPathColor_ = { 1.0f, 0.78f, 0.20f, 1.0f };   // 描画中のアンバーオレンジ
    Vector4 dangerPathColor_ = { 1.0f, 0.16f, 0.16f, 1.0f };    // 建物接触区間の警告レッド
    Vector4 startCircleColor_ = { 0.18f, 1.0f, 0.42f, 1.0f };   // スタートのエメラルドグリーン
    Vector4 goalCircleColor_ = { 1.0f, 0.22f, 0.26f, 1.0f };    // ゴールの鮮烈レッド

    // 状態追跡変数
    RouteManagerScript* routeMgr_ = nullptr;
    uint32_t lastRouteRevision_ = 0;
    int lastAreaIndex_ = -1;
    size_t lastRawPointCount_ = 0;
    bool wasGoalReached_ = false;
    float perimeterFadeAlpha_ = 1.0f;
    float flowDistanceOffset_ = 0.0f;
    float circleOrbitAngle_ = 0.0f;
    int emitFrameCounter_ = 0;

    static constexpr size_t kGoalBeaconTowerCount = 2;

    std::unique_ptr<ModelObject> startGateModel_;
    std::unique_ptr<ModelObject> goalGateModel_;
    std::unique_ptr<CubeObject> startGlowSign_;
    std::unique_ptr<CubeObject> goalGlowSign_;
    std::unique_ptr<CubeObject> startBeaconCubes_[kGoalBeaconTowerCount];
    std::unique_ptr<CubeObject> goalBeaconCubes_[kGoalBeaconTowerCount];
    std::vector<std::unique_ptr<LineObject>> linePool_;
};
