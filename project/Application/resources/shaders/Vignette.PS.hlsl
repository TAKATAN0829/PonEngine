#include "FullScreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
cbuffer VignetteData : register(b0)
{
    float scale;
    float power;
};

float4 main(VertexShaderOutput input) : SV_TARGET0
{
    float4 color = gTexture.Sample(gSampler, input.texcoord);

    // 画面の端に向かって明るさを調整
    float2 uv = saturate(input.texcoord);
    float2 edge = uv * (1.0f - uv);
    float brightness = saturate(edge.x * edge.y * scale);
    color.rgb *= pow(brightness, max(power, 0.001f));
    return color;
}
