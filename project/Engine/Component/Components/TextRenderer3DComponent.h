#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Graphics/Objects/3d/Text/TextObject3D.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>

class TextTextureGenerator;

/// <summary>
/// 3D空間へのテキスト描画を担うコンポーネント（ビルボード方式選択可能）。
/// 看板、3Dラベル、キャラクター頭上ネームタグ、浮遊ダメージ表示などを実現します。
/// </summary>
class TextRenderer3DComponent : public IComponent {
public:
    TextRenderer3DComponent();
    ~TextRenderer3DComponent() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "TextRenderer3D"; }

    /// <summary>表示するテキスト文字列（UTF-8）を取得します。</summary>
    const std::string& GetText() const { return text_; }
    /// <summary>表示するテキスト文字列（UTF-8）を設定します。</summary>
    void SetText(const std::string& text);

    /// <summary>使用するフォントファミリ名を取得します。</summary>
    const std::string& GetFontName() const { return fontName_; }
    /// <summary>使用するフォントファミリ名を設定します。</summary>
    void SetFontName(const std::string& fontName);

    /// <summary>フォントサイズ（px）を取得します。</summary>
    float GetFontSize() const { return fontSize_; }
    /// <summary>フォントサイズ（px）を設定します。</summary>
    void SetFontSize(float fontSize);

    /// <summary>テキスト本体カラー（RGBA）を取得します。</summary>
    const Vector4& GetColor() const { return color_; }
    /// <summary>テキスト本体カラー（RGBA）を設定します。</summary>
    void SetColor(const Vector4& color);

    /// <summary>テキスト揃え（0: 左 / 1: 中央 / 2: 右）を取得します。</summary>
    int GetAlignment() const { return alignment_; }
    /// <summary>テキスト揃え（0: 左 / 1: 中央 / 2: 右）を設定します。</summary>
    void SetAlignment(int alignment);

    /// <summary>太字（Bold）が有効であるかを取得します。</summary>
    bool IsBold() const { return isBold_; }
    /// <summary>太字（Bold）の有効・無効を設定します。</summary>
    void SetBold(bool bold);

    /// <summary>斜体（Italic）が有効であるかを取得します。</summary>
    bool IsItalic() const { return isItalic_; }
    /// <summary>斜体（Italic）の有効・無効を設定します。</summary>
    void SetItalic(bool italic);

    /// <summary>アウトライン（縁取り）描画が有効であるかを取得します。</summary>
    bool IsOutlineEnabled() const { return enableOutline_; }
    /// <summary>アウトライン（縁取り）描画の有効・無効を設定します。</summary>
    void SetOutlineEnabled(bool enable);

    /// <summary>アウトラインカラー（RGBA）を取得します。</summary>
    const Vector4& GetOutlineColor() const { return outlineColor_; }
    /// <summary>アウトラインカラー（RGBA）を設定します。</summary>
    void SetOutlineColor(const Vector4& color);

    /// <summary>アウトラインの太さ（px）を取得します。</summary>
    float GetOutlineWidth() const { return outlineWidth_; }
    /// <summary>アウトラインの太さ（px）を設定します。</summary>
    void SetOutlineWidth(float width);

    /// <summary>3Dテキストのビルボード追従モードを取得します。</summary>
    TextObject3D::BillboardMode GetBillboardMode() const { return billboardMode_; }
    /// <summary>3Dテキストのビルボード追従モードを設定します。</summary>
    void SetBillboardMode(TextObject3D::BillboardMode mode);

    /// <summary>1ピクセルあたりの3Dワールド変換スケールを取得します。</summary>
    float GetWorldScale() const { return worldScale_; }
    /// <summary>1ピクセルあたりの3Dワールド変換スケールを設定します。</summary>
    void SetWorldScale(float scale);

    /// <summary>ライティングモード（0: 無効 / 1: Lambert / 2: HalfLambert）を取得します。</summary>
    int GetLightingMode() const { return enableLighting_; }
    /// <summary>ライティングモードを設定します。</summary>
    void SetLightingMode(int mode);

    /// <summary>ローカルオフセット Transform への参照を取得します。</summary>
    Transform& GetOffset() { return offset_; }
    /// <summary>ローカルオフセット Transform への const 参照を取得します。</summary>
    const Transform& GetOffset() const { return offset_; }
    /// <summary>ローカルオフセット Transform を設定します。</summary>
    void SetOffset(const Transform& offset) { offset_ = offset; }

private:
    void UpdateTextTexture();

private:
    std::unique_ptr<TextObject3D> textObject_;
    std::unique_ptr<TextTextureGenerator> textureGenerator_;

    Transform offset_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };

    std::string text_ = "3D Text";
    std::string fontName_ = "Yu Gothic UI";
    float fontSize_ = 48.0f;
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    int alignment_ = 1; // デフォルト中央揃え
    bool isBold_ = false;
    bool isItalic_ = false;

    // アウトライン
    bool enableOutline_ = false;
    Vector4 outlineColor_ = { 0.0f, 0.0f, 0.0f, 1.0f };
    float outlineWidth_ = 2.0f;

    TextObject3D::BillboardMode billboardMode_ = TextObject3D::BillboardMode::AllAxis;
    float worldScale_ = 0.02f; // 1ピクセルあたりの3Dワールド単位 (0.02f = 100pxあたり2.0m)
    int enableLighting_ = 0;   // デフォルト: ライティング無効で明るく描画

    bool isTextureDirty_ = true;
};
