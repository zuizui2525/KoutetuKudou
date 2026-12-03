#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>

class SpriteObject;
class Triangle2DObject;
class Circle2DObject;
class Ring2DObject;
class Line2DObject;

/// <summary>
/// 2Dオブジェクト（スプライト、幾何プリミティブ）描画を担うコンポーネント (Unityライクな2Dレンダラー)
/// </summary>
class SpriteRendererComponent : public IComponent {
public:
    /// <summary>
    /// 描画対象の2D図形種別
    /// </summary>
    enum class ShapeType {
        Sprite,
        Triangle,
        Circle,
        Ring,
        Line
    };

    SpriteRendererComponent();
    ~SpriteRendererComponent() override;

    void Initialize() override;
    void Update() override;
    void Draw2D() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "SpriteRenderer"; }

    /// <summary>現在の2D図形種別を取得します。</summary>
    ShapeType GetShapeType() const { return shapeType_; }
    /// <summary>2D図形種別を変更し、内部の 2D 描画オブジェクトを再構築します。</summary>
    void SetShapeType(ShapeType type);

    /// <summary>描画に使用するテクスチャキーを取得します。</summary>
    const std::string& GetTextureKey() const { return textureKey_; }
    /// <summary>描画に使用するテクスチャキーを設定します。</summary>
    void SetTextureKey(const std::string& key) { textureKey_ = key; }

    /// <summary>スプライト／三角形の描画サイズ（幅・高さ px）を取得します。</summary>
    const Vector2& GetSize() const { return size_; }
    /// <summary>スプライト／三角形の描画サイズ（幅・高さ px）を設定します。</summary>
    void SetSize(const Vector2& size);

    /// <summary>円／リングの外径（px）を取得します。</summary>
    float GetRadius() const { return radius_; }
    /// <summary>円／リングの外径（px）を設定します。</summary>
    void SetRadius(float radius);

    /// <summary>リングの内径（px）を取得します。</summary>
    float GetInnerRadius() const { return innerRadius_; }
    /// <summary>リングの内径（px）を設定します。</summary>
    void SetInnerRadius(float innerRadius);

    /// <summary>2D線分の始点ローカル座標を取得します。</summary>
    const Vector2& GetLineStart() const { return lineStart_; }
    /// <summary>2D線分の始点ローカル座標を設定します。</summary>
    void SetLineStart(const Vector2& start);

    /// <summary>2D線分の終点ローカル座標を取得します。</summary>
    const Vector2& GetLineEnd() const { return lineEnd_; }
    /// <summary>2D線分の終点ローカル座標を設定します。</summary>
    void SetLineEnd(const Vector2& end);

    /// <summary>2D線分の太さ（px）を取得します。</summary>
    float GetLineThickness() const { return lineThickness_; }
    /// <summary>2D線分の太さ（px）を設定します。</summary>
    void SetLineThickness(float thickness);

    /// <summary>描画カラー（RGBA）を取得します。</summary>
    const Vector4& GetColor() const { return color_; }
    /// <summary>描画カラー（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color);

    /// <summary>コンポーネント固有のローカルオフセット Transform への参照を取得します。</summary>
    Transform& GetOffset() { return offset_; }
    /// <summary>コンポーネント固有のローカルオフセット Transform への const 参照を取得します。</summary>
    const Transform& GetOffset() const { return offset_; }
    /// <summary>コンポーネント固有のローカルオフセット Transform を設定します。</summary>
    void SetOffset(const Transform& offset) { offset_ = offset; }

private:
    void RecreateShapeObject();

private:
    ShapeType shapeType_ = ShapeType::Sprite;

    Transform offset_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };

    std::unique_ptr<SpriteObject> spriteObject_;
    std::unique_ptr<Triangle2DObject> triangleObject_;
    std::unique_ptr<Circle2DObject> circleObject_;
    std::unique_ptr<Ring2DObject> ringObject_;
    std::unique_ptr<Line2DObject> lineObject_;

    inline static const std::string kDefaultTexturePath = "resources/Textures/white.png";

    std::string textureKey_ = kDefaultTexturePath;
    Vector2 size_ = { 100.0f, 100.0f };
    float radius_ = 50.0f;
    float innerRadius_ = 35.0f;
    Vector2 lineStart_ = { 0.0f, 0.0f };
    Vector2 lineEnd_ = { 150.0f, 0.0f };
    float lineThickness_ = 4.0f;
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
};
