#include "Object3d.hlsli"

// --- リソース定義 ---
Texture2D<float32_t4> gTexture : register(t0);
TextureCube<float32_t4> gEnvironmentTexture : register(t1);
SamplerState gSampler : register(s0);

// --- 構造体定義 ---
struct Camera
{
    float32_t4x4 view;
    float32_t4x4 projection;
    float32_t3 worldPosition;
    float32_t padding;
};

struct Material
{
    float32_t4 color;
    int32_t enableLighting;
    float32_t4x4 uvTransform;
    float32_t shininess;
    float32_t environmentCoefficient;
};

struct DirectionalLight
{
    float32_t4 color;
    float32_t3 direction;
    float intensity;
};

struct PointLight
{
    float32_t4 color;
    float32_t3 position;
    float intensity;
    float radius;
    float decay;
    float32_t2 padding;
};

struct SpotLight
{
    float32_t4 color;
    float32_t3 position;
    float intensity;
    float32_t3 direction;
    float distance;
    float decay;
    float cosAngle;
    float cosFalloffStart;
    float padding;
};

static const int kMaxDirectionalLights = 2;
static const int kMaxPointLights = 10;
static const int kMaxSpotLights = 24;

// ホラー暗闇環境での正面フラッシュライト・多灯重複による白飛びを抑える鏡面反射定数
static const float kSpecularIntensityScale = 0.16f;
static const float kSpecularTintBlend = 0.35f;
static const float kSpecularMaxComponent = 0.45f;
static const float32_t3 kSpecularWhiteTint = float32_t3(1.0f, 1.0f, 1.0f);

struct DirectionalLightGroup
{
    DirectionalLight lights[kMaxDirectionalLights];
    int32_t numLights;
};

struct PointLightGroup
{
    PointLight lights[kMaxPointLights];
    int32_t numLights;
};

struct SpotLightGroup
{
    SpotLight lights[kMaxSpotLights];
    int32_t numLights;
};

struct PixelShaderOutput
{
    float32_t4 color : SV_TARGET0;
};

// --- 定数バッファ ---
ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<Camera> gCamera : register(b1);
ConstantBuffer<DirectionalLightGroup> gDirectionalLightGroup : register(b2);
ConstantBuffer<PointLightGroup> gPointLightGroup : register(b3);
ConstantBuffer<SpotLightGroup> gSpotLightGroup : register(b4);

// --- ヘルパー関数 ---
// ライティングの共通計算（Lambert or Half-Lambert）
float CalculateCos(float NdotL, int32_t mode)
{
    if (mode == 1)
        return saturate(NdotL); // Lambert
    if (mode == 2)
        return pow(NdotL * 0.5f + 0.5f, 2.0f); // Half-Lambert
    return 1.0f;
}

// 鏡面反射の共通計算（shininess <= 0 はマット素材として無効、裏面 NdotL <= 0 も無効）
float CalculateSpecular(float32_t3 normal, float32_t3 lightDir, float32_t3 toEye, float NdotL, float shininess)
{
    if (shininess <= 0.0f || NdotL <= 0.0f)
    {
        return 0.0f;
    }
    float32_t3 halfVector = normalize(lightDir + toEye);
    return pow(saturate(dot(normal, halfVector)), shininess);
}

// --- メイン関数 ---
PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;

    // 1. UV変形とサンプリング
    float4 transformedUV = mul(float32_t4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float32_t4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    float32_t3 materialColor = gMaterial.color.rgb * textureColor.rgb;

    // 2. ライティング計算
    if (gMaterial.enableLighting == 0)
    {
        // ライティング無効時
        output.color.rgb = materialColor;
        output.color.a = gMaterial.color.a * textureColor.a;
    }
    else
    {
        // ライティング有効時：共通パラメータの準備
        float32_t3 normal = normalize(input.normal);
        float32_t3 toEye = normalize(gCamera.worldPosition - input.worldPosition);
        
        float32_t3 totalDiffuse = float32_t3(0.0f, 0.0f, 0.0f);
        float32_t3 totalSpecular = float32_t3(0.0f, 0.0f, 0.0f);

        // --- 2.1. 平行光源 (Directional Light) ---
        for (int i = 0; i < gDirectionalLightGroup.numLights; ++i)
        {
            DirectionalLight light = gDirectionalLightGroup.lights[i];
   
            float32_t3 L = normalize(-light.direction);
    
            float NdotL = dot(normal, L);
            float cos = CalculateCos(NdotL, gMaterial.enableLighting);
    
            totalDiffuse += materialColor * light.color.rgb * cos * light.intensity;

            float spec = CalculateSpecular(normal, L, toEye, NdotL, gMaterial.shininess) * kSpecularIntensityScale;
            totalSpecular += light.color.rgb * light.intensity * spec;
        }

        // --- 2.2. 点光源 (Point Light) ---
        for (int i = 0; i < gPointLightGroup.numLights; ++i)
        {
            PointLight light = gPointLightGroup.lights[i]; // i番目のライトを取り出す
    
            float32_t3 lightVec = input.worldPosition - light.position;
            float dist = length(lightVec);
            float32_t3 L = normalize(-lightVec);

            float attenuation = pow(saturate(-dist / light.radius + 1.0f), light.decay);
            float NdotL = dot(normal, L);
            float cos = CalculateCos(NdotL, gMaterial.enableLighting);

            totalDiffuse += (materialColor * light.color.rgb * cos * light.intensity) * attenuation;

            float spec = CalculateSpecular(normal, L, toEye, NdotL, gMaterial.shininess) * kSpecularIntensityScale;
            totalSpecular += (light.color.rgb * light.intensity * spec) * attenuation;
        }

        // --- 2.3. スポットライト (Spot Light) ---
        for (int j = 0; j < gSpotLightGroup.numLights; ++j)
        {
            SpotLight light = gSpotLightGroup.lights[j]; // j番目のライトを取り出す
    
            float32_t3 lightVec = input.worldPosition - light.position;
            float dist = length(lightVec);
            float32_t3 L = normalize(-lightVec);

            float distAtten = pow(saturate(-dist / light.distance + 1.0f), light.decay);
            float cosDiffuse = dot(L, -light.direction);
            float cosRange = max(light.cosFalloffStart - light.cosAngle, 0.0001f);
            float angleAtten = saturate((cosDiffuse - light.cosAngle) / cosRange);
            float totalAtten = distAtten * angleAtten;

            float NdotL = dot(normal, L);
            float cos = CalculateCos(NdotL, gMaterial.enableLighting);

            totalDiffuse += (materialColor * light.color.rgb * cos * light.intensity) * totalAtten;

            float spec = CalculateSpecular(normal, L, toEye, NdotL, gMaterial.shininess) * kSpecularIntensityScale;
            totalSpecular += (light.color.rgb * light.intensity * spec) * totalAtten;
        }

        // 最終色の合成（素材色をわずかに馴染ませ、多灯重複時の鏡面白飛びを上限クランプ）
        float32_t3 specularTint = lerp(kSpecularWhiteTint, materialColor, kSpecularTintBlend);
        float32_t3 clampedSpecular = min(totalSpecular * specularTint, float32_t3(kSpecularMaxComponent, kSpecularMaxComponent, kSpecularMaxComponent));
        output.color.rgb = totalDiffuse + clampedSpecular;
        output.color.a = gMaterial.color.a * textureColor.a;

        // 環境マップ
        float32_t3 cameraToPosition = normalize(input.worldPosition - gCamera.worldPosition);
        float32_t3 reflectedVector = reflect(cameraToPosition, normalize(input.normal));
        float32_t4 environmentColor = gEnvironmentTexture.Sample(gSampler, reflectedVector);
        output.color.rgb += environmentColor.rgb * gMaterial.environmentCoefficient;
    }

    // 3. アルファテスト
    if (output.color.a <= 0.2f)
    {
        discard;
    }

    return output;
}
