// アウトライン用（通常の3Dモデル）
#include "Object3d.hlsli"

StructuredBuffer<InstanceData> gInstances : register(t2);

struct DrawInfo
{
    uint baseInstance;
};
ConstantBuffer<DrawInfo> gDrawInfo : register(b1);

struct VertexShaderInput
{
    float4 position : POSITION;
    float2 texcoord : TEXCOORD;
    float3 normal : NORMAL0;
    float3 tangent : TANGENT0;
};

VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    InstanceData instance = gInstances[gDrawInfo.baseInstance + instanceId];
    VertexShaderOutput output;

    // 法線方向に押し出す
    float3 normal = normalize(input.normal);
    float4 outlinePos = float4(0.0f, 0.0f, 0.0f, 1.0f);
    outlinePos.xyz = input.position.xyz + (normal.xyz * 0.05f);

    output.position = mul(outlinePos, instance.WVP);
    output.normal = normalize(mul(input.normal, (float3x3) instance.World));
    output.texcoord = instance.uvOffset + input.texcoord * instance.uvSize;
    output.tangent = normalize(mul(input.tangent, (float3x3) instance.World));
    output.worldPosition = mul(input.position, instance.World).xyz;
    output.color = instance.Color;

    return output;
}
