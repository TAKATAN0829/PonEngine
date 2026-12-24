#include "Object3d.hlsli"

struct TransformationMatrix
{
    float32_t4x4 WVP;
    float32_t4x4 World;
    float32_t4x4 WorldInverseTranspose;
};
ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b0);

struct VertexShaderInput
{
    float32_t4 position : POSITION0;
    float32_t2 texcoord : TEXCOORD0;
    float32_t3 normal : NORMAL0;
    float4 weight : WEIGHT0;
    int4 index : INDEX0;
};

// ジョイントの変換行列
struct Well
{
    float4x4 skeletonSpaceMatrix;
    float4x4 skeletonSpaceInverseTransposeMatrix;
};
StructuredBuffer<Well> gMatrixPalette : register(t0);

struct Skinned
{
    float4 position;
    float3 normal;
};

Skinned Skinning(VertexShaderInput input)
{
    Skinned result = (Skinned) 0;
    // ウェイトがない頂点は元の位置と法線を維持する。
    if (!any(input.weight))
    {
        result.position = input.position;
        result.normal = input.normal;
        return result;
    }

    // 各ジョイントの変形結果をウェイトで加算
    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        Well joint = gMatrixPalette[input.index[i]];
        result.position += mul(input.position, joint.skeletonSpaceMatrix) * input.weight[i];
        result.normal += mul(input.normal, (float3x3) joint.skeletonSpaceInverseTransposeMatrix) * input.weight[i];
    }

    // 変形後の位置と法線の補正
    result.position.w = 1.0f;
    if (dot(result.normal, result.normal) > 1e-12)
    {
        result.normal = normalize(result.normal);
    }
    else
    {
        result.normal = input.normal;
    }
    return result;
}

// 変形後の頂点をクリップ座標へ変換
VertexShaderOutput main(VertexShaderInput input)
{
    VertexShaderOutput output;
    Skinned skinned = Skinning(input);
    output.position = mul(skinned.position, gTransformationMatrix.WVP);
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(skinned.normal, (float32_t3x3) gTransformationMatrix.WorldInverseTranspose));
    output.worldPosition = mul(skinned.position, gTransformationMatrix.World).xyz;
    return output;
}
