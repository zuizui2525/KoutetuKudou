#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>

class TextObject2D;
class TextTextureGenerator;

/// <summary>
/// 2Dテキスト描画を担うコンポーネント (Unityライクな2Dテキストレンダラー)。
/// GameObject にアタッチすることで、スクリーン空間上に任意のテキストを描画します。
/// </summary>
class TextRenderer2DComponent : public IComponent {
public:
    TextRenderer2DComponent();
    ~TextRenderer2DComponent() override;

    void Initialize() override;
    void Update() override;
    void Draw2D() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "TextRenderer2D"; }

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

    /// <summary>生成済みテキストテクスチャの描画幅（px）を取得します。</summary>
    float GetWidth() const;
    /// <summary>生成済みテキストテクスチャの描画高さ（px）を取得します。</summary>
    float GetHeight() const;

    /// <summary>スクリーン絶対座標モード（親 3D Transform を無視して Offset を2Dピクセル座標として扱うか）を取得します。</summary>
    bool IsScreenSpace() const { return isScreenSpace_; }
    /// <summary>スクリーン絶対座標モードの有効・無効を設定します。</summary>
    void SetScreenSpace(bool screenSpace) { isScreenSpace_ = screenSpace; }

    /// <summary>ローカルオフセット Transform への参照を取得します。</summary>
    Transform& GetOffset() { return offset_; }
    /// <summary>ローカルオフセット Transform への const 参照を取得します。</summary>
    const Transform& GetOffset() const { return offset_; }
    /// <summary>ローカルオフセット Transform を設定します。</summary>
    void SetOffset(const Transform& offset) { offset_ = offset; }

private:
    void UpdateTextTexture();

private:
    std::unique_ptr<TextObject2D> textObject_;
    std::unique_ptr<TextTextureGenerator> textureGenerator_;

    Transform offset_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    bool isScreenSpace_ = false;

    std::string text_ = "Text";
    std::string fontName_ = "Yu Gothic UI";
    float fontSize_ = 32.0f;
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    int alignment_ = 0; // 0: Left, 1: Center, 2: Right
    bool isBold_ = false;
    bool isItalic_ = false;

    // アウトライン
    bool enableOutline_ = false;
    Vector4 outlineColor_ = { 0.0f, 0.0f, 0.0f, 1.0f };
    float outlineWidth_ = 2.0f;

    bool isTextureDirty_ = true;
};
