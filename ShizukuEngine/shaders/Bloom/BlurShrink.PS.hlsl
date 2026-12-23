#include"PostEffect.hlsli"

float4 GetBoxFilterAverage(Texture2D tex, SamplerState smp, float2 uv, float dx, float dy)
{
    
    float2 uvSize = float2(ddx(uv.x), ddy(uv.y));
    
    float2 corner = uv - (uvSize * 0.5f);
    float2 start = corner + float2(dx,dy);
    
    float scaleX = ddx(uv.x) / dx;
    float scaleY = ddy(uv.y) / dy;
    
    float4 blurColor = float4(0, 0, 0, 0);

    int countX = max(1, (int) (scaleX * 0.5f + 0.5f));
    int countY = max(1, (int) (scaleY * 0.5f + 0.5f));
    
    for (int i = 0; i < countY / 2; i++)
    {
        for (int j = 0; j < countX / 2; j++)
        {
            float2 sampleUV = start + float2(j*dx*2,i*dy*2);
            blurColor += tex.SampleLevel(smp, sampleUV, 0);
           
        }
    }
    blurColor /= (float) (countX * countY);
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


