#include "FullScreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);
cbuffer OutlineData : register(b0)
{
    row_major float4x4 projectionInverse;
    float strength;
    uint edgesOnly;
};

#ifdef DEPTH_OUTLINE
Texture2D<float> gDepthTexture : register(t1);
SamplerState gSamplerPoint : register(s1);
#endif

float ReadValue(float2 uv)
{
#ifdef DEPTH_OUTLINE
    // 深度バッファの値は透視投影で非線形になる。逆射影でビュー空間の奥行きに戻す。
    float ndcDepth = gDepthTexture.SampleLevel(gSamplerPoint, uv, 0);
    // 通常の透視投影では x, y が復元後の z, w に影響しないので 0 にできる。
    float4 viewSpace = mul(float4(0, 0, ndcDepth, 1), projectionInverse);
    // 同次座標からビュー空間の Z を取り出す。
    return viewSpace.z / viewSpace.w;
#else
    // RGB を明るさ一つにまとめる。グレースケールと同じ重みを使う。
    float3 color = gTexture.SampleLevel(gSampler, uv, 0).rgb;
    return dot(color, float3(0.2125f, 0.7154f, 0.0721f));
#endif
}

float4 main(VertexShaderOutput input) : SV_TARGET0
{
    uint width, height;
    gTexture.GetDimensions(width, height);
    // 隣のテクセルまでの距離を UV 単位に変換する。
    float2 uvStepSize = 1.0f / float2(width, height);
    // x に左右の差、y に上下の差を蓄積する。
    float2 difference = 0;
    [unroll]
    for (int y = -1; y <= 1; ++y)
    {
        [unroll]
        for (int x = -1; x <= 1; ++x)
        {
            float2 uv = input.texcoord + float2(x, y) * uvStepSize;
            // Prewitt の係数は左右が x/6、上下が y/6。中央は両方 0。
            difference += ReadValue(uv) * float2(x, y) / 6.0f;
        }
    }
    // 縦横の変化を長さにまとめ、強さを調整して 0～1 に収める。
    float weight = saturate(length(difference) * strength);
    if (edgesOnly)
    {
        // 検出結果の確認用。変化が大きいところほど白くなる。
        return float4(weight.xxx, 1);
    }
    // 元画像に合成する。変化が大きいところほど黒くする。
    float3 original = gTexture.SampleLevel(gSampler, input.texcoord, 0).rgb;
    return float4((1.0f - weight) * original, 1);
}
