#include"../PostEffect.hlsli"

float4 main( float4 pos : POSITION,float2 uv ) : SV_POSITION
{
    Output outPut;
    outPut.svpos = pos;
    outPut.uv = uv;
	return outPut;
}