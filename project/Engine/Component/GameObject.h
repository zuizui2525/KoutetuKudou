#pragma once
#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include "Engine/Debug/IGameObject.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Math/Matrix/Matrix.h"
#include "Engine/Component/IComponent.h"

/// <summary>
/// Unity / Unreal Engine スタイルの汎用エンティティクラス
/// 任意のコンポーネントを着脱・保持できるコンテナとして機能
/// </summary>
class GameObject : public IGameObject {
public:
    explicit GameObject(const std::string& name = "GameObject");
    ~GameObject() override;

    /// <summary>
    /// 初期化処理
    /// </summary>
    virtual void Initialize();

    /// <summary>
    /// 毎フレームの更新処理（全アクティブコンポーネントを更新）
    /// </summary>
    void Update() override;

    /// <summary>
    /// エディタ／ポーズ中の更新処理（行列再計算と描画系コンポーネントの同期のみ実行し、アニメーションは停止）
    /// </summary>
    void UpdateEditor() override;

    /// <summary>
    /// 3D描画処理（不透明→半透明・パーティクルの順に全3Dコンポーネントを描画）
    /// </summary>
    virtual void Draw();

    /// <summary>
    /// 不透明3D描画パス（深度書き込み対象およびスクリプト系3Dコンポーネントを描画）
    /// </summary>
    virtual void DrawOpaque();

    /// <summary>
    /// 半透明・パーティクル3D描画パス（半透明メッシュおよびGPUパーティクルを描画）
    /// </summary>
    virtual void DrawTransparent();

    /// <summary>
    /// 2D描画処理（2D描画系コンポーネントを呼び出し）
    /// </summary>
    virtual void Draw2D();

    /// <summary>
    /// インスペクターGUI描画（Transform編集、全コンポーネント描画、Add Componentメニュー）
    /// </summary>
    void DrawInspector() override;

    /// <summary>
    /// ワールド行列の更新
    /// </summary>
    void UpdateMatrix() const;

    // ========================================================
    // トランスフォーム操作
    // ========================================================
    /// <summary>トランスフォーム構造体への参照を取得します。</summary>
    Transform& GetTransform() { return transform_; }
    /// <summary>トランスフォーム構造体への const 参照を取得します。</summary>
    const Transform& GetTransform() const { return transform_; }

    /// <summary>ワールド座標（平行移動）への参照を取得します。</summary>
    Vector3& GetPosition() { return transform_.translate; }
    /// <summary>ワールド座標（平行移動）への const 参照を取得します。</summary>
    const Vector3& GetPosition() const { return transform_.translate; }
    /// <summary>ワールド座標を設定し、行列更新フラグを立てます。</summary>
    void SetPosition(const Vector3& pos) { transform_.translate = pos; isMatrixDirty_ = true; }

    /// <summary>オイラー角回転（rad）への参照を取得します。</summary>
    Vector3& GetRotate() { return transform_.rotate; }
    /// <summary>オイラー角回転（rad）への const 参照を取得します。</summary>
    const Vector3& GetRotate() const { return transform_.rotate; }
    /// <summary>オイラー角回転（rad）を設定し、行列更新フラグを立てます。</summary>
    void SetRotate(const Vector3& rot) { transform_.rotate = rot; isMatrixDirty_ = true; }
    /// <summary>オイラー角回転（rad）への参照を取得します（GetRotate の別名）。</summary>
    Vector3& GetRotation() { return transform_.rotate; }
    /// <summary>オイラー角回転（rad）への const 参照を取得します（GetRotate の別名）。</summary>
    const Vector3& GetRotation() const { return transform_.rotate; }
    /// <summary>オイラー角回転（rad）を設定します（SetRotate の別名）。</summary>
    void SetRotation(const Vector3& rot) { transform_.rotate = rot; isMatrixDirty_ = true; }

    /// <summary>スケール（拡大率）への参照を取得します。</summary>
    Vector3& GetScale() { return transform_.scale; }
    /// <summary>スケール（拡大率）への const 参照を取得します。</summary>
    const Vector3& GetScale() const { return transform_.scale; }
    /// <summary>スケール（拡大率）を設定し、行列更新フラグを立てます。</summary>
    void SetScale(const Vector3& scale) { transform_.scale = scale; isMatrixDirty_ = true; }

    /// <summary>最新のワールド変換行列を取得します（未更新時は自動再計算）。</summary>
    const Matrix4x4& GetWorldMatrix() const {
        if (isMatrixDirty_) {
            UpdateMatrix();
        }
        return matWorld_;
    }

    // ========================================================
    // コンポーネント管理 (UnityライクなテンプレートAPI)
    // ========================================================

    /// <summary>
    /// コンポーネントを新規追加
    /// </summary>
    template <typename T, typename... Args>
    T* AddComponent(Args&&... args) {
        static_assert(std::is_base_of<IComponent, T>::value, "T must derive from IComponent");
        auto comp = std::make_unique<T>(std::forward<Args>(args)...);
        comp->SetOwner(this);
        comp->Initialize();
        T* rawPtr = comp.get();
        components_.push_back(std::move(comp));
        return rawPtr;
    }

    /// <summary>
    /// 動的生成されたコンポーネント（ScriptComponent等）を追加
    /// </summary>
    IComponent* AddComponentInstance(std::unique_ptr<IComponent> comp) {
        if (!comp) return nullptr;
        comp->SetOwner(this);
        comp->Initialize();
        IComponent* rawPtr = comp.get();
        components_.push_back(std::move(comp));
        return rawPtr;
    }

    /// <summary>
    /// 指定型のコンポーネントを取得
    /// </summary>
    template <typename T>
    T* GetComponent() const {
        static_assert(std::is_base_of<IComponent, T>::value, "T must derive from IComponent");
        for (const auto& comp : components_) {
            if (auto casted = dynamic_cast<T*>(comp.get())) {
                return casted;
            }
        }
        return nullptr;
    }

    /// <summary>
    /// 指定型のコンポーネントが存在するか確認
    /// </summary>
    template <typename T>
    bool HasComponent() const {
        return GetComponent<T>() != nullptr;
    }

    /// <summary>
    /// 指定型のコンポーネントを削除
    /// </summary>
    template <typename T>
    bool RemoveComponent() {
        static_assert(std::is_base_of<IComponent, T>::value, "T must derive from IComponent");
        auto it = std::find_if(components_.begin(), components_.end(), [](const std::unique_ptr<IComponent>& comp) {
            return dynamic_cast<T*>(comp.get()) != nullptr;
        });
        if (it != components_.end()) {
            RemoveComponentByIndex(static_cast<size_t>(std::distance(components_.begin(), it)));
            return true;
        }
        return false;
    }

    /// <summary>
    /// 登録されている全コンポーネント一覧を取得
    /// </summary>
    const std::vector<std::unique_ptr<IComponent>>& GetComponents() const { return components_; }

    /// <summary>
    /// インデックス指定でコンポーネントを削除（GPU同期を経て安全に解放）
    /// </summary>
    void RemoveComponentByIndex(size_t index);

    /// <summary>
    /// 2D描画系コンポーネント（SpriteRenderer, TextRenderer2D等）を保持しているか
    /// </summary>
    bool Has2DRenderer() const;

    /// <summary>
    /// 3D描画系コンポーネント（MeshRenderer, TextRenderer3D等）を保持しているか
    /// </summary>
    bool Has3DRenderer() const;

    /// <summary>
    /// 2D空間のオブジェクトとして扱うか判定（Has2DRenderer と等価）
    /// </summary>
    bool Is2D() const { return Has2DRenderer(); }

    /// <summary>
    /// 2D用：3D原点付近にある場合（またはforce指定時）、画面中央の可視位置へ配置
    /// </summary>
    void Ensure2DPosition(bool force = false);

    /// <summary>
    /// 3D用：force が true の場合に座標を 3D 原点 (0, 0, 0) へリセットします。
    /// </summary>
    void Ensure3DPosition(bool force = false);

    /// <summary>
    /// 現在の座標が2Dスクリーン座標スケール（XまたはYが閾値超え）か判定
    /// </summary>
    bool IsPosition2DScale() const;

    /// <summary>
    /// 一意識別子（UUID）を取得します。
    /// </summary>
    const std::string& GetUUID() const { return uuid_; }

    /// <summary>
    /// 一意識別子（UUID）を設定します。
    /// </summary>
    void SetUUID(const std::string& uuid) { uuid_ = uuid; }

    /// <summary>
    /// シーン保存対象外（ランタイム自動展開等）の一時オブジェクトであるかを取得します。
    /// </summary>
    bool IsTransient() const { return isTransient_; }

    /// <summary>
    /// シーン保存対象外（一時オブジェクト）フラグを設定します。
    /// </summary>
    void SetTransient(bool transient) { isTransient_ = transient; }

    /// <summary>
    /// バッチ破棄ループ内で既にGPU同期済みであることを示すRAIIガード（多重FlushGPUによるスパイクを防止）
    /// </summary>
    class ScopedBatchGpuFlushGuard {
    public:
        ScopedBatchGpuFlushGuard();
        ~ScopedBatchGpuFlushGuard();
        ScopedBatchGpuFlushGuard(const ScopedBatchGpuFlushGuard&) = delete;
        ScopedBatchGpuFlushGuard& operator=(const ScopedBatchGpuFlushGuard&) = delete;
    };

    /// <summary>
    /// 現在の破棄スコープ内で既にGPU完了待機が済んでいるかを返します。
    /// </summary>
    static bool IsBatchGpuFlushed();

private:
#ifdef _USEIMGUI
    void DrawTransformInspector(const std::string& idPrefix);
    void DrawComponentListInspector();
    void DrawAddComponentMenu();
    void DrawNewScriptModal();
#endif

    std::string uuid_{};
    bool isTransient_ = false;
    Transform transform_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
    mutable Matrix4x4 matWorld_{};
    mutable bool isMatrixDirty_ = true;

    std::vector<std::unique_ptr<IComponent>> components_;
};
