#pragma once
#include "Engine/Math/MathStructs.h"
#include <vector>

/// <summary>
/// ベクトル・行列・クォータニオン・補間演算を提供する数学ユーティリティ名前空間
/// </summary>
namespace Math {
    /// <summary>2つの3次元ベクトルを加算します。</summary>
    Vector3 Add(const Vector3& v1, const Vector3& v2);
    /// <summary>2つの3次元ベクトルを減算します（v1 - v2）。</summary>
    Vector3 Subtract(const Vector3& v1, const Vector3& v2);
    /// <summary>3次元ベクトルをスカラー倍します。</summary>
    Vector3 Multiply(float scalar, const Vector3& v);
    /// <summary>2つの3次元ベクトルの内積を計算します。</summary>
    float Dot(const Vector3& v1, const Vector3& v2);
    /// <summary>3次元ベクトルを正規化（長さ1）します。</summary>
    Vector3 Normalize(const Vector3& v);
    /// <summary>3次元ベクトルの長さ（ユークリッドノルム）を計算します。</summary>
    float Length(const Vector3& v);
    /// <summary>2つの3次元ベクトルの外積（クロス積）を計算します。</summary>
    Vector3 Cross(const Vector3& v1, const Vector3& v2);
    /// <summary>3次元座標を4×4行列で同次座標変換します。</summary>
    Vector3 Transform(const Matrix4x4& matrix, const Vector3& vector);
    /// <summary>ベクトル v1 のベクトル v2 への正射影ベクトルを求めます。</summary>
    Vector3 Project(const Vector3& v1, Vector3& v2);
    /// <summary>線分上で指定点 point に最も近い最近接点を求めます。</summary>
    Vector3 ClosestPoint(const Vector3& lineStart, const Vector3& lineEnd, const Vector3& point);
    /// <summary>指定ベクトルに直交する3次元ベクトルを算出します。</summary>
    Vector3 Perpendicular(const Vector3& vector);
    /// <summary>4×4行列の回転・スケール成分のみを用いて方向ベクトルを変換します。</summary>
    Vector3 TransformNormal(const Vector3& v, const Matrix4x4& m);

    /// <summary>視点 eye から注視点 target を見るビュー行列（左手座標系）を生成します。</summary>
    Matrix4x4 MakeLookAtMatrix(const Vector3& eye, const Vector3& target, const Vector3& up);
    /// <summary>4×4行列の逆行列を計算します。</summary>
    Matrix4x4 Inverse(const Matrix4x4& m);
    /// <summary>平行移動行列を生成します。</summary>
    Matrix4x4 MakeTranslateMatrix(const Vector3& translate);
    /// <summary>拡大縮小行列を生成します。</summary>
    Matrix4x4 MakeScaleMatrix(const Vector3& scale);
    /// <summary>X軸周りの回転行列を生成します（ラジアン）。</summary>
    Matrix4x4 MakeRotateXMatrix(float radian);
    /// <summary>Y軸周りの回転行列を生成します（ラジアン）。</summary>
    Matrix4x4 MakeRotateYMatrix(float radian);
    /// <summary>Z軸周りの回転行列を生成します（ラジアン）。</summary>
    Matrix4x4 MakeRotateZMatrix(float radian);
    /// <summary>X→Y→Z軸の順に回転を合成した回転行列（Rx * Ry * Rz）を生成します（各引数ラジアン）。</summary>
    Matrix4x4 MakeRotateMatrix(float rotateX, float rotateY, float rotateZ);
    /// <summary>オイラー角（scale, rotate, translate）からアフィン変換行列（S * R * T）を生成します。</summary>
    Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);
    /// <summary>クォータニオンから4×4回転行列を生成します。</summary>
    Matrix4x4 MakeRotateMatrix(const Quaternion& q);
    /// <summary>クォータニオン回転を用いたアフィン変換行列（S * R * T）を生成します。</summary>
    Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Quaternion& rotate, const Vector3& translate);

    /// <summary>2つの3次元ベクトル間をパラメータ t で線形補間（Lerp）します。</summary>
    Vector3 Lerp(const Vector3& v1, const Vector3& v2, float t);
    /// <summary>2つのクォータニオン間をパラメータ t で球面線形補間（Slerp）します。</summary>
    Quaternion Slerp(const Quaternion& q0, const Quaternion& q1, float t);
    /// <summary>無回転を表す単位クォータニオンを返します。</summary>
    Quaternion IdentityQuaternion();
    /// <summary>透視投影行列（Perspective FOV）を生成します。</summary>
    Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);
    /// <summary>正射影行列（Orthographic）を生成します。</summary>
    Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);
    /// <summary>ビューポート変換行列を生成します。</summary>
    Matrix4x4 MakeViewportMatrix(float left, float top, float width, float height, float minDepth, float maxDepth);
    /// <summary>2つの4×4行列を加算します。</summary>
    Matrix4x4 Add(const Matrix4x4& m1, const Matrix4x4& m2);
    /// <summary>2つの4×4行列を減算します。</summary>
    Matrix4x4 Subtract(const Matrix4x4& m1, const Matrix4x4& m2);
    /// <summary>2つの4×4行列を乗算します。</summary>
    Matrix4x4 Multiply(const Matrix4x4& a, const Matrix4x4& b);
    /// <summary>4×4行列の転置行列を計算します。</summary>
    Matrix4x4 Transpose(const Matrix4x4& m);
    /// <summary>4×4の単位行列を生成します。</summary>
    Matrix4x4 MakeIdentity();
    /// <summary>4制御点から Catmull-Rom スプライン補間座標を計算します。</summary>
    Vector3 CatmullRomInterpolate(const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, float t);
    /// <summary>制御点配列から Catmull-Rom スプラインで細分化した滑らかな曲線点列を生成します。</summary>
    std::vector<Vector3> GenerateCatmullRomPath(const std::vector<Vector3>& controlPoints, int division = 10);
}

// 二項演算子
Vector3 operator+(const Vector3& v1, const Vector3& v2);
Vector3 operator-(const Vector3& v1, const Vector3& v2);
Vector3 operator*(float s, const Vector3& v);
Vector3 operator*(const Vector3& v, float s);
Vector3 operator/(const Vector3& v, float s);
Matrix4x4 operator+(const Matrix4x4& m1, const Matrix4x4& m2);
Matrix4x4 operator-(const Matrix4x4& m1, const Matrix4x4& m2);
Matrix4x4 operator*(const Matrix4x4& m1, const Matrix4x4& m2);
// 単項演算子
Vector3 operator-(const Vector3& v);
Vector3 operator+(const Vector3& v);
// 複合代入演算子
Vector3& operator*=(Vector3& v, float s);
Vector3& operator-=(Vector3& v1, const Vector3& v2);
Vector3& operator+=(Vector3& v1, const Vector3& v2);
Vector3& operator/=(Vector3& v, float s);
