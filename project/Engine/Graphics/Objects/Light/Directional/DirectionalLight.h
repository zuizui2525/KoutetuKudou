#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "Engine/Math/MathStructs.h"
#include "Engine/Debug/IGameObject.h"

static const int kMaxDirectionalLights = 2;

/// <summary>
/// 平行光源（ディレクショナルライト）のGPU転送データ構造体
/// </summary>
struct DirectionalLight {
    Vector4 color;     // ライトの色
    Vector3 direction; // ライトの方向
    float intensity;   // ライトの強度
};

/// <summary>
/// シェーダへ一括転送する複数平行光源グループ構造体
/// </summary>
struct DirectionalLightGroup {
    DirectionalLight lights[kMaxDirectionalLights]; // 配列
    int32_t numLights;                              // 有効なライト数
    float padding[3];                               // アライメント調整
};

/// <summary>
/// 平行光源をヒエラルキー／インスペクター上で編集可能にするライトオブジェクトクラス
/// </summary>
class DirectionalLightObject : public IGameObject {
public:
    virtual ~DirectionalLightObject();

    /// <summary>平行光源の初期値とヒエラルキー登録を初期化します。</summary>
    void Initialize();

    /// <summary>ライト方向ベクトルの正規化など毎フレームの更新を行います。</summary>
    void Update();

    void DrawInspector() override;

    /// <summary>内部の DirectionalLight データへの参照を取得します。</summary>
    DirectionalLight& GetLightData() { return data_; }

    /// <summary>エディタ表示・ギズモ操作用の座標への参照を取得します。</summary>
    Vector3& GetPosition() { return position_; }
    /// <summary>エディタ表示・ギズモ操作用の座標を設定します。</summary>
    void SetPosition(const Vector3& pos) { position_ = pos; }
    /// <summary>ライト向き制御用の回転角への参照を取得します。</summary>
    Vector3& GetRotate() { return rotation_; }
    /// <summary>ライト向き制御用の回転角を設定します。</summary>
    void SetRotate(const Vector3& rot) { rotation_ = rot; }
    /// <summary>ギズモ互換用のスケール（常に 1,1,1）を取得します。</summary>
    Vector3 GetScale() const { return {1.0f, 1.0f, 1.0f}; }
    /// <summary>ギズモ互換用のスケール設定ダミーメソッドです。</summary>
    void SetScale(const Vector3& scale) { (void)scale; }

private:
    DirectionalLight data_ = { {1.0f, 1.0f, 1.0f, 1.0f}, {0.0f, -1.0f, 0.0f}, 1.0f };
    Vector3 position_ = { 0.0f, 10.0f, 0.0f };
    Vector3 rotation_ = { 0.0f, 0.0f, 0.0f };
};
