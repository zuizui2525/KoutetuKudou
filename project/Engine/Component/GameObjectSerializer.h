#pragma once
#include <memory>
#include <sstream>
#include <string>
#include <vector>

class GameObject;

/// <summary>
/// SceneSerializer と PrefabManager で共通利用する GameObject および全コンポーネント群の JSON シリアライザ／デシリアライザ。
/// キー名・デフォルト値・対応コンポーネントを単一ソースへ統一します。
/// </summary>
class GameObjectSerializer {
public:
    /// <summary>
    /// GameObject 復元時の挙動オプション（シーン読込とプレハブ生成の差分吸収用）
    /// </summary>
    struct DeserializeOptions {
        bool generateNewUuid = false;              // true: 新規UUIDを再採番（Prefab用）、false: JSONのUUIDを維持（Scene用）
        bool autoPlayAudioOnLoad = false;          // true: AudioSource の auto_play が有効ならロード直後に Play() 実行
        const char* defaultObjectName = "GameObject";
    };

    /// <summary>JSONブロックから指定キーの文字列値を抽出します。</summary>
    static std::string ExtractString(
        const std::string& block,
        const std::string& key,
        const std::string& defaultVal = "");

    /// <summary>JSON内の配列キーに対応するオブジェクトブロック群（{...}）を抽出します。</summary>
    static std::vector<std::string> ExtractObjectsFromArray(
        const std::string& json,
        const std::string& arrayKey);

    /// <summary>
    /// 単一の GameObject（メタデータ・Transform・全コンポーネント）を JSON オブジェクト形式でストリームへ書き出します。
    /// </summary>
    /// <param name="oss">出力先ストリーム</param>
    /// <param name="gameObject">シリアライズ対象の GameObject</param>
    /// <param name="includeUuid">UUID フィールドを出力するか（シーン保存時 true / プレハブ保存時 false）</param>
    /// <param name="baseIndentSpaces">ルート波括弧 `{` のインデントスペース数</param>
    static void SerializeGameObject(
        std::ostringstream& oss,
        GameObject* gameObject,
        bool includeUuid,
        int baseIndentSpaces);

    /// <summary>
    /// 単一の GameObject JSONブロックから GameObject インスタンスおよび全コンポーネントを復元します。
    /// </summary>
    static std::unique_ptr<GameObject> DeserializeGameObject(
        const std::string& goBlock,
        const DeserializeOptions& options);
};
