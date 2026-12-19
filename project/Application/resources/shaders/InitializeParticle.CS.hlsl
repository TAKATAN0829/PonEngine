#include "GPUParticle.hlsli"
RWStructuredBuffer<Particle> gParticles : register(u0);
RWStructuredBuffer<int> gFreeListIndex : register(u1);
RWStructuredBuffer<uint> gFreeList : register(u2);
ConstantBuffer<PerFrame> gPerFrame : register(b1);

[numthreads(1024, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= kMaxParticles) { return; }
    gParticles[id.x] = (Particle)0;
    gFreeList[id.x] = id.x;
    // 空き番号の山の一番上。空になったら -1。
    if (id.x == 0) { gFreeListIndex[0] = kMaxParticles - 1; }
}
