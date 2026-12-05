#pragma once
#include "Engine/Graphics/Objects/3d/Object3D.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Graphics/Animation/Animation.h"
#include "Engine/Graphics/Animation/Skeleton.h"
#include "Engine/Graphics/Animation/SkinCluster.h"
#include <string>
#include <vector>
#include <memory>

class LineObject;

/// <summary>
/// 外部 3D モデル（.obj / .gltf）を描画し、スケルトン・GPUスキニングアニメーション制御を提供するオブジェクトクラス
/// </summary>
class ModelObject : public Object3D, public BaseModel {
public:
    ~ModelObject() override;

    /// <summary>定数バッファおよびライティングモードを初期化します。</summary>
    void Initialize(int lightingMode = 2);
    /// <summary>トランスフォーム・アニメーション再生時刻・スケルトン・スキンクラスタを更新します。</summary>
    void Update();
    /// <summary>指定モデルキーおよびテクスチャ・環境マップでモデルを描画します。</summary>
    void Draw(const std::string& modelKey = "cube", const std::string& textureKey = "", const std::string& envMapKey = "");

    /// <summary>指定されたアニメーションファイルの再生を開始します。</summary>
    void PlayAnimation(const std::string& animationFilePath, bool loop = true);
    /// <summary>アニメーション再生を停止し、再生時刻を 0.0f にリセットします。</summary>
    void StopAnimation();

    /// <summary>現在アニメーションを再生中かを返します。</summary>
    bool IsAnimationPlaying() const { return isAnimationPlaying_; }
    /// <summary>現在のアニメーション再生時刻（秒）を取得します。</summary>
    float GetAnimationTime() const { return animationTime_; }
    /// <summary>アニメーション再生時刻（秒）を設定します。</summary>
    void SetAnimationTime(float time) { animationTime_ = time; }

    /// <summary>スケルトン構造体への参照を取得します。</summary>
    Skeleton& GetSkeleton() { return skeleton_; }
    /// <summary>スケルトン構造体のconst参照を取得します。</summary>
    const Skeleton& GetSkeleton() const { return skeleton_; }
    /// <summary>有効なスケルトンを保持しているかを返します。</summary>
    bool HasSkeleton() const { return hasSkeleton_; }

    /// <summary>ボーン可視化デバッグ描画が有効かを返します。</summary>
    bool IsShowSkeleton() const { return showSkeleton_; }
    /// <summary>ボーン可視化デバッグ描画のON/OFFを設定します。</summary>
    void SetShowSkeleton(bool show) { showSkeleton_ = show; }

    /// <summary>指定ボーンの現在のワールド変換行列を取得します（武器や装備の追従・アタッチ用）。</summary>
    std::optional<Matrix4x4> GetJointWorldMatrix(const std::string& jointName) const;

    /// <summary>指定ボーンの現在のワールド座標を取得します。</summary>
    std::optional<Vector3> GetJointWorldPosition(const std::string& jointName) const;

private:
    void UpdateSkeleton(const std::string& modelKey);
    void DrawSkeletonDebug();
    void EnsureSkeletonLines();
    void ClearSkeletonAndSkin();

private:
    bool isAnimationPlaying_ = false;
    bool isAnimationLoop_ = true;
    float animationTime_ = 0.0f;
    Animation currentAnimation_;
    std::string loadedAnimationPath_;
    std::string currentModelKey_;
    Matrix4x4 animationLocalMatrix_{};

    // スケルトン（Step 2）
    Skeleton skeleton_{};
    bool hasSkeleton_ = false;
    bool showSkeleton_ = false;
    std::vector<std::unique_ptr<LineObject>> boneLines_;

    // スキンクラスタ（Step 4）
    SkinCluster skinCluster_{};
    bool hasSkinCluster_ = false;
};
