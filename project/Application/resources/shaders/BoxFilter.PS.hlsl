#include "FullScreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
cbuffer BoxFilterData : register(b0)
{
    int radius;
};

float4 main(VertexShaderOutput input) : SV_TARGET0
{
    uint width, height;
    gTexture.GetDimensions(width, height);
    // UV上で右または下に1テクセル進む幅。
    float2 uvStepSize = 1.0f / float2(width, height);

    int r = clamp(radius, 1, 3);
    float3 sum = 0.0f;
    for (int y = -r; y <= r; ++y)
    {
        for (int x = -r; x <= r; ++x)
        {
            float2 uv = input.texcoord + float2(x, y) * uvStepSize;
            sum += gTexture.SampleLevel(gSampler, uv, 0).rgb;
        }
    }
    int side = 2 * r + 1;
    return float4(sum / (side * side), 1.0f);
}
