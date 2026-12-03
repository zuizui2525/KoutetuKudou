#pragma once
#include <string>

class GameObject;

/// <summary>
/// Unity / Unreal Engine スタイルのコンポーネント基底インターフェース
/// </summary>
class IComponent {
public:
    virtual ~IComponent() = default;

    /// <summary>
    /// コンポーネント生成時・初期化時の処理
    /// </summary>
    virtual void Initialize() {}

    /// <summary>
    /// 毎フレームの更新処理
    /// </summary>
    virtual void Update() {}

    /// <summary>
    /// 3D描画処理（不透明パス）
    /// </summary>
    virtual void Draw() {}

    /// <summary>
    /// 半透明3D描画処理（全不透明オブジェクト描画後の半透明パス）
    /// </summary>
    virtual void DrawTransparent() {}

    /// <summary>
    /// 2D描画処理
    /// </summary>
    virtual void Draw2D() {}

    /// <summary>
    /// インスペクターUI描画処理（コンポーネント独自のパラメータ編集）
    /// </summary>
    virtual void DrawInspector() = 0;

    /// <summary>
    /// コンポーネントの型識別名（シリアライズ・デバッグ用）
    /// </summary>
    virtual std::string GetComponentTypeName() const = 0;

    /// <summary>
    /// このコンポーネントが有効状態であるかを取得します。
    /// </summary>
    bool IsActive() const { return isActive_; }

    /// <summary>
    /// このコンポーネントの有効・無効状態を設定します。
    /// </summary>
    void SetActive(bool active) { isActive_ = active; }

    /// <summary>
    /// このコンポーネントが所属する親 GameObject を設定します。
    /// </summary>
    void SetOwner(GameObject* owner) { owner_ = owner; }

    /// <summary>
    /// このコンポーネントが所属する親 GameObject を取得します。
    /// </summary>
    GameObject* GetOwner() const { return owner_; }

protected:
    GameObject* owner_ = nullptr;
    bool isActive_ = true;
};
