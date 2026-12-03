#pragma once
#include "Engine/Math/MathStructs.h"
#include <vector>
#include <string>
#include <map>

/// <summary>
/// 任意の値型に対する1時刻分のアニメーションキーフレーム構造体
/// </summary>
template <typename tValue>
struct Keyframe {
    float time;
    tValue value;
};

using KeyframeVector3 = Keyframe<Vector3>;
using KeyframeQuaternion = Keyframe<Quaternion>;

/// <summary>
/// 単一ノードの平行移動・回転・拡縮キーフレーム列を保持する構造体
/// </summary>
struct NodeAnimation {
    std::vector<KeyframeVector3> translate;
    std::vector<KeyframeQuaternion> rotate;
    std::vector<KeyframeVector3> scale;
};

/// <summary>
/// 1クリップ分のアニメーション再生時間とノード別カーブ辞書を保持する構造体
/// </summary>
struct Animation {
    float duration = 0.0f; // アニメーション全体の尺 (単位: 秒)
    std::map<std::string, NodeAnimation> nodeAnimations;
};

/// <summary>
/// キーフレームアニメーションの補間・ファイル読み込みを提供するヘルパー名前空間
/// </summary>
namespace AnimationHelper {
    /// <summary>任意時刻の Vector3 キーフレーム補間値を計算します。</summary>
    Vector3 CalculateValue(const std::vector<KeyframeVector3>& keyframes, float time);

    /// <summary>任意時刻の Quaternion キーフレーム補間値を計算します。</summary>
    Quaternion CalculateValue(const std::vector<KeyframeQuaternion>& keyframes, float time);

    /// <summary>ディレクトリパスとファイル名を指定してアニメーションファイルを読み込みます。</summary>
    Animation LoadAnimationFile(const std::string& directoryPath, const std::string& filename);

    /// <summary>ファイルパスを直接指定してアニメーションファイルを読み込みます。</summary>
    Animation LoadAnimationFile(const std::string& filePath);
}
