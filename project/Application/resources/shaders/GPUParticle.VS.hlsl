#include "Particle.hlsli"
#include "GPUParticle.hlsli"

struct PerView
{
    float4x4 viewProjection;
    float4x4 billboardMatrix;
};
StructuredBuffer<Particle> gParticles : register(t0);
ConstantBuffer<PerView> gPerView : register(b0);

struct VertexShaderInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    Particle p = gParticles[instanceId];

    // ビルボードに拡縮と移動を適用
    float4x4 world = gPerView.billboardMatrix;
    world[0] *= p.scale.x;
    world[1] *= p.scale.y;
    world[2] *= p.scale.z;
    world[3].xyz = p.translate;
    
    // 頂点の変換と色の受け渡し
    VertexShaderOutput output;
    output.position = mul(mul(input.position, world), gPerView.viewProjection);
    output.normal = mul(input.normal, (float3x3)gPerView.billboardMatrix);
    output.texcoord = input.texcoord;
    output.color = p.color;
    return output;
}
