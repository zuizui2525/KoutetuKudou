#pragma once
#include "Engine/Graphics/Objects/2d/Sprite/SpriteObject.h"
#include "Engine/Graphics/Objects/2d/Line/Line2DObject.h"
#include "Engine/Graphics/Objects/2d/Text/TextObject2D.h"
#include "Engine/Graphics/Text/TextTextureGenerator.h"
#include "Engine/Debug/SceneHierarchy.h"
#include "Engine/Math/MathStructs.h"
#include <memory>
#include <string>

/// <summary>
/// 2D HUDスクリプト（UpgradeHudScript / CombatHudScript 等）で共通利用する
/// DirectX 2Dオブジェクト生成・矩形背景・4辺枠線・テキスト描画ユーティリティ群。
/// </summary>
namespace Hud2DUtils {

constexpr int kBorderEdgeCount = 4;
constexpr int kTextAlignCenter = 1;
constexpr float kZeroCoord = 0.0f;
constexpr float kHalfRatio = 0.5f;
constexpr float kKeepCurrentThickness = -1.0f;
constexpr const char* kWhiteTextureName = "white";

/// <summary>
/// エディタヒエラルキー未登録状態の 2D スプライトを生成・初期化します。
/// </summary>
inline std::unique_ptr<SpriteObject> CreateSprite() {
    auto sprite = std::make_unique<SpriteObject>();
    sprite->Initialize();
    SceneHierarchy::GetInstance()->Unregister(sprite.get());
    return sprite;
}

/// <summary>
/// エディタヒエラルキー未登録状態の 2D ラインを生成・初期化し、線幅を設定します。
/// </summary>
inline std::unique_ptr<Line2DObject> CreateLine(float thickness) {
    auto line = std::make_unique<Line2DObject>();
    line->Initialize();
    SceneHierarchy::GetInstance()->Unregister(line.get());
    line->SetThickness(thickness);
    return line;
}

/// <summary>
/// エディタヒエラルキー未登録状態の 2D テキストオブジェクトを生成・初期化します。
/// </summary>
inline std::unique_ptr<TextObject2D> CreateText() {
    auto textObj = std::make_unique<TextObject2D>();
    textObj->Initialize();
    SceneHierarchy::GetInstance()->Unregister(textObj.get());
    return textObj;
}

/// <summary>
/// 矩形の4辺枠線用ライン配列（4本）を一括生成・初期化します。
/// </summary>
inline void InitBorders(std::unique_ptr<Line2DObject>(&borders)[kBorderEdgeCount], float thickness) {
    for (int i = 0; i < kBorderEdgeCount; ++i) {
        borders[i] = CreateLine(thickness);
    }
}

/// <summary>
/// 指定矩形・カラーで 2D スプライトを配置・更新・描画します。
/// </summary>
inline void DrawSprite(
    SpriteObject* sprite,
    float x,
    float y,
    float width,
    float height,
    const Vector4& color
) {
    if (!sprite) return;
    sprite->SetPosition({ x, y, kZeroCoord });
    sprite->SetSize(width, height);
    sprite->GetMaterialData()->color = color;
    sprite->Update();
    sprite->Draw(kWhiteTextureName, true);
}

/// <summary>
/// 矩形の4辺枠線を配置・更新・描画します（thickness > 0 の場合のみ線幅も更新）。
/// </summary>
inline void DrawBorders(
    std::unique_ptr<Line2DObject>(&borders)[kBorderEdgeCount],
    float x,
    float y,
    float width,
    float height,
    const Vector4& color,
    float thickness = kKeepCurrentThickness
) {
    if (!borders[0] || !borders[1] || !borders[2] || !borders[3]) return;
    borders[0]->SetPoints({ x, y }, { x + width, y });
    borders[1]->SetPoints({ x, y + height }, { x + width, y + height });
    borders[2]->SetPoints({ x, y }, { x, y + height });
    borders[3]->SetPoints({ x + width, y }, { x + width, y + height });
    for (int i = 0; i < kBorderEdgeCount; ++i) {
        if (thickness > kZeroCoord) {
            borders[i]->SetThickness(thickness);
        }
        borders[i]->GetMaterialData()->color = color;
        borders[i]->Update();
        borders[i]->Draw(kWhiteTextureName, true);
    }
}

/// <summary>
/// テキストを生成し、指定矩形内の中央へ配置して描画します（areaHeight &lt;= 0 の場合は areaY を上端として水平中央配置）。
/// </summary>
inline float DrawTextCentered(
    TextObject2D* textObj,
    TextTextureGenerator* textGen,
    const std::string& text,
    const char* fontName,
    float fontSize,
    float areaX,
    float areaY,
    float areaWidth,
    float areaHeight,
    const Vector4& color,
    bool isBold = true
) {
    if (!textObj || !textGen) return kZeroCoord;
    textGen->Generate(text, fontName, fontSize, kTextAlignCenter, isBold, false, false);
    float tw = static_cast<float>(textGen->GetWidth());
    float th = static_cast<float>(textGen->GetHeight());
    float drawX = areaX + (areaWidth - tw) * kHalfRatio;
    float drawY = (areaHeight > kZeroCoord) ? (areaY + (areaHeight - th) * kHalfRatio) : areaY;
    textObj->SetSize(tw, th);
    textObj->SetPosition({ drawX, drawY, kZeroCoord });
    textObj->SetColor(color);
    textObj->Update();
    textObj->Draw(textGen->GetGpuHandle(), true);
    return th;
}

} // namespace Hud2DUtils
