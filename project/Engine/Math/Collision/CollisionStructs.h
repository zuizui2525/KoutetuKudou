#pragma once
#include "Engine/Math/MathStructs.h"

/// <summary>
/// 始点と差分ベクトルで表す3D線分
/// </summary>
struct Segment {
    Vector3 origin;     // 始点
    Vector3 diff;       // 終点への差分ベクトル
    unsigned int color; // デバッグ描画色
};

/// <summary>
/// 3頂点で表す3D三角形
/// </summary>
struct Triangle {
    Vector3 vertex[3];  // 頂点座標
    unsigned int color; // デバッグ描画色
};

/// <summary>
/// 法線ベクトルと原点距離で表す無限平面
/// </summary>
struct Plane {
    Vector3 normal;     // 法線ベクトル
    float distance;     // 原点からの距離
    unsigned int color; // デバッグ描画色
};

/// <summary>
/// 中心点と半径で表す3D球体
/// </summary>
struct Sphere {
    Vector3 center;     // 中心点
    float radius;       // 半径
    unsigned int color; // デバッグ描画色
};

/// <summary>
/// 軸平行境界ボックス（Axis-Aligned Bounding Box）
/// </summary>
struct AABB {
    Vector3 min;        // 最小点
    Vector3 max;        // 最大点
    unsigned int color; // デバッグ描画色
};

/// <summary>
/// 回転対応有向境界ボックス（Oriented Bounding Box）
/// </summary>
struct OBB {
    Vector3 center;          // 中心点
    Vector3 orientations[3]; // 座標軸（正規化・直交必須）
    Vector3 size;            // 座標軸方向の半サイズ（中心から面までの距離）
    unsigned int color;      // デバッグ描画色
};
