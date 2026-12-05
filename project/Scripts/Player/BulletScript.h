#pragma once
#include "Engine/Component/ScriptComponent.h"
#include "Engine/Math/MathStructs.h"
#include <string>
#include <vector>

class GameObject;

/// <summary>
/// 弾丸（自機弾・敵弾）の直進移動、寿命カウント、当たり判定を制御するスクリプトコンポーネント
/// </summary>
class BulletScript : public ScriptComponent {
public:
    BulletScript();
    ~BulletScript() override;

    void Awake() override;
    void Start() override;
    void OnUpdate() override;
    void OnInspectorGUI() override;

    /// <summary>
    /// 弾丸オブジェクトプールから弾丸を取得（空きがなければプレハブ新規生成）し、発射可能な初期状態へリセットします。
    /// </summary>
    /// <param name="spawnPos">発射開始ワールド座標</param>
    /// <param name="isPlayerBullet">自機弾なら true、敵弾なら false</param>
    static GameObject* AcquirePooledBullet(const Vector3& spawnPos, bool isPlayerBullet);

    /// <summary>
    /// 弾丸の進行方向（正規化ベクトル）を設定し、先端が進行方向を向くよう姿勢を同期します。
    /// </summary>
    /// <param name="direction">進行方向ベクトル</param>
    void SetDirection(const Vector3& direction);

    /// <summary>
    /// 弾丸の現在進行方向ベクトルを取得します。
    /// </summary>
    const Vector3& GetDirection() const { return direction_; }

    /// <summary>
    /// 自機弾の当たり判定専用レイ（カメラ中心レティクル軸）を設定します。
    /// 見た目は銃口から目標へ飛ぶレーザーを維持しつつ、CCD当たり判定をレティクル中心軸と100%一致させます。
    /// </summary>
    /// <param name="origin">カメラ起点座標</param>
    /// <param name="direction">正規化されたレティクル視線方向</param>
    /// <param name="initialForwardSyncDist">初動フレームで銃口前方へ同期させる進行距離</param>
    void SetCollisionRay(const Vector3& origin, const Vector3& direction, float initialForwardSyncDist = 0.0f);

    /// <summary>
    /// 毎フレームの移動量へ加算する慣性速度ベクトルを設定します。
    /// ※自機レーザー弾ではカーブ中の横ドリフト防止のため通常はゼロベクトルを設定します。
    /// </summary>
    /// <param name="vel">1フレームあたりに加算する慣性速度ベクトル</param>
    void SetInheritedVelocity(const Vector3& vel) { inheritedVelocity_ = vel; }

    /// <summary>
    /// 現在設定されている慣性速度ベクトルを取得します。
    /// </summary>
    const Vector3& GetInheritedVelocity() const { return inheritedVelocity_; }

    /// <summary>
    /// 弾丸の1フレームあたりの移動速度を設定します。
    /// </summary>
    /// <param name="speed">移動速度</param>
    void SetSpeed(float speed) { speed_ = speed; }

    /// <summary>
    /// 弾丸の1フレームあたりの移動速度を取得します。
    /// </summary>
    float GetSpeed() const { return speed_; }

    /// <summary>
    /// 自機が発射した弾か、敵が発射した弾かを設定します。
    /// これにより CheckCollisions() での衝突判定対象（敵 or プレイヤー）が切り替わります。
    /// </summary>
    /// <param name="isPlayer">自機弾の場合 true、敵弾の場合 false</param>
    void SetIsPlayerBullet(bool isPlayer) { isPlayerBullet_ = isPlayer; }

    /// <summary>
    /// 自機が発射した弾丸であるかを取得します。
    /// </summary>
    bool IsPlayerBullet() const { return isPlayerBullet_; }

    /// <summary>
    /// 命中時に相手に与える基礎ダメージ量を設定します。
    /// </summary>
    /// <param name="damage">基礎ダメージ量</param>
    void SetDamage(int damage) { damage_ = damage; }

    /// <summary>
    /// 命中時に与える基礎ダメージ量を取得します。
    /// </summary>
    int GetDamage() const { return damage_; }

    /// <summary>
    /// 弾丸の見た目のスケール（拡大率）を設定し、所有オブジェクトへ即時反映します。
    /// </summary>
    /// <param name="scale">見た目のスケール</param>
    void SetVisualScale(const Vector3& scale);

    /// <summary>
    /// 弾丸の見た目のスケールを取得します。
    /// </summary>
    const Vector3& GetVisualScale() const { return visualScale_; }

    /// <summary>
    /// 弾丸後方に漂う火花トレイルのグラデーションカラーを設定します。
    /// </summary>
    /// <param name="startColor">発生時カラー</param>
    /// <param name="endColor">消滅時カラー</param>
    void SetTrailColors(const Vector4& startColor, const Vector4& endColor) {
        trailStartColor_ = startColor;
        trailEndColor_ = endColor;
    }

    /// <summary>
    /// 球体コライダーの半径を設定します。
    /// </summary>
    /// <param name="radius">当たり判定の球体半径</param>
    void SetCollisionRadius(float radius) { collisionRadius_ = radius; }

    /// <summary>
    /// 球体コライダーの半径を取得します。
    /// </summary>
    float GetCollisionRadius() const { return collisionRadius_; }

    /// <summary>
    /// 弾丸の最大生存フレーム数を設定します。
    /// </summary>
    /// <param name="maxLifeTime">生存可能フレーム数</param>
    void SetMaxLifeTime(int maxLifeTime) { maxLifeTime_ = maxLifeTime; }

    /// <summary>
    /// 弾丸の最大生存フレーム数を取得します。
    /// </summary>
    int GetMaxLifeTime() const { return maxLifeTime_; }

    /// <summary>
    /// 敵命中後に消滅せず貫通できる残回数（Step 1-6 貫通レーザー強化用）を設定します。
    /// </summary>
    void SetPierceCount(int count) { pierceCount_ = (count > 0) ? count : 0; }

    /// <summary>
    /// 敵命中後に貫通できる残り回数を取得します。
    /// </summary>
    int GetPierceCount() const { return pierceCount_; }

    /// <summary>
    /// 弾丸がすでに命中または寿命で消滅状態にあるかを取得します。
    /// </summary>
    /// <returns>消滅済みの場合 true</returns>
    bool IsDead() const { return isDead_; }

private:
    /// <summary>
    /// プール再利用時に全状態・見た目・トレイルを初期状態へリセットします。
    /// </summary>
    void PrepareForReuse(const Vector3& spawnPos, bool isPlayerBullet);

    /// <summary>
    /// 弾丸の自機／敵種別に応じたトレイル用 GPU パーティクル設定を反映します。
    /// </summary>
    void ApplyTrailSetup();

    /// <summary>
    /// 命中または寿命切れとなった弾丸を破棄（FlushGPU）せずプールへ返却します。
    /// </summary>
    void ReleaseBullet();

    /// <summary>
    /// 前フレーム位置から現在位置までの移動線分に対する連続衝突判定（Swept Sphere vs AABB CCD）および
    /// 建物遮蔽スイープを実行し、最近接ヒット順にダメージ適用・貫通・自身の破棄を処理します。
    /// </summary>
    void CheckCollisions(const Vector3& segmentStart, const Vector3& segmentEnd);

private:
    // 弾丸挙動デフォルト定数
    static constexpr float kDefaultSpeed = 0.80f;
    static constexpr int kDefaultMaxLifeTime = 120;
    static constexpr float kDefaultCollisionRadius = 0.30f; // 見た目より広めの快適な当たり判定半径 (m)
    static constexpr Vector3 kDefaultVisualScale = { 0.055f, 0.055f, 5.2f }; // VALORANT風ロングレーザートレーサー（太さ5.5cm、長さ5.2m）
    static constexpr int kDefaultDamage = 1;
    static constexpr float kMinSpeed = 0.01f;
    static constexpr float kMaxSpeed = 5.0f;
    static constexpr int kMinLifeTime = 1;
    static constexpr int kMaxLifeTimeLimit = 600;

    // 小型着弾スパーク＆トレイルカラー演出定数（視界を保ちつつ手応えのあるシャープ火花）
    static constexpr uint32_t kHitSparkCount = 2;              // 通常敵命中時のシャープ火花数
    static constexpr uint32_t kCriticalHitSparkCount = 4;      // クリティカル命中時の増量火花数
    static constexpr uint32_t kHitGpuSparkCount = 3;           // 通常敵命中時の極小GPU金属火花数
    static constexpr uint32_t kCriticalHitGpuSparkCount = 5;   // クリティカル命中時の極小GPU金属火花数
    static constexpr uint32_t kWallHitSparkCount = 2;          // 壁・床着弾時の火花数
    static constexpr float kHitSparkScale = 0.46f;
    static constexpr float kCriticalHitSparkScale = 0.62f;
    static constexpr float kWallHitSparkScale = 0.38f;
    static constexpr Vector4 kHitSparkColor = { 1.0f, 0.80f, 0.34f, 0.86f };
    static constexpr Vector4 kCriticalHitSparkColor = { 1.0f, 0.42f, 0.25f, 0.95f };
    static constexpr Vector4 kWallHitSparkColor = { 1.0f, 0.68f, 0.26f, 0.78f };
    static constexpr Vector4 kDefaultBulletSparkStart = { 1.0f, 0.60f, 0.10f, 1.0f }; // 鮮烈発熱オレンジ（白熱核）
    static constexpr Vector4 kDefaultBulletSparkEnd   = { 0.85f, 0.18f, 0.02f, 0.00f }; // ディープバーントオレンジ（冷却消滅）

    // メンバ変数
    float speed_ = kDefaultSpeed;
    int maxLifeTime_ = kDefaultMaxLifeTime;
    int currentLifeTimer_ = 0;
    Vector3 direction_ = { 0.0f, 0.0f, 1.0f };
    Vector3 inheritedVelocity_ = { 0.0f, 0.0f, 0.0f }; // 自機移動慣性ベクトル
    Vector3 visualScale_ = kDefaultVisualScale;
    Vector4 trailStartColor_ = kDefaultBulletSparkStart;
    Vector4 trailEndColor_ = kDefaultBulletSparkEnd;
    Vector3 previousPos_ = { 0.0f, 0.0f, 0.0f };
    bool hasPreviousPos_ = false;
    bool useSeparateCollisionRay_ = false;
    Vector3 collisionPos_ = { 0.0f, 0.0f, 0.0f };
    Vector3 collisionDir_ = { 0.0f, 0.0f, 1.0f };
    float initialCollisionSyncDist_ = 0.0f;
    float collisionRadius_ = kDefaultCollisionRadius;
    int damage_ = kDefaultDamage;
    int pierceCount_ = 0;
    std::vector<const GameObject*> hitTargets_;
    bool isPlayerBullet_ = true;
    bool isDead_ = false;
    bool isPooled_ = false;

    static std::vector<BulletScript*> sPlayerBulletPool_;
    static std::vector<BulletScript*> sEnemyBulletPool_;
};
