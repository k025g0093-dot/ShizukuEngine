#include"PostEffect.hlsli"

float4 GetBoxFilterAverage(Texture2D tex, SamplerState smp, float2 uv, float dx, float dy)
{
    
    float2 uvSize = (ddx(uv.x), ddy(uv.y));
    float scaleX = ddx(uv.x) / dx;
    float scaleY = ddy(uv.y) / dy;
    
    float4 blurColor = float4(0, 0, 0, 0);

    for (int i = 0; i < scaleY / 2;i++)
    {
        for (int j = 0; j < scaleX / 2; j++)
        {
            uv.x += i * dx * 2;
            uv.y += i * dy * 2;
            
            float2 sampleUV = uv;
            blurColor += tex.SampleLevel(smp, sampleUV, 0);
            blurColor /= i * j * 2;
        }
    }
    
    return blurColor;
}

//輝度全体をぼかして出す
//C++側でビューポートを段ごとに半分にする
float4 main(Output input) : SV_TARGET
{
    
    float w, h, levels;
    tex.GetDimensions(0, w, h, levels);
    float dx = 1.0f / w;
    float dy = 1.0f / h;
    return GetBoxFilterAverage(texHighLum, smp, input.uv, dx, dy);
}


