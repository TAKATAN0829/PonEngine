#include "FullScreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
cbuffer NoiseData : register(b0)
{
    float time;
    float amount;
};

float rand2dTo1d(float2 seed)
{
    // 小数部分を取り出し、0以上1未満の疑似乱数にする。
    return frac(sin(dot(seed, float2(12.9898f, 78.233f))) * 43758.5453f);
}

float4 main(VertexShaderOutput input) : SV_TARGET0
{
    // UVに経過時間を掛けてSeed値にする。時間を止めれば模様も固定される。
    float noise = rand2dTo1d(input.texcoord * time);
    // RGBを同じ値にして白黒の粒を作り、元画像と混ぜる。
    float3 original = gTexture.Sample(gSampler, input.texcoord).rgb;
    return float4(lerp(original, noise.xxx, amount), 1.0f);
}
