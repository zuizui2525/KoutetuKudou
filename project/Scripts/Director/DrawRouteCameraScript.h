#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"

class RouteManagerScript;

/// <summary>
/// ルート手書きフェーズ（DrawRoute）中の3Dマップカメラ（自動パノラマ展望 ⇔ 自由操作）を制御するスクリプトコンポーネント
/// </summary>
class DrawRouteCameraScript : public ScriptComponent {
public:
    /// <summary>
    /// ルート手書きフェーズ中の3Dカメラ制御モード
    /// </summary>
    enum class Mode {
        AutoOrbit, // 自動パノラマ見回しカメラ
        FreeRoam   // 自由操作カメラ（左ドラッグ回転・WASD移動・Q/E＆ホイール上下）
    };

    DrawRouteCameraScript();
    ~DrawRouteCameraScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// シーン上でアクティブな DrawRouteCameraScript のインスタンスを取得します。
    /// </summary>
    static DrawRouteCameraScript* GetInstance() { return sInstance_; }

    /// <summary>
    /// エリア開始（DrawRoute遷移）時に自動パノラマ視点へ初期化し、初期カメラ姿勢を即時反映します。
    /// </summary>
    /// <param name="routeMgr">ルートマネージャ参照（省略時はシーンから自動解決）</param>
    void ResetForArea(RouteManagerScript* routeMgr = nullptr);

    /// <summary>
    /// カメラモード（自動見回し ⇔ 自由操作）を切り替えます（自由操作へ移行時は現在の自動見回し姿勢を引き継ぎます）。
    /// </summary>
    void ToggleMode();

    /// <summary>
    /// 現在のモードに応じてDrawRouteカメラを1フレーム更新します。
    /// </summary>
    /// <param name="isMouseInGameView">マウスカーソルがゲームビュー内にある場合 true</param>
    /// <param name="allowDragRotate">3Dビュー上での左ドラッグ回転・ホイール操作を許可する場合 true</param>
    void UpdateCamera(bool isMouseInGameView, bool allowDragRotate);

    /// <summary>
    /// 現在のカメラ制御モードを取得します。
    /// </summary>
    Mode GetMode() const { return mode_; }

    /// <summary>
    /// 現在自由操作モード（FreeRoam）であるかを取得します。
    /// </summary>
    bool IsFreeRoam() const { return mode_ == Mode::FreeRoam; }

    /// <summary>
    /// 現在のカメラワールド座標を取得します。
    /// </summary>
    const Vector3& GetCameraPosition() const { return currentPos_; }

    /// <summary>
    /// 現在のカメラ回転角（オイラー角・rad）を取得します。
    /// </summary>
    const Vector3& GetCameraRotation() const { return currentRot_; }

private:
    void ResolveRouteManager();

    /// <summary>
    /// 3Dマップ自動パノラマ展望カメラを更新します。
    /// </summary>
    /// <param name="pauseOrbit">タイマーを進めず現在位相のカメラ姿勢のみ再計算する場合 true</param>
    void UpdateAutoOrbit(bool pauseOrbit);

    /// <summary>
    /// 自由操作カメラ（左ドラッグ回転・WASD移動・Q/E＆ホイール上下）を更新します。
    /// </summary>
    /// <param name="allowDragRotate">UI外での左ドラッグ回転およびホイール高度操作を許可する場合 true</param>
    void UpdateFreeRoam(bool allowDragRotate);

    /// <summary>
    /// 算出した現在位置・回転をアクティブカメラへ即時適用します。
    /// </summary>
    void ApplyToActiveCamera() const;

private:
    // 自動パノラマ見回しカメラ定数 (マジックナンバー排除)
    static constexpr float kDrawCamOrbitRadius = 78.0f;         // エリア中央からの水平パノラマ距離 (m)
    static constexpr float kDrawCamBaseHeight = 45.0f;          // 基準高度 (m)
    static constexpr float kDrawCamHeightAmp = 7.0f;            // 高度の上下うねり幅 (m)
    static constexpr float kDrawCamSwingSpeed = 0.008f;         // パノラマ自動見回し速度 (rad/frame)
    static constexpr float kDrawCamMaxSwingAngle = 0.73f;       // 左右最大スウィング角度 (約±42度)
    static constexpr float kDrawCamLookZSlideAmp = 18.0f;       // 注視点の前後スライド幅 (m)
    static constexpr float kDrawCamLookY = 4.0f;                // 注視点の高さ (m)
    static constexpr float kLookSlideFreqRatio = 0.65f;         // 注視点前後スライドの周波数倍率
    static constexpr float kHeightWaveFreqRatio = 1.35f;        // 高度うねりの周波数倍率

    // 自由操作カメラ定数 (マジックナンバー排除)
    static constexpr int kDragRotateMouseButton = 0;            // 左クリックドラッグ
    static constexpr float kFreeCamMoveSpeed = 0.85f;           // 自由カメラ水平移動速度 (m/frame)
    static constexpr float kFreeCamVerticalSpeed = 0.65f;       // 自由カメラ上下移動速度 (m/frame)
    static constexpr float kFreeCamWheelSpeed = 0.03f;          // マウスホイール高度ズーム係数
    static constexpr float kFreeCamRotateSensitivity = 0.0045f; // 左ドラッグ視点旋回感度 (rad/px)
    static constexpr float kFreeCamMinHeight = 8.0f;            // 自由カメラ最低高度 (m)
    static constexpr float kFreeCamMaxHeight = 95.0f;           // 自由カメラ最高高度 (m)
    static constexpr float kFreeCamMinPitch = 0.05f;            // 自由カメラ最小ピッチ角 (rad)
    static constexpr float kFreeCamMaxPitch = 1.48f;            // 自由カメラ最大見下ろしピッチ角 (rad)
    static constexpr float kFreeCamBoundX = 65.0f;              // 自由カメラ水平X移動限界 (m)
    static constexpr float kFreeCamBoundZMargin = 50.0f;        // 自由カメラエリア前後Z余白 (m)

    // 状態メンバ変数
    static DrawRouteCameraScript* sInstance_;
    RouteManagerScript* routeMgr_ = nullptr;
    Mode mode_ = Mode::AutoOrbit;
    float orbitTimer_ = 0.0f;
    Vector3 currentPos_{};
    Vector3 currentRot_{};
};
