#pragma once

/// <summary>
/// 2次元浮動小数点ベクトル（X, Y）
/// </summary>
struct Vector2 {
    float x;
    float y;
};

/// <summary>
/// 3次元浮動小数点ベクトル（X, Y, Z）
/// </summary>
struct Vector3 {
    float x;
    float y;
    float z;
};

/// <summary>
/// 4次元浮動小数点ベクトル（X, Y, Z, W / RGBA カラー兼用）
/// </summary>
struct Vector4 {
    float x;
    float y;
    float z;
    float w;
};

/// <summary>
/// 2×2 浮動小数点行列
/// </summary>
struct Matrix2x2 {
    float m[2][2];
};

/// <summary>
/// 3×3 浮動小数点行列
/// </summary>
struct Matrix3x3 {
    float m[3][3];
};

/// <summary>
/// 4×4 浮動小数点行列（行優先）
/// </summary>
struct Matrix4x4 {
    float m[4][4];
};

/// <summary>
/// オイラー角表現の SRT 変換構造体（拡大縮小・回転・平行移動）
/// </summary>
struct Transform {
    Vector3 scale;
    Vector3 rotate;
    Vector3 translate;
};

/// <summary>
/// 3D 回転を表すクォータニオン（X, Y, Z, W）
/// </summary>
struct Quaternion {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;

    Quaternion() = default;
    Quaternion(float inX, float inY, float inZ, float inW)
        : x(inX), y(inY), z(inZ), w(inW) {}
};

/// <summary>
/// クォータニオン回転表現の SRT 変換構造体（スキニングアニメーション補間用）
/// </summary>
struct QuaternionTransform {
    Vector3 scale{ 1.0f, 1.0f, 1.0f };
    Quaternion rotate{ 0.0f, 0.0f, 0.0f, 1.0f };
    Vector3 translate{ 0.0f, 0.0f, 0.0f };
};
