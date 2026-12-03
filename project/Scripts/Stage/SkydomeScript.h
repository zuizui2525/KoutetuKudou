#pragma once
#include "Engine/Component/ScriptComponent.h"
#include <memory>
#include <string>

class Skydome;

/// <summary>
/// 天球（Skydome）を制御・描画するコンポーネントスクリプト
/// 任意のGameObjectにアタッチすることで天球の背景描画を有効化します。
/// </summary>
class SkydomeScript : public ScriptComponent {
public:
    SkydomeScript();
    ~SkydomeScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void Draw() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 内部で保持している天球描画オブジェクト（Skydome）を取得します。
    /// </summary>
    Skydome* GetSkydome() const { return skydome_.get(); }

    /// <summary>
    /// 天球のY軸自動回転速度（rad/frame）を取得します。
    /// </summary>
    float GetRotationSpeed() const { return rotationSpeed_; }

    /// <summary>
    /// 天球のY軸自動回転速度（rad/frame）を設定します。
    /// </summary>
    void SetRotationSpeed(float speed);

    /// <summary>
    /// 天球のマテリアル乗算カラー（RGBA）を取得します。
    /// </summary>
    const Vector4& GetColor() const { return color_; }

    /// <summary>
    /// 天球のマテリアル乗算カラー（RGBA）を設定します。
    /// </summary>
    void SetColor(const Vector4& color);

    /// <summary>
    /// 天球描画に使用するモデルリソースキーを取得します。
    /// </summary>
    const std::string& GetModelKey() const { return modelKey_; }

    /// <summary>
    /// 天球描画に使用するモデルリソースキーを設定します。
    /// </summary>
    void SetModelKey(const std::string& key);

    /// <summary>
    /// 天球描画に使用するテクスチャリソースキーを取得します。
    /// </summary>
    const std::string& GetTextureKey() const { return textureKey_; }

    /// <summary>
    /// 天球描画に使用するテクスチャリソースキーを設定します。
    /// </summary>
    void SetTextureKey(const std::string& key);

private:
    void EnsureSkydome();

private:
    std::unique_ptr<Skydome> skydome_;
    std::string modelKey_ = "skydome";
    std::string textureKey_ = "skydome";
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    float rotationSpeed_ = 0.002f;
};
