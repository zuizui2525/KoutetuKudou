#pragma once
#include <vector>
#include <wrl.h>
#include <d3d12.h>
#include <cstdint>

class DxCommon;

/// <summary>
/// GPU が使用中の D3D12 リソースを安全に遅延解放するためのマネージャ（シングルトン）。
/// 即時 Release を避け、GPU フェンス完了が確認できたリソースのみ毎フレーム解放します。
/// </summary>
class DeferredReleaseManager {
public:
    /// <summary>
    /// DeferredReleaseManager のシングルトンインスタンスを取得します。
    /// </summary>
    static DeferredReleaseManager* GetInstance();

    /// <summary>
    /// 初期化処理（フェンス確認に使用する DxCommon 参照を登録します）。
    /// </summary>
    /// <param name="dxCommon">DxCommon へのポインタ</param>
    void Initialize(DxCommon* dxCommon);

    /// <summary>
    /// GPU リソースを遅延解放キューへ追加します（ComPtr のムーブで所有権移譲）。
    /// </summary>
    /// <param name="resource">解放を遅延させたい D3D12 リソース</param>
    void Enqueue(Microsoft::WRL::ComPtr<ID3D12Resource> resource);

    /// <summary>
    /// GPU 完了済みのリソースをキューから安全に解放します（毎フレーム DxCommon::EndFrame() から呼出）。
    /// </summary>
    void Flush();

    /// <summary>
    /// キュー内の全リソースを即座に解放します（アプリケーション終了時、FlushGPU() 完了後に呼出）。
    /// </summary>
    void ReleaseAll();

private:
    DeferredReleaseManager() = default;
    ~DeferredReleaseManager() = default;

    // コピー・ムーブ禁止
    DeferredReleaseManager(const DeferredReleaseManager&) = delete;
    DeferredReleaseManager& operator=(const DeferredReleaseManager&) = delete;

    // 解放待ちリソースのエントリ
    struct PendingRelease {
        Microsoft::WRL::ComPtr<ID3D12Resource> resource; // 保持中のリソース
        uint64_t releaseFenceValue;                       // この値以上のフェンスが完了したら解放可能
    };

    DxCommon* dxCommon_ = nullptr;
    std::vector<PendingRelease> pendingResources_;

    // ダブルバッファリングを考慮した安全マージン（フレーム数）
    static constexpr uint64_t kSafeFrameCount = 2;
};
