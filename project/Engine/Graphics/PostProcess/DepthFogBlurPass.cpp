#include "Engine/Graphics/PostProcess/DepthFogBlurPass.h"
#include "Engine/Graphics/PSO/RootSignature/RootSignatureBuilder.h"
#include "Engine/Graphics/PSO/BlendState/BlendStateBuilder.h"
#include "Engine/Graphics/PSO/RasterizerState/RasterizerStateBuilder.h"
#include "Engine/Graphics/PSO/DepthStencilState/DepthStencilStateBuilder.h"
#include "Engine/Base/Utils/DxUtils.h"
#include "Engine/Base/BaseResource.h"
#include "Engine/Graphics/Objects/Camera/Manager/CameraManager.h"
#include "Engine/Graphics/Texture/TextureManager.h"
#include "Engine/Zuizui.h"
#include <cassert>
#ifdef _USEIMGUI
#include <imgui.h>
#endif

namespace {
    constexpr UINT kReservedSrvIndexDepthFogBlur = TextureManager::kReservedDepthFogBlurIndex;

    // 既定パラメータ定数
    constexpr Vector3 kDefaultFogColor = { 0.002f, 0.003f, 0.006f };
    constexpr float kDefaultFogDensity = 0.96f;
    constexpr float kDefaultFogStart = 16.0f;
    constexpr float kDefaultFogEnd = 46.0f;
    constexpr float kDefaultBlurStart = 12.0f;
    constexpr float kDefaultBlurEnd = 38.0f;
    constexpr float kDefaultMaxBlurRadiusPx = 5.5f;
    constexpr float kDefaultStrength = 1.0f;

    // ルートパラメータインデックス定数
    constexpr UINT kRootParamIndexSRV = 0;
    constexpr UINT kRootParamIndexDepthSRV = 1;
    constexpr UINT kRootParamIndexCBV = 2;

    // ImGui 調整範囲定数
    constexpr float kMinDistUi = 1.0f;
    constexpr float kMaxDistUi = 150.0f;
    constexpr float kMinBlurPxUi = 0.0f;
    constexpr float kMaxBlurPxUi = 16.0f;
    constexpr float kZeroUi = 0.0f;
    constexpr float kOneUi = 1.0f;
}

void DepthFogBlurPass::UpdateDepthSrv(ID3D12Device* device, ID3D12Resource* depthResource) {
    D3D12_SHADER_RESOURCE_VIEW_DESC depthTextureSrvDesc{};
    depthTextureSrvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    depthTextureSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    depthTextureSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    depthTextureSrvDesc.Texture2D.MipLevels = 1;

    device->CreateShaderResourceView(depthResource, &depthTextureSrvDesc, depthSrvCpu_);
    lastDepthResource_ = depthResource;
}

void DepthFogBlurPass::Initialize(ID3D12Device* device) {
    Zuizui* engine = Zuizui::GetInstance();
    DxCommon* dxCommon = engine->GetDxCommon();

    // 1. 定数バッファの作成と初期値設定
    paramsResource_ = DxUtils::CreateBufferResource(device, sizeof(DepthFogBlurParams));
    assert(paramsResource_ != nullptr && "Failed to create paramsResource in DepthFogBlurPass!");

    HRESULT hr = paramsResource_->Map(0, nullptr, reinterpret_cast<void**>(&paramsData_));
    assert(SUCCEEDED(hr) && paramsData_ != nullptr && "Failed to map paramsResource in DepthFogBlurPass!");

    paramsData_->projectionInverse = Math::MakeIdentity();
    paramsData_->fogColor = kDefaultFogColor;
    paramsData_->fogDensity = kDefaultFogDensity;
    paramsData_->fogStart = kDefaultFogStart;
    paramsData_->fogEnd = kDefaultFogEnd;
    paramsData_->blurStart = kDefaultBlurStart;
    paramsData_->blurEnd = kDefaultBlurEnd;
    paramsData_->maxBlurRadiusPx = kDefaultMaxBlurRadiusPx;
    paramsData_->strength = kDefaultStrength;
    paramsData_->pad[0] = 0.0f;
    paramsData_->pad[1] = 0.0f;

    // 2. 深度バッファ用 SRV ハンドルの割り当て
    ID3D12DescriptorHeap* srvHeap = dxCommon->GetSrvHeap();
    const UINT srvDescriptorSize =
        device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    depthSrvCpu_ = srvHeap->GetCPUDescriptorHandleForHeapStart();
    depthSrvGpu_ = srvHeap->GetGPUDescriptorHandleForHeapStart();
    depthSrvCpu_.ptr += kReservedSrvIndexDepthFogBlur * srvDescriptorSize;
    depthSrvGpu_.ptr += kReservedSrvIndexDepthFogBlur * srvDescriptorSize;

    UpdateDepthSrv(device, dxCommon->GetDepthStencilResource());

    // 3. RootSignature (t0: カラー, t1: 深度, b0: パラメータ, s0: Linear, s1: Point)
    RootSignatureBuilder rs;
    rs.AddSRV(0, D3D12_SHADER_VISIBILITY_PIXEL);
    rs.AddSRV(1, D3D12_SHADER_VISIBILITY_PIXEL);
    rs.AddCBV(0, D3D12_SHADER_VISIBILITY_PIXEL);

    D3D12_SAMPLER_DESC samplerLinear{};
    samplerLinear.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    samplerLinear.AddressU = samplerLinear.AddressV = samplerLinear.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    rs.AddSampler(samplerLinear, 0);

    D3D12_SAMPLER_DESC samplerPoint{};
    samplerPoint.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    samplerPoint.AddressU = samplerPoint.AddressV = samplerPoint.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    rs.AddSampler(samplerPoint, 1);

    rootSignature_ = rs.Build(device);
    assert(rootSignature_ && "DepthFogBlurPass RootSignature creation failed!");

    // 4. シェーダーコンパイル
    const bool vsResult = shaderProgram_.CompileVS(
        L"resources/Shader/Fullscreen/Fullscreen.VS.hlsl",
        dxCommon->GetDxcUtils(), dxCommon->GetDxcCompiler(), dxCommon->GetIncludeHandler()
    );
    assert(vsResult && "DepthFogBlurPass VS Compile Failed!");

    const bool psResult = shaderProgram_.CompilePS(
        L"resources/Shader/Fullscreen/DepthFogBlur.PS.hlsl",
        dxCommon->GetDxcUtils(), dxCommon->GetDxcCompiler(), dxCommon->GetIncludeHandler()
    );
    assert(psResult && "DepthFogBlurPass PS Compile Failed!");

    // 5. Pipeline State (PSO)
    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
    desc.pRootSignature = rootSignature_.Get();
    desc.InputLayout.pInputElementDescs = nullptr;
    desc.InputLayout.NumElements = 0;
    desc.VS = shaderProgram_.GetVS();
    desc.PS = shaderProgram_.GetPS();

    BlendStateBuilder blendBuilder;
    blendBuilder.SetBlendMode(BlendMode::None);
    desc.BlendState = blendBuilder.Build();

    RasterizerStateBuilder rsb;
    rsb.SetCullMode(CullMode::None);
    desc.RasterizerState = rsb.Build();

    DepthStencilStateBuilder dsb;
    dsb.SetDepthEnable(false);
    desc.DepthStencilState = dsb.GetDesc();

    desc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
    desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    desc.NumRenderTargets = 1;
    desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    desc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    desc.SampleDesc.Count = 1;

    hr = device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pipelineState_));
    assert(SUCCEEDED(hr) && "Failed to create DepthFogBlurPass GraphicsPipelineState!");
}

void DepthFogBlurPass::Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE inputSRV) {
    Zuizui* engine = Zuizui::GetInstance();
    DxCommon* dxCommon = engine->GetDxCommon();
    ID3D12Resource* depthResource = dxCommon->GetDepthStencilResource();

    if (depthResource != lastDepthResource_) {
        UpdateDepthSrv(engine->GetDevice(), depthResource);
    }

    // 1. 深度バッファを読み取り状態へ遷移
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = depthResource;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_DEPTH_WRITE;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    commandList->ResourceBarrier(1, &barrier);

    // 2. アクティブカメラの逆射影行列を定数バッファへ同期
    CameraManager* cameraMgr = CameraResource::GetCameraManager();
    if (cameraMgr && cameraMgr->GetActiveCamera()) {
        const Matrix4x4 proj = cameraMgr->GetActiveCamera()->GetProjectionMatrix();
        paramsData_->projectionInverse = Math::Inverse(proj);
    } else {
        paramsData_->projectionInverse = Math::MakeIdentity();
    }

    // 3. 描画コマンド発行
    commandList->SetPipelineState(pipelineState_.Get());
    commandList->SetGraphicsRootSignature(rootSignature_.Get());
    commandList->SetGraphicsRootDescriptorTable(kRootParamIndexSRV, inputSRV);
    commandList->SetGraphicsRootDescriptorTable(kRootParamIndexDepthSRV, depthSrvGpu_);
    commandList->SetGraphicsRootConstantBufferView(kRootParamIndexCBV, paramsResource_->GetGPUVirtualAddress());

    constexpr UINT kVertexCount = 3;
    constexpr UINT kInstanceCount = 1;
    constexpr UINT kStartVertexLocation = 0;
    constexpr UINT kStartInstanceLocation = 0;
    commandList->DrawInstanced(kVertexCount, kInstanceCount, kStartVertexLocation, kStartInstanceLocation);

    // 4. 深度バッファを書き込み状態へ復帰
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_DEPTH_WRITE;
    commandList->ResourceBarrier(1, &barrier);
}

void DepthFogBlurPass::ImGuiControl() {
#ifdef _USEIMGUI
    if (ImGui::TreeNode("DepthFogBlur (遠景ぼかし＆暗闇霧)")) {
        ImGui::SliderFloat("全体強度##DFBStrength", &paramsData_->strength, kZeroUi, kOneUi, "%.2f");
        ImGui::SliderFloat("ぼかし開始距離 (m)##DFBBlurStart", &paramsData_->blurStart, kMinDistUi, kMaxDistUi, "%.1f");
        ImGui::SliderFloat("ぼかし最大距離 (m)##DFBBlurEnd", &paramsData_->blurEnd, kMinDistUi, kMaxDistUi, "%.1f");
        ImGui::SliderFloat("最大ボケ半径 (px)##DFBBlurRad", &paramsData_->maxBlurRadiusPx, kMinBlurPxUi, kMaxBlurPxUi, "%.1f");
        ImGui::Separator();
        ImGui::ColorEdit3("霧カラー##DFBFogCol", &paramsData_->fogColor.x);
        ImGui::SliderFloat("霧の濃さ##DFBFogDens", &paramsData_->fogDensity, kZeroUi, kOneUi, "%.2f");
        ImGui::SliderFloat("霧の開始距離 (m)##DFBFogStart", &paramsData_->fogStart, kMinDistUi, kMaxDistUi, "%.1f");
        ImGui::SliderFloat("霧の到達距離 (m)##DFBFogEnd", &paramsData_->fogEnd, kMinDistUi, kMaxDistUi, "%.1f");
        ImGui::TreePop();
    }
#endif
}
