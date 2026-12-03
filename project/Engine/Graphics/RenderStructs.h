#pragma once
#include "Engine/Math/MathStructs.h"
#include <d3d12.h>
#include <wrl.h>
#include <vector>
#include <string>
#include <map>

// --- 定数バッファ用構造体 (16バイトアライメントに注意) ---

/// <summary>
/// 3Dマテリアル定数バッファ構造体（カラー・ライティング・UV変換・光沢度・環境マップ係数）
/// </summary>
struct Material {
    Vector4 color;
    int32_t enableLighting;
    float padding[3];
    Matrix4x4 uvtransform;
    float shininess;
    float environmentCoefficient;
    float padding2[2];
};

/// <summary>
/// オブジェクト描画用のWVP・ワールド・逆転置ワールド行列定数バッファ構造体
/// </summary>
struct TransformationMatrix {
    Matrix4x4 WVP;
    Matrix4x4 world;
    Matrix4x4 WorldInverseTranspose;
};

/// <summary>
/// CPUパーティクルのインスタンシング描画用GPU転送構造体
/// </summary>
struct ParticleForGPU {
    Matrix4x4 WVP;
    Matrix4x4 world;
    Vector4 color;
};

/// <summary>
/// シェーダへカメラワールド座標を渡す定数バッファ構造体
/// </summary>
struct CameraForGPU {
    Vector3 worldPosition;
    float padding; // 16バイト境界合わせ
};

// --- モデルデータ・頂点定義 ---

/// <summary>
/// 3Dメッシュの基本頂点データ構造体（同次座標・UV・法線）
/// </summary>
struct VertexData {
    Vector4 position;
    Vector2 texcoord;
    Vector3 normal;
};

/// <summary>
/// モデル読み込み時のマテリアル参照情報
/// </summary>
struct MaterialData {
    std::string textureFilePath;
};

/// <summary>
/// モデル階層構造を表すシーングラフノード
/// </summary>
struct Node {
    QuaternionTransform transform;
    Matrix4x4 localMatrix;
    std::string name;
    std::vector<Node> children;
};

/// <summary>
/// スキニング用の頂点ウェイト情報（ModelLoader抽出用）
/// </summary>
struct VertexWeightData {
    float weight = 0.0f;
    uint32_t vertexIndex = 0;
};

/// <summary>
/// ボーンごとの逆バインドポーズ行列と頂点インフルエンスリスト
/// </summary>
struct JointWeightData {
    Matrix4x4 inverseBindPoseMatrix;
    std::vector<VertexWeightData> vertexWeights;
};

/// <summary>
/// 読み込まれた3Dモデルの頂点・インデックス・ノード階層・スキンクラスタ・GPUバッファ一式
/// </summary>
struct ModelData {
    std::vector<VertexData> vertices;
    std::vector<uint32_t> indices;
    MaterialData material;
    Node rootNode;
    std::map<std::string, JointWeightData> skinClusterData; // ボーン名 -> ウェイト情報
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
    D3D12_VERTEX_BUFFER_VIEW vbv{};
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource;
    D3D12_INDEX_BUFFER_VIEW ibv{};
};
