#include "GPUParticle.hlsli"
RWStructuredBuffer<Particle> gParticles : register(u0);
RWStructuredBuffer<int> gFreeListIndex : register(u1);
RWStructuredBuffer<uint> gFreeList : register(u2);
ConstantBuffer<PerFrame> gPerFrame : register(b1);

[numthreads(1024, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    uint particleIndex = id.x;
    if (particleIndex >= kMaxParticles) { return; }
    Particle p = gParticles[particleIndex];
    // 返却済みの番号を二度返さない。
    if (p.color.a == 0) { return; }

    p.velocity.y -= 9.8f * gPerFrame.deltaTime;
    p.translate += p.velocity * gPerFrame.deltaTime;
    p.currentTime += gPerFrame.deltaTime;
    p.color.a = saturate(1 - p.currentTime / p.lifeTime);
    if (p.color.a == 0)
    {
        p.scale = 0;
        int oldTop;
        InterlockedAdd(gFreeListIndex[0], 1, oldTop);
        // InterlockedAdd が返すのは加算前の位置。新しい位置に番号を戻す。
        if (oldTop >= -1 && oldTop + 1 < kMaxParticles)
        {
            gFreeList[oldTop + 1] = particleIndex;
        }
        else
        {
            InterlockedAdd(gFreeListIndex[0], -1);
        }
    }
    gParticles[particleIndex] = p;
}
