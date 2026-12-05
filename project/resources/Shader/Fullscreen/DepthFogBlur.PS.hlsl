#include "Fullscreen.hlsli"

// 定数バッファ (b0)
struct DepthFogBlurParams {
    float32_t4x4 projectionInverse;
    float32_t3 fogColor;
    float32_t fogDensity;
    float32_t fogStart;
    float32_t fogEnd;
    float32_t blurStart;
    float32_t blurEnd;
    float32_t maxBlurRadiusPx;
    float32_t strength;
    float32_t pad[2];
};
ConstantBuffer<DepthFogBlurParams> gParams : register(b0);

Texture2D<float32_t4> gTexture : register(t0);
Texture2D<float32_t> gDepthTexture : register(t1);

SamplerState gSampler : register(s0);
SamplerState gSamplerPoint : register(s1);

struct PixelShaderOutput {
    float32_t4 color : SV_TARGET0;
};

static const float32_t kMinStrength = 0.0001f;
static const float32_t kMinBlurRadiusPx = 0.05f;
static const float32_t kMinRangeEpsilon = 0.01f;
static const float32_t kMinPowBase = 0.00001f;
static const float32_t kForegroundGuardDepth = 1.5f;
static const float32_t kForegroundGuardSoftness = 2.5f;
static const float32_t kInnerRingScale = 0.5f;
static const float32_t kInnerRingWeight = 0.85f;
static const float32_t kOuterRingWeight = 0.65f;
static const float32_t kOpaqueAlpha = 1.0f;
static const float32_t kMaxDesaturation = 0.72f;
static const float32_t kBlurCurvePower = 1.55f;
static const float32_t kHazeStartRatio = 0.45f;
static const float32_t kHazeExpRate = 0.038f;
static const float32_t kMaxHazeBlend = 0.42f;
static const float32_t kHazeDesatWeight = 0.65f;
static const float32_t kDeepFogCurvePower = 1.35f;
static const float32_t kFogColorShiftPower = 1.70f;
static const float32_t3 kMidHazeColor = float32_t3(0.032f, 0.042f, 0.058f);
static const float32_t3 kLumaWeights = float32_t3(0.299f, 0.587f, 0.114f);

static const int32_t kInnerSampleCount = 4;
static const float32_t2 kInnerOffsets[kInnerSampleCount] = {
    float32_t2( 0.7071f,  0.7071f),
    float32_t2(-0.7071f,  0.7071f),
    float32_t2(-0.7071f, -0.7071f),
    float32_t2( 0.7071f, -0.7071f)
};

static const int32_t kOuterSampleCount = 8;
static const float32_t2 kOuterOffsets[kOuterSampleCount] = {
    float32_t2( 1.0000f,  0.0000f),
    float32_t2( 0.7071f,  0.7071f),
    float32_t2( 0.0000f,  1.0000f),
    float32_t2(-0.7071f,  0.7071f),
    float32_t2(-1.0000f,  0.0000f),
    float32_t2(-0.7071f, -0.7071f),
    float32_t2( 0.0000f, -1.0000f),
    float32_t2( 0.7071f, -0.7071f)
};

// NDC深度からビュー空間深度 (viewZ: カメラからの距離[m]) を復元
float32_t GetViewZ(float32_t2 uv) {
    float32_t ndcDepth = gDepthTexture.Sample(gSamplerPoint, uv).r;
    float32_t4 viewSpace = mul(float32_t4(0.0f, 0.0f, ndcDepth, 1.0f), gParams.projectionInverse);
    return viewSpace.z * rcp(viewSpace.w);
}

// 0付近での pow(0, p) の NaN 発生を防ぐ安全なべき乗計算
float32_t SafePow(float32_t baseVal, float32_t exponent) {
    return (baseVal > kMinPowBase) ? pow(baseVal, exponent) : 0.0f;
}

// 手前オブジェクトが遠景へ滲み出すのを抑える深度重み
float32_t ComputeDepthGuardWeight(float32_t centerViewZ, float32_t sampleViewZ) {
    float32_t depthDiff = sampleViewZ - (centerViewZ - kForegroundGuardDepth);
    return saturate(depthDiff / kForegroundGuardSoftness);
}

PixelShaderOutput main(VertexShaderOutput input) {
    PixelShaderOutput output;

    float32_t3 centerColor = gTexture.Sample(gSampler, input.texcoord).rgb;
    if (gParams.strength <= kMinStrength) {
        output.color = float32_t4(centerColor, kOpaqueAlpha);
        return output;
    }

    float32_t centerViewZ = GetViewZ(input.texcoord);

    // 1. 距離に応じた緩やかな遠景ぼかし（手前オブジェクトの輪郭滲みを深度ガードで抑制）
    float32_t blurEndSafe = max(gParams.blurEnd, gParams.blurStart + kMinRangeEpsilon);
    float32_t blurLinear = saturate((centerViewZ - gParams.blurStart) / (blurEndSafe - gParams.blurStart));
    float32_t blurFactor = SafePow(blurLinear, kBlurCurvePower) * gParams.strength;
    float32_t blurRadiusPx = blurFactor * gParams.maxBlurRadiusPx;

    float32_t3 blurredColor = centerColor;
    if (blurRadiusPx > kMinBlurRadiusPx) {
        uint32_t width, height;
        gTexture.GetDimensions(width, height);
        float32_t2 texelSize = float32_t2(rcp(float32_t(width)), rcp(float32_t(height)));

        float32_t3 accumColor = centerColor;
        float32_t totalWeight = 1.0f;

        // 内輪 4 点サンプリング
        float32_t2 innerStep = texelSize * (blurRadiusPx * kInnerRingScale);
        for (int32_t i = 0; i < kInnerSampleCount; ++i) {
            float32_t2 sampleUv = saturate(input.texcoord + kInnerOffsets[i] * innerStep);
            float32_t sampleViewZ = GetViewZ(sampleUv);
            float32_t w = kInnerRingWeight * ComputeDepthGuardWeight(centerViewZ, sampleViewZ);
            accumColor += gTexture.Sample(gSampler, sampleUv).rgb * w;
            totalWeight += w;
        }

        // 外輪 8 点サンプリング
        float32_t2 outerStep = texelSize * blurRadiusPx;
        for (int32_t j = 0; j < kOuterSampleCount; ++j) {
            float32_t2 sampleUv = saturate(input.texcoord + kOuterOffsets[j] * outerStep);
            float32_t sampleViewZ = GetViewZ(sampleUv);
            float32_t w = kOuterRingWeight * ComputeDepthGuardWeight(centerViewZ, sampleViewZ);
            accumColor += gTexture.Sample(gSampler, sampleUv).rgb * w;
            totalWeight += w;
        }

        blurredColor = accumColor * rcp(totalWeight);
    }

    // 2. 段階的な大気フォグ合成（近〜中距離の薄い靄 → 中〜遠距離の脱色＆濃い霧 → 最遠方の暗闇）
    float32_t fogEndSafe = max(gParams.fogEnd, gParams.fogStart + kMinRangeEpsilon);
    float32_t hazeStart = gParams.fogStart * kHazeStartRatio;
    float32_t hazeDist = max(0.0f, centerViewZ - hazeStart);
    float32_t hazeExp = 1.0f - exp(-hazeDist * kHazeExpRate);
    float32_t hazeSoftIn = smoothstep(hazeStart, gParams.fogStart, centerViewZ);
    float32_t hazeFactor = saturate(hazeExp * hazeSoftIn * kMaxHazeBlend) * gParams.strength;

    float32_t fogLinear = saturate((centerViewZ - gParams.fogStart) / (fogEndSafe - gParams.fogStart));
    float32_t fogSmooth = smoothstep(0.0f, 1.0f, fogLinear);
    float32_t deepFogFactor = SafePow(fogSmooth, kDeepFogCurvePower) * gParams.fogDensity * gParams.strength;

    float32_t luma = dot(blurredColor, kLumaWeights);
    float32_t desatFactor = saturate((hazeFactor * kHazeDesatWeight + deepFogFactor) * kMaxDesaturation);
    float32_t3 desaturatedColor = lerp(blurredColor, float32_t3(luma, luma, luma), desatFactor);

    // まず薄い夜の靄（灰青）を重ねて奥行きレイヤーを作り、さらに遠方で深い暗闇へ段階的に溶かす
    float32_t3 hazedColor = lerp(desaturatedColor, kMidHazeColor, hazeFactor);
    float32_t3 depthFogTint = lerp(kMidHazeColor, gParams.fogColor, SafePow(fogSmooth, kFogColorShiftPower));
    float32_t3 finalRgb = lerp(hazedColor, depthFogTint, saturate(deepFogFactor));

    output.color = float32_t4(finalRgb, kOpaqueAlpha);
    return output;
}
