#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>

class Object3D;

/// <summary>
/// 3Dメッシュ描画を担うコンポーネント (Unity/UnrealライクなMeshRenderer)
/// </summary>
class MeshRendererComponent : public IComponent {
public:
    /// <summary>
    /// 描画対象の3Dプリミティブおよびモデル形状種別
    /// </summary>
    enum class MeshType {
        Cube,
        Sphere,
        Pyramid,
        TriangularPyramid,
        Triangle,
        Square,
        Cylinder,
        Cone,
        Ring,
        Hemisphere,
        Model,
        Line,
        FlatRing,
        CylinderEffect
    };

    MeshRendererComponent();
    ~MeshRendererComponent() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "MeshRenderer"; }

    /// <summary>現在のメッシュ形状種別を取得します。</summary>
    MeshType GetMeshType() const { return meshType_; }
    /// <summary>メッシュ形状種別を変更し、内部の 3D 描画オブジェクトを再構築します。</summary>
    void SetMeshType(MeshType type);

    /// <summary>使用しているテクスチャキーを取得します。</summary>
    const std::string& GetTextureKey() const { return textureKey_; }
    /// <summary>描画に使用するテクスチャキーを設定します。</summary>
    void SetTextureKey(const std::string& key) { textureKey_ = key; }

    /// <summary>MeshType::Model 時に使用するモデルキーを取得します。</summary>
    const std::string& GetModelKey() const { return modelKey_; }
    /// <summary>MeshType::Model 時に使用するモデルキーを設定します。</summary>
    void SetModelKey(const std::string& key) { modelKey_ = key; }

    /// <summary>環境マップ（キューブマップ）のテクスチャキーを取得します。</summary>
    const std::string& GetEnvMapKey() const { return envMapKey_; }
    /// <summary>環境マップのテクスチャキーを設定します。</summary>
    void SetEnvMapKey(const std::string& key) { envMapKey_ = key; }

    /// <summary>マテリアル乗算カラー（RGBA）を取得します。</summary>
    const Vector4& GetColor() const { return color_; }
    /// <summary>マテリアル乗算カラー（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color);

    /// <summary>ライティングモード（0: None / 1: Lambert / 2: HalfLambert）を取得します。</summary>
    int GetLightingMode() const { return lightingMode_; }
    /// <summary>ライティングモードを設定します。</summary>
    void SetLightingMode(int mode);

    /// <summary>スペキュラ光沢度（Shininess）を取得します。</summary>
    float GetShininess() const { return shininess_; }
    /// <summary>スペキュラ光沢度（Shininess）を設定します。</summary>
    void SetShininess(float shininess);

    /// <summary>環境マップの反射係数（0.0〜1.0）を取得します。</summary>
    float GetEnvironmentCoefficient() const { return environmentCoefficient_; }
    /// <summary>環境マップの反射係数を設定します。</summary>
    void SetEnvironmentCoefficient(float coef);

    /// <summary>テクスチャ UV タイリング倍率（U, V）を取得します。</summary>
    const Vector2& GetUvScale() const { return uvScale_; }
    /// <summary>テクスチャ UV タイリング倍率（U, V）を設定します。</summary>
    void SetUvScale(const Vector2& uvScale);

    /// <summary>コンポーネント固有のローカルオフセット Transform への参照を取得します。</summary>
    Transform& GetOffset() { return offset_; }
    /// <summary>コンポーネント固有のローカルオフセット Transform への const 参照を取得します。</summary>
    const Transform& GetOffset() const { return offset_; }
    /// <summary>コンポーネント固有のローカルオフセット Transform を設定します。</summary>
    void SetOffset(const Transform& offset) { offset_ = offset; }

    /// <summary>再生対象アニメーションキーを取得します。</summary>
    const std::string& GetAnimationKey() const { return animationKey_; }
    /// <summary>再生対象アニメーションキーを設定します。</summary>
    void SetAnimationKey(const std::string& key);

    /// <summary>スケルタルアニメーションが現在再生中であるかを取得します。</summary>
    bool IsAnimationPlaying() const { return isAnimationPlaying_; }
    /// <summary>スケルタルアニメーションの再生・停止状態を設定します。</summary>
    void SetAnimationPlaying(bool play);

    /// <summary>デバッグ用スケルトン（ボーン）可視化が有効であるかを取得します。</summary>
    bool IsShowSkeleton() const { return showSkeleton_; }
    /// <summary>デバッグ用スケルトン可視化の有効・無効を設定します。</summary>
    void SetShowSkeleton(bool show);

private:
    void RecreateMeshObject();

private:
    MeshType meshType_ = MeshType::Cube;
    std::unique_ptr<Object3D> meshObject_;

    Transform offset_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };

    inline static const std::string kDefaultTexturePath = "resources/Textures/white.png";
    inline static const std::string kDefaultModelPath = "resources/obj/cube/cube.obj";

    std::string textureKey_ = kDefaultTexturePath;
    std::string modelKey_ = kDefaultModelPath;
    std::string envMapKey_ = "";
    std::string animationKey_ = "";
    bool isAnimationPlaying_ = false;
    bool showSkeleton_ = false;
    bool hasBeenDrawn_ = false;

    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    int lightingMode_ = 2; // 0:None, 1:Lambert, 2:HalfLambert (デフォルト: HalfLambert)
    float shininess_ = 30.0f;
    float environmentCoefficient_ = 1.0f; // 環境マップ反射係数 (デフォルト: 1.0f)
    Vector2 uvScale_ = { 1.0f, 1.0f };
};
