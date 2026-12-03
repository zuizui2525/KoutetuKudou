#pragma once
#include "Engine/Component/IComponent.h"
#include "Engine/Math/MathStructs.h"
#include "Engine/Math/Collision/CollisionStructs.h"
#include <string>
#include <vector>
#include <memory>

class LineObject;

/// <summary>
/// 球型当たり判定コンポーネント (UnityライクなSphereCollider)
/// </summary>
class SphereColliderComponent : public IComponent {
public:
    SphereColliderComponent();
    ~SphereColliderComponent() override;

    void Initialize() override {}
    void Update() override {}
    void Draw() override;
    void DrawInspector() override;

    std::string GetComponentTypeName() const override { return "SphereCollider"; }

    /// <summary>
    /// ワールド座標系での球を取得
    /// </summary>
    Sphere GetWorldSphere() const;

    /// <summary>ローカル中心オフセットを取得します。</summary>
    const Vector3& GetCenterOffset() const { return centerOffset_; }
    /// <summary>ローカル中心オフセットを設定します。</summary>
    void SetCenterOffset(const Vector3& offset) { centerOffset_ = offset; }

    /// <summary>コライダー球の半径を取得します。</summary>
    float GetRadius() const { return radius_; }
    /// <summary>コライダー球の半径を設定します。</summary>
    void SetRadius(float radius) { radius_ = radius; }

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

private:
    void EnsureGizmoLines();

private:
    Vector3 centerOffset_ = { 0.0f, 0.0f, 0.0f };
    float radius_ = 0.5f;
    bool isTrigger_ = false;
    bool showDebugGizmo_ = true;
    float gizmoWireThickness_ = 0.02f;

    // 3軸リング描画用ラインオブジェクト
    std::vector<std::unique_ptr<LineObject>> gizmoLines_;
};
