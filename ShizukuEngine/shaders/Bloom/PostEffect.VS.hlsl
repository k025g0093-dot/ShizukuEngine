#include"PostEffect.hlsli"

Output main(float4 pos : POSITION, float2 uv : TEXCOORD) : SV_POSITION
{
    Output outPut;
    outPut.svpos = pos;
    outPut.uv = uv;
	return outPut;
}