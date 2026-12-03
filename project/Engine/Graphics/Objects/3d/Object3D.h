#pragma once
#include <wrl.h>
#include <d3d12.h>
#include "Engine/Math/MathStructs.h"
#include "Engine/Graphics/RenderStructs.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Debug/IGameObject.h"

class Zuizui;

/// <summary>
/// すべての3D描画オブジェクト（プリミティブ・外部モデル・ライン・テキスト等）の共通基底クラス
/// WVP・マテリアル定数バッファ、親子行列階層、インスペクター連携を提供します。
/// </summary>
class Object3D : public Base3D, public IGameObject {
public:
    virtual ~Object3D();
    /// <summary>WVP・マテリアル定数バッファと初期ライティングモードを初期化します。</summary>
    virtual void Initialize(int lightingMode = 1);
    virtual void Update() override;

    /// <summary>WVP(World, View, Projection)行列の定数バッファを取得します。</summary>
    ID3D12Resource* GetWVPResource() const { return wvpResource_.Get(); }
    /// <summary>マテリアル(材質)の定数バッファを取得します。</summary>
    ID3D12Resource* GetMaterialResource() const { return materialResource_.Get(); }

    /// <summary>3Dトランスフォーム(位置・回転・スケール)への参照を取得します。</summary>
    Transform& GetTransform() { return transform_; }
    /// <summary>スケール(大きさ)への参照を取得します。</summary>
    Vector3& GetScale() { return transform_.scale; }
    /// <summary>回転(オイラー角: ラジアン)への参照を取得します。</summary>
    Vector3& GetRotate() { return transform_.rotate; }
    /// <summary>座標(位置)への参照を取得します。</summary>
    Vector3& GetPosition() { return transform_.translate; }

    /// <summary>UVトランスフォーム(テクスチャのスクロールや拡縮用)への参照を取得します。</summary>
    Transform& GetUVTransform() { return uvTransform_; }
    /// <summary>マテリアルデータ(色や光沢度などの実体)のポインタを取得します。</summary>
    Material* GetMaterialData() { return materialData_; }
    /// <summary>WVPデータ(行列情報の実体)のポインタを取得します。</summary>
    TransformationMatrix* GetWvpData() { return wvpData_; }

    /// <summary>現在のライティング設定を取得します (0:無効, 1:Lambert, 2:HalfLambert)。</summary>
    int GetLightingMode() const { return materialData_ ? materialData_->enableLighting : 0; }
    /// <summary>オブジェクトの基本色(RGBA)を取得します。</summary>
    Vector4 GetColor() const { return materialData_ ? materialData_->color : Vector4{1.0f, 1.0f, 1.0f, 1.0f}; }
    /// <summary>オブジェクトの透明度(0.0f〜1.0f)を取得します。</summary>
    float GetAlpha() const { return materialData_ ? materialData_->color.w : 1.0f; }
    /// <summary>スペキュラ(ハイライト)の鋭さを取得します。</summary>
    float GetShininess() const { return materialData_ ? materialData_->shininess : 30.0f; }
    /// <summary>環境マップの反射係数(0.0fで反射なし, 1.0fで完全反射)を取得します。</summary>
    float GetEnvironmentCoefficient() const { return materialData_ ? materialData_->environmentCoefficient : 0.0f; }
    /// <summary>オブジェクトが現在描画される状態かどうかを取得します。</summary>
    bool GetIsVisible() const { return IsVisible(); }

    // ==========================================
    // Setter (情報設定)
    // ==========================================

    /// <summary>3Dトランスフォーム(位置・回転・スケール)をまとめて設定します。</summary>
    void SetTransform(Transform transform) { transform_ = transform; }
    /// <summary>スケール(大きさ)を設定します (例: Vector3(2,2,2) で2倍)。</summary>
    void SetScale(Vector3 scale) { transform_.scale = scale; }
    /// <summary>回転(オイラー角: ラジアン)を設定します。</summary>
    void SetRotate(Vector3 rotate) { transform_.rotate = rotate; }
    /// <summary>座標(位置)を設定します。</summary>
    void SetPosition(Vector3 position) { transform_.translate = position; }

    /// <summary>オブジェクトの基本色を設定します (R, G, B, A)。</summary>
    void SetColor(const Vector4& color) { if (materialData_) { materialData_->color = color; } }
    /// <summary>オブジェクトの透明度を設定します (0.0f:完全透明 〜 1.0f:不透明)。</summary>
    void SetAlpha(float alpha) { if (materialData_) { materialData_->color.w = alpha; } }
    /// <summary>スペキュラ(ハイライト)の鋭さを設定します (数値が大きいほど鋭いハイライトになります)。</summary>
    void SetShininess(float shininess) { if (materialData_) { materialData_->shininess = shininess; } }
    /// <summary>環境マップの反射係数を設定します (0.0f:反射なし 〜 1.0f:完全反射(鏡面))。</summary>
    void SetEnvironmentCoefficient(float coef) { if (materialData_) { materialData_->environmentCoefficient = coef; } }
    /// <summary>オブジェクトの表示/非表示を切り替えます (falseで描画されなくなります)。</summary>
    void SetIsVisible(bool isVisible) { SetVisible(isVisible); }
    /// <summary>ライティングの種類を設定します (0:無効, 1:Lambert(通常), 2:HalfLambert(暗部を明るく))。</summary>
    void SetLightingMode(int lightingMode) {
        if (materialData_) {
            materialData_->enableLighting = lightingMode;
        }
    }

    /// <summary>親となる Object3D ポインタを設定します。</summary>
    void SetParent(Object3D* parent) { parent_ = parent; }
    /// <summary>現在設定されている親 Object3D ポインタを取得します。</summary>
    Object3D* GetParent() const { return parent_; }
    /// <summary>外部から親ワールド行列ポインタを直接指定します（ボーン追従等）。</summary>
    void SetParentMatrix(const Matrix4x4* parentMatrix) { parentMatrix_ = parentMatrix; }
    /// <summary>現在設定されている親ワールド行列ポインタを取得します。</summary>
    const Matrix4x4* GetParentMatrix() const { return parentMatrix_; }
    /// <summary>最新のワールド変換行列を取得します。</summary>
    const Matrix4x4& GetWorldMatrix() const { return matWorld_; }
    /// <summary>ワールド行列から抽出したワールド座標を取得します。</summary>
    Vector3 GetWorldPosition() const;

    /// <summary>ヒエラルキーへの自動登録を制御します（コンポーネント内部メッシュの場合は false に設定）。</summary>
    void SetAutoRegisterHierarchy(bool autoRegister) { autoRegisterHierarchy_ = autoRegister; }
    /// <summary>ヒエラルキーへ自動登録される設定かを返します。</summary>
    bool IsAutoRegisterHierarchy() const { return autoRegisterHierarchy_; }

    /// <summary>スタジオ等の独立オフスクリーン描画用に一時的なカメラ行列オーバーライドを設定します。</summary>
    static void SetCameraMatrixOverride(const Matrix4x4* viewMatrix, const Matrix4x4* projMatrix);
    /// <summary>一時的なカメラ行列オーバーライドを解除します。</summary>
    static void ClearCameraMatrixOverride();

    void DrawInspector() override;

protected:
    // ImGui
    void ImGuiSRTControl(const std::string& name);
    void ImGuiLightingControl(const std::string& name);

    // GPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

    // CPU 側 Transform
    Transform transform_{};
    Transform uvTransform_{};
    Material* materialData_ = nullptr;
    TransformationMatrix* wvpData_ = nullptr;

    // 親オブジェクトとワールド行列
    Object3D* parent_ = nullptr;
    const Matrix4x4* parentMatrix_ = nullptr;
    Matrix4x4 matWorld_ = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    bool autoRegisterHierarchy_ = true;
};
