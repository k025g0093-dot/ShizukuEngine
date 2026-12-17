#include"../PostEffect.hlsli"

float4 main(Output input) : SV_TARGET
{
    
    float w, h, levels;
    texShrinkHighLum.GetDimensions(0, w, h, levels);
    
    float dx = 1.0f / w;
    float dy = 1.0f / h;
    
    float4 bloomAccum = float4(0, 0, 0, 0);
    float2 uvSize = float2(1, 0.5f);
    float2 uvOffset = float2(0, 0);
    
    for (int i = 0; i < kBloomIteration; ++i)
    {
        //画面のUV(0～1)を、その段が置いてある範囲のUVに変換する
        float2 uv = input.uv * uvSize + uvOffset;
        float4 rect = float4(uvOffset, uvOffset + uvSize);

        bloomAccum += Get5x5GaussianBlur(texShrinkHighLum, smp, uv, dx, dy, rect);

        //次の段は下に、半分の大きさで置いてある
        uvOffset.y += uvSize.y;
        uvSize *= 0.5f;
    }
    
    //元の大きさの高輝度もぼかして足す（細かい光のにじみ用）
    float hw, hh;
    texHighLum.GetDimensions(hw, hh);
    float4 highLumBlur = Get5x5GaussianBlur(texHighLum, smp, input.uv, 1.0f / hw, 1.0f / hh, float4(0.0f, 0.0f, 1.0f, 1.0f));

    return saturate(bloomSum) + highLumBlur;
}