#include "FullScreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
Texture2D<float> gMaskTexture : register(t1);
cbuffer DissolveData : register(b0)
{
    float threshold;
    float edgeWidth;
    float2 padding;
    float3 edgeColor;
};

float4 main(VertexShaderOutput input) : SV_TARGET0
{
    float mask = gMaskTexture.Sample(gSampler, input.texcoord);
    // マスク値が閾値以下なら書き込まず、描画先の色を残す。
    if (mask <= threshold) discard;

    // 境界に近いほど1に近づき、指定幅の外で0になる。
    float edge = 1.0f - smoothstep(threshold, threshold + max(edgeWidth, 0.0001f), mask);
    float4 color = gTexture.SampleLevel(gSampler, input.texcoord, 0);
    // 境界に近いほど指定した色を強く加算する。
    color.rgb += edge * edgeColor;
    return color;
}
