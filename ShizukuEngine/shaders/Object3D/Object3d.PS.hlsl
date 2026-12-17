#define float32_t4 float4
#define float32_t4x4 float4x4
#include "Object3d.hlsli"
#include "Light.hlsli"

//定数・リソース
struct Material
{
    float32_t4 color;
    int enableLighting;
    int enableNormalMap;
    float2 padding;
    float32_t4x4 uvTransform;
    float shininess;
};

//カメラ
struct Camera
{
    float3 worldPosition;
};

struct PixelShaderOutput
{
    float32_t4 color : SV_TARGET0;
    float4 normal : SV_TARGET1;
    float4 highLum : SV_TARGET2;
};


ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<Camera> gCamera : register(b2);

Texture2D<float32_t4> gTexture : register(t0);
Texture2D<float32_t4> gNormalTexture : register(t1);
Texture2D<float> shadowMap : register(t4);

SamplerState gSampler : register(s0);
SamplerComparisonState gSampler1 : register(s1); // 影用

static const uint LIGHT_COUNT = 8;

//関数
float4 GetTextureColor(float2 uv)
{
    if (gMaterial.enableLighting == 1)
    {
        return float4(1.0f, 1.0f, 1.0f, 1.0f);
    }
    return gTexture.Sample(gSampler, uv);
}

//法線マップ
float3 GetNormal(VertexShaderOutput input, float2 uv)
{
    
    float3 normal = normalize(input.normal);
    if (gMaterial.enableNormalMap == 0)
    {
        return normal;
    }
    float3 tangent = normalize(input.tangent);
    tangent = normalize(tangent - normal * dot(normal, tangent));
    float3 bitangent = normalize(cross(normal, tangent));
    float3x3 TBN = float3x3(tangent, bitangent, normal);
    
    float3 sampledNormal = gNormalTexture.Sample(gSampler, uv).xyz * 2.0f - 1.0f;
    return normalize(mul(sampledNormal, TBN));
    
}

void GetLightDirection(
Light light, float3 worldPosition,
out float3 lightDir, out float attenuation
)
{
    
    attenuation = 1.0f;
    
    if (light.type == 0)//平行光源
    {
        lightDir = -normalize(light.direction);
    }
    else if (light.type == 1)//ポイントライト
    {
        float3 toLight = light.position - worldPosition;
        float dist = length(toLight);
        lightDir = normalize(toLight);
        
        float range = light.distance;
        attenuation = saturate(1.0f - (dist * dist) / (range / range));
        attenuation *= attenuation;
    }
    else // スポットライト
    {
        float3 toLight = light.position - worldPosition;
        float dist = length(toLight);
        lightDir = normalize(toLight);

        // 距離による減衰
        float range = max(light.distance, 0.0001f);
        attenuation = saturate(1.0f - (dist * dist) / (range * range));
        attenuation *= attenuation;

        // 角度による減衰
        float3 spotDirection = normalize(light.direction);
        float cosAngle = dot(normalize(-lightDir), spotDirection);
        float falloff = saturate((cosAngle - light.cosAngle) / max(light.cosFalloffStart - light.cosAngle, 0.0001f));
        attenuation *= falloff;
    }
    
}

// 全ライトの色を合計する
float4 ComputeLighting(VertexShaderOutput input, float3 normal, float4 baseColor)
{
    float3 toEye = normalize(gCamera.worldPosition - input.worldPosition);
    float4 finalColor = float4(0.0f, 0.0f, 0.0f, 0.0f);

    [loop]
    for (uint i = 0; i < gActiveLightCount; i++)
    {
        Light light = g_lights[i];
        if (light.intensity <= 0.0f)
        {
            continue;
        }

        float3 lightDir;
        float attenuation;
        GetLightDirection(light, input.worldPosition, lightDir, attenuation);

        // 拡散反射（ハーフランバート）
        float halfLambert = pow(dot(normal, lightDir) * 0.5f + 0.5f, 2.0f);
        float4 diffuse = baseColor * light.color * halfLambert * light.intensity * attenuation;

        // 鏡面反射（ブリンフォン）
        float3 halfVector = normalize(lightDir + toEye);
        float specularPow = pow(saturate(dot(normal, halfVector)), 32.0f);
        float4 specular = light.color * light.intensity * specularPow * attenuation;

        finalColor += diffuse + specular;
    }

    return finalColor;
}

// 影の係数（影の中:0.5 ～ 日向:1.0）
float GetShadowFactor(float3 worldPosition)
{
    float4 posInLightSpace = mul(float4(worldPosition, 1.0f), gLightVP);
    posInLightSpace.xyz /= posInLightSpace.w;

    float2 shadowUV = float2(
        (posInLightSpace.x + 1.0f) * 0.5f,
        (1.0f - posInLightSpace.y) * 0.5f);

    float lit = shadowMap.SampleCmpLevelZero(gSampler1, shadowUV, posInLightSpace.z - 0.005f);
    return lerp(0.5f, 1.0f, lit);
}


PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;

    float2 uv = mul(float32_t4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform).xy;
    float4 textureColor = GetTextureColor(uv);

    if (gMaterial.enableLighting != 0)
    {
        float3 normal = GetNormal(input, uv);
        float4 baseColor = gMaterial.color * textureColor * input.color;
        float4 lighting = ComputeLighting(input, normal, baseColor);

        output.color.rgb = lighting.rgb * GetShadowFactor(input.worldPosition);
        output.color.a = input.color.a * textureColor.a;
    }
    else
    {
        output.color = input.color * textureColor;
    }
    
    //法線
    output.normal = float4(normalize(input.normal) * 0.5f + 0.5f, 1.0f);
    
    //明るさ一定以上残ってる場所を残す
    float luminance = dot(float3(0.299f, 0.587f, 0.114f), output.color.rgb);
    output.highLum = (luminance > 0.95f) ? output.color : float4(0.0f, 0.0f, 0.0f, 0.0f);
    
    
    // 透明な部分は描かない
    if (output.color.a == 0.0f || textureColor.a == 0.0f)
    {
        discard;
    }

    return output;
}


