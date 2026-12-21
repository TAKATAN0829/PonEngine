#include "FullScreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
cbuffer GaussianFilterData : register(b0)
{
    int radius;
    float sigma;
};

float4 main(VertexShaderOutput input) : SV_TARGET0
{
    uint width, height;
    gTexture.GetDimensions(width, height);
    // UV上で右または下に1テクセル進む幅。
    float2 uvStepSize = 1.0f / float2(width, height);

    int r = clamp(radius, 1, 3);
    float totalWeight = 0.0f;
    float variance = max(sigma * sigma, 0.0001f);
    float3 sum = 0.0f;
    for (int y = -r; y <= r; ++y)
    {
        for (int x = -r; x <= r; ++x)
        {
            float2 uv = input.texcoord + float2(x, y) * uvStepSize;
            // 共通係数は最後に重みの合計で割ると相殺される。
            float weight = exp(-float(x * x + y * y) / (2.0f * variance));
            sum += gTexture.SampleLevel(gSampler, uv, 0).rgb * weight;
            totalWeight += weight;
        }
    }
    return float4(sum / totalWeight, 1.0f);
}
