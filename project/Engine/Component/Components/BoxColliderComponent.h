#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Math/Collision/CollisionStructs.h"
#include <string>
#include <vector>
#include <memory>

class LineObject;

/// <summary>
/// 直方体（AABB および回転対応 OBB）当たり判定コンポーネント (UnityライクなBoxCollider)
/// </summary>
class BoxColliderComponent : public IComponent {
public:
    BoxColliderComponent();
    ~BoxColliderComponent() override;

    void Initialize() override {}
    void Update() override {}
    void Draw() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "BoxCollider"; }

    /// <summary>
    /// ワールド座標系でのAABBを取得
    /// </summary>
    AABB GetWorldAABB() const;

    /// <summary>
    /// ワールド座標系でのOBB（回転を考慮した境界ボックス）を取得
    /// </summary>
    OBB GetWorldOBB() const;

    /// <summary>ローカル中心オフセットを取得します。</summary>
    const Vector3& GetCenterOffset() const { return centerOffset_; }
    /// <summary>ローカル中心オフセットを設定します。</summary>
    void SetCenterOffset(const Vector3& offset) { centerOffset_ = offset; }

    /// <summary>ボックスの各軸サイズを取得します。</summary>
    const Vector3& GetSize() const { return size_; }
    /// <summary>ボックスの各軸サイズを設定します。</summary>
    void SetSize(const Vector3& size) { size_ = size; }

    /// <summary>トリガー判定専用コライダーであるかを取得します。</summary>
    bool IsTrigger() const { return isTrigger_; }
    /// <summary>トリガー判定専用フラグを設定します。</summary>
    void SetTrigger(bool trigger) { isTrigger_ = trigger; }

    /// <summary>デバッグ用ワイヤーフレームギズモの表示有無を取得します。</summary>
    bool IsShowDebugGizmo() const { return showDebugGizmo_; }
    /// <summary>デバッグ用ワイヤーフレームギズモの表示有無を設定します。</summary>
    void SetShowDebugGizmo(bool show) { showDebugGizmo_ = show; }

    /// <summary>デバッグギズモのワイヤー太さを取得します。</summary>
    float GetGizmoWireThickness() const { return gizmoWireThickness_; }
    /// <summary>デバッグギズモのワイヤー太さを設定します。</summary>
    void SetGizmoWireThickness(float thickness) { gizmoWireThickness_ = thickness; }

    /// <summary>現在他コライダーと衝突状態にあるかを取得します。</summary>
    bool IsColliding() const { return isColliding_; }
    /// <summary>現在の衝突状態フラグ（デバッグギズモ色切替用）を設定します。</summary>
    void SetColliding(bool colliding) { isColliding_ = colliding; }

private:
    void EnsureGizmoLines();

private:
    Vector3 centerOffset_ = { 0.0f, 0.0f, 0.0f };
    Vector3 size_ = { 1.0f, 1.0f, 1.0f };
    bool isTrigger_ = false;
    bool showDebugGizmo_ = false;
    bool isColliding_ = false;
    float gizmoWireThickness_ = 0.03f;

    // 12本のエッジ描画用ラインオブジェクト
    std::vector<std::unique_ptr<LineObject>> gizmoLines_;
};
