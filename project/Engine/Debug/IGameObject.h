#pragma once
#include <string>

/// <summary>
/// 全てのゲームオブジェクトがデバッグUI（ヒエラルキー／インスペクター）と連携するための共通インターフェース
/// </summary>
class IGameObject {
public:
    virtual ~IGameObject(); // デストラクタで自動登録解除

    /// <summary>オブジェクト名を取得します。</summary>
    const std::string& GetName() const { return name_; }
    /// <summary>オブジェクト名を設定します（重複時は連番で一意化されます）。</summary>
    void SetName(const std::string& name);

    /// <summary>表示・非表示フラグを取得します。</summary>
    bool IsVisible() const { return isVisible_; }
    /// <summary>表示・非表示フラグを設定します。</summary>
    void SetVisible(bool visible) { isVisible_ = visible; }

    /// <summary>ヒエラルキー一覧で非表示にするかを返します（ステージ装飾や内部オブジェクト用）。</summary>
    bool IsHiddenInHierarchy() const { return isHiddenInHierarchy_; }
    /// <summary>ヒエラルキー一覧での非表示フラグを設定します。</summary>
    void SetHideInHierarchy(bool hide) { isHiddenInHierarchy_ = hide; }

    /// <summary>インスペクターUIを描画します（各派生オブジェクトで実装）。</summary>
    virtual void DrawInspector() = 0;

    /// <summary>通常フレームの更新処理を実行します。</summary>
    virtual void Update() {}

    /// <summary>エディタ／ポーズ中の更新処理を実行します（行列再計算や表示同期のみ行い、アニメーションは停止）。</summary>
    virtual void UpdateEditor() { Update(); }

protected:
    // 派生クラスの Initialize() で呼び出す初期化ヘルパー
    void InitializeGameObject(const std::string& defaultName);

    std::string name_;
    bool isVisible_ = true;
    bool isHiddenInHierarchy_ = false;
};
