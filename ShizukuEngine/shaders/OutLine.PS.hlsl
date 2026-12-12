#include "Object3d.hlsli"

struct OutLinePixelShader
{
    float32_t4 color : SV_TARGET0;
};

OutLinePixelShader main(VertexShaderOutput input)
{
    OutLinePixelShader output;
    output.color = input.color;
    return output.color;
}