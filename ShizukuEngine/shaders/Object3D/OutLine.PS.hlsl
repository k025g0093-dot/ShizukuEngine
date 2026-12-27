// アウトライン用（共通のピクセルシェーダー）
#include "Object3d.hlsli"

struct OutLinePixelShader
{
    float32_t4 color : SV_TARGET0;
};

OutLinePixelShader main(VertexShaderOutput input)
{
    OutLinePixelShader outline;

    // アウトラインの色
    outline.color = float4(1.0f, 0.0f, 0.0f, 1.0f);

    return outline;
}
