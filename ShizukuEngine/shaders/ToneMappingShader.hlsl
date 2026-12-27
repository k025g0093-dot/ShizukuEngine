/*HDR*/

//物理ベースカラー
float3 InputColor;

//定数バッファーから取得するパラメータ
cbuffer HDRConstans : register(b0)
{
    float Exposure;//露出
    float WhitePoint;//白点
}

float3 ApplyPQTransfer(float3 linearColor)
{
    //線形な耀度
    return pow(linearColor, 1.0f / 2.4f);
}

float4 main(float4 position : SV_Position,float3 color:COLOR) : SV_TARGET
{
   
    //露出補正
    float3 exposedColor = color * Exposure;
    
    //トーンマッピング
    float3 mappedColor = exposedColor / (exposedColor + WhitePoint);
    
    //色空間変換
    float3 finalColor = ApplyPQTransfer(mappedColor);
    
    return float4(finalColor, 1.0f);
}