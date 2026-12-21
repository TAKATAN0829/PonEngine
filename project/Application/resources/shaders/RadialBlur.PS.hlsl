#include "FullScreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
cbuffer RadialData : register(b0)
{
    float2 center; // 放射状のぼかしの中心点
    float blurWidth; // 1回ごとに進む幅の倍率
    int samples; // 多いほど読み取り回数が増えて重くなる
};

float4 main(VertexShaderOutput input) : SV_TARGET0
{
    // 中心から現在のUVへの方向。遠いほど広くぼかすため正規化しない。
    float2 direction = input.texcoord - center;
    float3 sum = 0;
    int count = clamp(samples, 1, 32);
    for (int i = 0; i < count; ++i)
    {
        // 現在のUVから外側へサンプリング点を進める。
        float2 uv = input.texcoord + direction * blurWidth * float(i);
        sum += gTexture.SampleLevel(gSampler, uv, 0).rgb;
    }
    // 読んだ色を平均化する。
    return float4(sum / count, 1.0f);
}
