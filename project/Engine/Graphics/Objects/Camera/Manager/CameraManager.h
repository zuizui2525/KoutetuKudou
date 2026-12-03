#pragma once
#include <map>
#include <string>
#include <memory>
#include <d3d12.h>
#include <wrl.h>
#include "Engine/Graphics/Objects/Camera/Base/BaseCamera.h"

/// <summary>
/// シーン内の全カメラの登録・切り替え・シェイク演出・2D/3D行列およびGPU定数バッファを統括管理するクラス
/// </summary>
class CameraManager {
public:
    /// <summary>
    /// シェーダへ転送するカメラ用GPU定数バッファ構造体
    /// </summary>
    struct CameraForGPU {
        Matrix4x4 view;
        Matrix4x4 projection;
        Vector3 worldPosition;
        float padding;
    };

    /// <summary>GPU定数バッファと2D正射影行列を初期化します。</summary>
    void Initialize();
    /// <summary>アクティブカメラおよびシェイク演出を更新し、GPU定数バッファへ転送します。</summary>
    void Update();
    /// <summary>カメラ一覧・切替用のImGuiコントロールを描画します。</summary>
    void ImGuiControl();
    /// <summary>登録されているカメラ一覧とアクティブカメラ参照をクリアします。</summary>
    void Clear();

    /// <summary>カメラ管理ウィンドウ表示フラグへのポインタを取得します。</summary>
    static bool* GetShowWindowPtr() { return &showWindow_; }
    /// <summary>カメラ管理ウィンドウが開いているかを返します。</summary>
    static bool IsWindowOpen() { return showWindow_; }
    /// <summary>カメラ管理ウィンドウの開閉状態を設定します。</summary>
    static void SetWindowOpen(bool open) { showWindow_ = open; }

    // --- カメラ管理定数 (マジックストリング排除) ---
    static inline const std::string kEditorCameraName = "Editor";
    static inline const std::string kZoomCameraName = "Zoom";
    static inline const std::string kDefaultCameraName = "Camera";
    static inline const std::string kMainCameraName = "Main";
    static inline const std::string kMapStudioCameraName = "MapStudioCamera";

    /// <summary>指定名でカメラを登録します。</summary>
    void AddCamera(const std::string& name, std::shared_ptr<BaseCamera> camera);
    /// <summary>指定名のカメラを登録解除します。</summary>
    void RemoveCamera(const std::string& name);
    /// <summary>指定名のカメラをアクティブカメラへ切り替えます。</summary>
    void SetActiveCamera(const std::string& name, bool log = true);
    /// <summary>現在アクティブなカメラポインタを取得します。</summary>
    BaseCamera* GetActiveCamera() { return activeCamera_; }
    /// <summary>現在アクティブなカメラの登録名を取得します。</summary>
    std::string GetActiveCameraName() const {
        for (const auto& [name, camera] : cameras_) {
            if (camera.get() == activeCamera_) {
                return name;
            }
        }
        return "";
    }
    /// <summary>指定名のカメラが登録済みかを返します。</summary>
    bool HasCamera(const std::string& name) const {
        return cameras_.find(name) != cameras_.end();
    }
    /// <summary>指定名のカメラポインタを取得します（未登録時は nullptr）。</summary>
    BaseCamera* GetCamera(const std::string& name) {
        auto it = cameras_.find(name);
        return (it != cameras_.end()) ? it->second.get() : nullptr;
    }

    /// <summary>
    /// シーン内のデフォルトゲームカメラ名を取得（"Camera" -> "Main" -> その他ゲームカメラの優先順）
    /// </summary>
    std::string GetDefaultGameCameraName() const {
        if (HasCamera(kDefaultCameraName)) return kDefaultCameraName;
        if (HasCamera(kMainCameraName)) return kMainCameraName;
        for (const auto& [name, camera] : cameras_) {
            if (name != kEditorCameraName && name != kZoomCameraName && camera) {
                return name;
            }
        }
        return "";
    }

    /// <summary>指定強度・継続時間（秒）で画面カメラシェイク演出を開始します。</summary>
    void TriggerShake(float intensity, float duration);

    /// <summary>アクティブカメラの3Dビュー行列（シェイク演出中はシェイク合成後行列）を取得します。</summary>
    const Matrix4x4& GetViewMatrix3D() const {
        if (!activeCamera_) {
            static const Matrix4x4 identity = {
                1,0,0,0,
                0,1,0,0,
                0,0,1,0,
                0,0,0,1
            };
            return identity;
        }
        // シェイク演出中かつ有効な合成行列が存在する場合のみシェイク後行列を返す
        if (shakeTimer_ > 0.0f && currentViewMatrix3D_.m[3][3] != 0.0f) {
            return currentViewMatrix3D_;
        }
        return activeCamera_->GetViewMatrix();
    }
    /// <summary>アクティブカメラの3D射影行列を取得します。</summary>
    const Matrix4x4& GetProjectionMatrix3D() const {
        if (!activeCamera_) {
            static const Matrix4x4 identity = {
                1,0,0,0,
                0,1,0,0,
                0,0,1,0,
                0,0,0,1
            };
            return identity;
        }
        return activeCamera_->GetProjectionMatrix();
    }

    /// <summary>2D描画用のビュー行列を取得します。</summary>
    const Matrix4x4& GetViewMatrix2D() const { return viewMatrix2D_; }
    /// <summary>2D描画用の正射影行列を取得します。</summary>
    const Matrix4x4& GetProjectionMatrix2D() const { return projectionMatrix2D_; }
    /// <summary>2D描画用の正射影行列を設定します。</summary>
    void SetProjectionMatrix2D(const Matrix4x4& projection) { projectionMatrix2D_ = projection; }

    /// <summary>カメラ定数バッファのGPU仮想アドレスを取得します。</summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const { return resource_->GetGPUVirtualAddress(); }
    /// <summary>登録されている全カメラの射影行列を指定アスペクト比で再計算します。</summary>
    void UpdateAllProjection(float aspect);

private:
    static inline bool showWindow_ = false;

    std::map<std::string, std::shared_ptr<BaseCamera>> cameras_;
    BaseCamera* activeCamera_ = nullptr;

    // 2D用行列
    Matrix4x4 viewMatrix2D_;
    Matrix4x4 projectionMatrix2D_;

    // 3Dシェイク合成後ビュー行列
    Matrix4x4 currentViewMatrix3D_ = {};

    // カメラシェイクパラメータ
    float shakeTimer_ = 0.0f;
    float shakeDuration_ = 0.0f;
    float shakeIntensity_ = 0.0f;

    // 定数バッファ関連
    Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
    CameraForGPU* data_ = nullptr;
};
