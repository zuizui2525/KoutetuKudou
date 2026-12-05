#pragma once
#include <vector>
#include <memory>
#include "Engine/Graphics/Objects/Light/Directional/DirectionalLight.h"
#include "Engine/Graphics/Objects/Light/Point/PointLight.h"
#include "Engine/Graphics/Objects/Light/Spot/SpotLight.h"

#include "Engine/Base/Log/Log.h"
#include <format>

class LightComponent;

/// <summary>
/// シーン内の全ライト（平行光源・点光源・スポットライトおよびLightComponent）を集約しGPU定数バッファへ転送するクラス
/// </summary>
class LightManager {
public:
    /// <summary>各ライト種別のGPU定数バッファを初期化します。</summary>
    void Initialize();
    /// <summary>登録済みライトおよびLightComponentのデータを収集しGPU定数バッファへ転送します。</summary>
    void Update();
    /// <summary>登録されているすべてのライト参照をクリアします。</summary>
    void Clear();

    /// <summary>LightComponent を管理リストへ登録します。</summary>
    void RegisterLightComponent(LightComponent* comp);
    /// <summary>LightComponent を管理リストから解除します。</summary>
    void UnregisterLightComponent(LightComponent* comp);

    /// <summary>フレーム単位で登録される動的ライト（点光源・スポットライト）をクリアします。</summary>
    void ClearDynamicLights();
    /// <summary>フレーム単位の動的スポットライトを追加します（通常ライトより優先してGPUスロットへ割り当て）。</summary>
    void AddDynamicSpotLight(const SpotLight& light);
    /// <summary>フレーム単位の動的点光源を追加します（通常ライトより優先してGPUスロットへ割り当て）。</summary>
    void AddDynamicPointLight(const PointLight& light);

    /// <summary>従来の平行光源オブジェクトを登録します（後方互換用）。</summary>
    void AddDirectionalLight(DirectionalLightObject* light) {
        directionalLights_.push_back(light);
        auto& d = light->GetLightData();
        Log::Write(std::format(L" ├─ 【平行光源登録】 方向: ({:.2f}, {:.2f}, {:.2f}) | カラー: ({:.2f}, {:.2f}, {:.2f}) | 輝度: {:.2f}",
            d.direction.x, d.direction.y, d.direction.z, d.color.x, d.color.y, d.color.z, d.intensity));
    }
    /// <summary>従来の点光源オブジェクトを登録します（後方互換用）。</summary>
    void AddPointLight(PointLightObject* light) {
        pointLights_.push_back(light);
        auto& d = light->GetLightData();
        Log::Write(std::format(L" ├─ 【点光源登録】 座標: ({:.2f}, {:.2f}, {:.2f}) | カラー: ({:.2f}, {:.2f}, {:.2f}) | 輝度: {:.2f} | 半径: {:.2f}",
            d.position.x, d.position.y, d.position.z, d.color.x, d.color.y, d.color.z, d.intensity, d.radius));
    }
    /// <summary>従来のスポットライトオブジェクトを登録します（後方互換用）。</summary>
    void AddSpotLight(SpotLightObject* light) {
        spotLights_.push_back(light);
        auto& d = light->GetLightData();
        Log::Write(std::format(
            L" ├─ 【スポットライト登録】 座標: ({:.2f}, {:.2f}, {:.2f})"
            L" | 方向: ({:.2f}, {:.2f}, {:.2f}) | カラー: ({:.2f}, {:.2f}, {:.2f})"
            L" | 輝度: {:.2f} | 射程: {:.2f}",
            d.position.x, d.position.y, d.position.z,
            d.direction.x, d.direction.y, d.direction.z,
            d.color.x, d.color.y, d.color.z, d.intensity, d.distance));
    }

    /// <summary>平行光源グループ定数バッファのGPU仮想アドレスを取得します。</summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetDirectionalLightGroupAddress() const {
        return directionalLightResource_->GetGPUVirtualAddress();
    }
    /// <summary>点光源グループ定数バッファのGPU仮想アドレスを取得します。</summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetPointLightGroupAddress() const {
        return pointLightResource_->GetGPUVirtualAddress();
    }
    /// <summary>スポットライトグループ定数バッファのGPU仮想アドレスを取得します。</summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetSpotLightGroupAddress() const {
        return spotLightResource_->GetGPUVirtualAddress();
    }

private:
    // 平行光源(Group)用
    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    DirectionalLightGroup* directionalLightData_ = nullptr;
    std::vector<DirectionalLightObject*> directionalLights_;

    // 点光源用
    Microsoft::WRL::ComPtr<ID3D12Resource> pointLightResource_;
    PointLightGroup* pointLightData_ = nullptr;
    std::vector<PointLightObject*> pointLights_;

    // スポットライト用
    Microsoft::WRL::ComPtr<ID3D12Resource> spotLightResource_;
    SpotLightGroup* spotLightData_ = nullptr;
    std::vector<SpotLightObject*> spotLights_;

    // 新コンポーネントシステム用
    std::vector<LightComponent*> lightComponents_;

    // スクリプト等からフレーム単位で供給される動的ライト
    std::vector<PointLight> dynamicPointLights_;
    std::vector<SpotLight> dynamicSpotLights_;
};
