#pragma once
#include "Engine/Math/MathStructs.h"
#include "Engine/Math/Collision/CollisionStructs.h"

/// <summary>
/// 球同士の衝突判定を行います。
/// </summary>
bool IsCollision(const Sphere& sphere1, const Sphere& sphere2);

/// <summary>
/// 球と平面の衝突判定を行います。
/// </summary>
bool IsCollision(const Sphere& sphere, const Plane& plane);

/// <summary>
/// 線分と平面の交差判定を行います。
/// </summary>
bool IsCollision(const Segment& segment, const Plane& plane);

/// <summary>
/// 線分と三角形の交差判定を行います。
/// </summary>
bool IsCollision(const Segment& segment, const Triangle& triangle);

/// <summary>
/// AABB 同士の衝突判定を行います。
/// </summary>
bool IsCollision(const AABB& a, const AABB& b);

/// <summary>
/// AABB 同士の重なりを解消する押し出しベクトル（b を a から離すベクトル）を算出します。
/// </summary>
bool CalculateAABBPushVector(const AABB& a, const AABB& b, Vector3& outPushVector);

/// <summary>
/// AABB と点の包含判定を行います。
/// </summary>
bool IsCollision(const AABB& aabb, const Vector3& position);

/// <summary>
/// AABB と球の衝突判定を行います。
/// </summary>
bool IsCollision(const AABB& aabb, const Sphere& sphere);

/// <summary>
/// AABB と線分の交差判定を行います。
/// </summary>
bool IsCollision(const AABB& aabb, const Segment& segment);

/// <summary>
/// OBB と球の衝突判定を行います。
/// </summary>
bool IsCollision(const OBB& obb, const Sphere& sphere);

/// <summary>
/// OBB と線分の交差判定を行います。
/// </summary>
bool IsCollision(const OBB& obb, const Segment& segment);

/// <summary>
/// OBB 同士の衝突判定（分離軸定理）を行います。
/// </summary>
bool IsCollision(const OBB& a, const OBB& b);

/// <summary>
/// OBB 同士の重なりを解消する押し出しベクトル（b を a から離すベクトル）を算出します。接触中なら true を返します。
/// </summary>
bool CalculateOBBPushVector(const OBB& a, const OBB& b, Vector3& outPushVector, Vector3* outNormal = nullptr);
