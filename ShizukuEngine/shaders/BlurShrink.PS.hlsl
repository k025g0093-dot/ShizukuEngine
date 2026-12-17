#include"PostEffect.hlsli"

//輝度全体をぼかして出す
//C++側でビューポートを段ごとに半分にする
float4 main(Output input) : SV_TARGET
{
    float w, h,levels;
    tex.GetDimensions(0,w, h,levels);
    float dx = 1.0f / w;
    float dy = 1.0f / h;
    
    return Get5x5GaussianBlur(texHighLum, smp, input.uv, dx, dy, float4(0, 0, 1, 1));
}