#pragma once
#include <vector>
#include <string>

class IGameObject;

/// <summary>
/// シーン内のすべてのデバッグ可能オブジェクトを走査・管理するシングルトンクラス
/// </summary>
class SceneHierarchy {
public:
    /// <summary>SceneHierarchy のシングルトンインスタンスを取得します。</summary>
    static SceneHierarchy* GetInstance();

    /// <summary>オブジェクトをヒエラルキーへ登録し、一意化された確定名を返します。</summary>
    std::string Register(IGameObject* object, const std::string& suggestedName);
    /// <summary>指定オブジェクトをヒエラルキーから登録解除します。</summary>
    void Unregister(IGameObject* object);

    /// <summary>オブジェクト名を変更し、重複を解決した確定名を返します。</summary>
    std::string Rename(IGameObject* object, const std::string& newName);

    /// <summary>登録されている全オブジェクト一覧を取得します。</summary>
    const std::vector<IGameObject*>& GetObjects() const { return objects_; }

    /// <summary>現在エディタで選択中のオブジェクトを設定します。</summary>
    void SetSelected(IGameObject* obj) { selected_ = obj; }
    /// <summary>現在エディタで選択中のオブジェクトを取得します。</summary>
    IGameObject* GetSelected() const { return selected_; }

    /// <summary>登録済みオブジェクトおよび選択状態をすべてクリアします。</summary>
    void Clear();

private:
    SceneHierarchy() = default;
    ~SceneHierarchy() = default;

    // 名前の衝突を解決するヘルパー関数
    std::string ResolveUniqueName(IGameObject* self, const std::string& baseName);

    std::vector<IGameObject*> objects_;
    IGameObject* selected_ = nullptr;
};
