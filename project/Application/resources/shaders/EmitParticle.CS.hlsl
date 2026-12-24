#include "GPUParticle.hlsli"
RWStructuredBuffer<Particle> gParticles : register(u0);
RWStructuredBuffer<int> gFreeListIndex : register(u1);
RWStructuredBuffer<uint> gFreeList : register(u2);
ConstantBuffer<PerFrame> gPerFrame : register(b1);

struct EmitterSphere
{
    float3 translate;
    float radius;
    uint count;
    float frequency;
    float frequencyTime;
    uint emit;
};
ConstantBuffer<EmitterSphere> gEmitter : register(b0);

// パーティクル発生用の乱数生成
struct RandomGenerator
{
    uint seed;
    float Generate1d()
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return (seed >> 8) / 16777216.0f;
    }
    float3 Generate3d()
    {
        float x = Generate1d();
        float y = Generate1d();
        float z = Generate1d();
        return float3(x, y, z);
    }
};

[numthreads(1, 1, 1)]
void main()
{
    if (gEmitter.emit == 0) { return; }

    // 経過時間からシードを設定
    RandomGenerator random;
    random.seed = asuint(gPerFrame.time) | 1u;
    for (uint i = 0; i < gEmitter.count; ++i)
    {
        // 一番上の空き番号を借りる。空なら減らした分を戻す。
        int top;
        InterlockedAdd(gFreeListIndex[0], -1, top);
        if (top < 0 || top >= kMaxParticles)
        {
            InterlockedAdd(gFreeListIndex[0], 1);
            break;
        }
        uint particleIndex = gFreeList[top];

        // 球面上の方向を計算
        float3 r = random.Generate3d();
        float y = 2 * r.x - 1;
        float angle = 6.2831853f * r.y;
        float radius = sqrt(saturate(1 - y * y));
        float3 direction = float3(radius * cos(angle), y, radius * sin(angle));

        // 発生位置・速度・寿命・色の設定
        Particle p = (Particle)0;
        p.translate = gEmitter.translate + direction * (gEmitter.radius * pow(r.z, 1.0f / 3.0f));
        p.scale = (0.10f + 0.18f * random.Generate1d()).xxx;
        p.velocity = direction * 2.5f + float3(0, 4, 0);
        p.lifeTime = 1.5f + random.Generate1d();
        p.color = float4(0.3f + 0.7f * random.Generate3d(), 1);
        gParticles[particleIndex] = p;
    }
}
