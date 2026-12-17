#include"PostEffect.hlsli"

//シーンの色にブルームを足して画面に出す
float4 main(Output input) : SV_TARGET
{
    float4 texColor = tex.Sample(smp, input.uv);
    float4 result = texColor;
	
    float4 bloomColor = texBloomResult.Sample(smp, input.uv);
    result += bloomColor*0.5f;
  
    return result;
}