#include "Shared/ShaderRoot.h"
#include "Shared/ParticleData.h"

// The stream is sampled analytically. A seek or a second camera never advances a shared simulation.
uint Hash(uint x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}

float Unit(uint x) { return float(Hash(x) >> 8) / 16777216.0; }
float3 SignedVector(uint key)
{
    return 2 * float3(Unit(key), Unit(key + 1), Unit(key + 2)) - 1;
}

ParticleResult Simulate(ParticleRange range, uint id, float4x4 source, float4x4 viewToWorld)
{
    uint index = range.firstSource * range.copies + id;
    uint seed = Hash(range.seed ^ Hash(index / range.copies));
    float cycles = range.phase + (float(index % range.copies) + Unit(seed)) / range.copies;
    uint generation = range.generation + uint(floor(cycles));
    uint key = Hash(seed ^ Hash(index) ^ Hash(generation));
    float age = frac(cycles);
    float t = age * range.lifetime;
    float3 speed = range.velocity + range.velocitySpread * SignedVector(key + 3);
    float3 offset = range.spawnExtent * SignedVector(key) + t * (speed + 0.5 * t * range.acceleration);
    float enter = range.fadeIn > 0 ? smoothstep(0, range.fadeIn, age) : 1;
    float leave = range.fadeOut > 0 ? smoothstep(0, range.fadeOut, 1 - age) : 1;
    float size = lerp(range.startScale, range.endScale, age);
    float sine, cosine;
    sincos(range.spin * t, sine, cosine);
    float3x3 basis = mul(float3x3(cosine, -sine, 0, sine, cosine, 0, 0, 0, 1), (float3x3)source) * size;
    float3 center = mul(range.parent, float4(source._m03_m13_m23 + offset, 1)).xyz;
    if ((range.flags & ParticleFaceCamera) != 0)
    {
        float3 scale = float3(length(range.parent._m00_m10_m20), length(range.parent._m01_m11_m21),
                              length(range.parent._m02_m12_m22));
        basis = mul((float3x3)viewToWorld, basis);
        basis[0] *= scale;
        basis[1] *= scale;
        basis[2] *= scale;
    }
    else { basis = mul((float3x3)range.parent, basis); }
    ParticleResult result;
    result.world = float4x4(float4(basis[0], center.x), float4(basis[1], center.y),
                           float4(basis[2], center.z), float4(0, 0, 0, 1));
    result.state = float4(t, age, enter * leave, Unit(key + 6));
    return result;
}

bool Outside(float4 plane, float3 bounds)
{
    return plane.w + dot(abs(plane.xyz), bounds) < 0;
}

bool Visible(float4x4 clip, ParticleRange range)
{
    float3 box = range.bounds;
    if (Outside(clip[3] - clip[0], box) || Outside(clip[3] + clip[0], box) ||
        Outside(clip[3] - clip[1], box) || Outside(clip[3] + clip[1], box)) { return false; }
    return (range.flags & ParticleSky) != 0 || !(Outside(clip[2], box) || Outside(clip[3] - clip[2], box));
}

groupshared uint VisibleBits[4];

[numthreads(ParticleTileSize, 1, 1)]
void SimulateCS(uint3 group : SV_GroupID, uint lane : SV_GroupIndex)
{
    StructuredBuffer<ParticlePassData> passes = ResourceDescriptorHeap[bindings.passBuffer];
    ParticlePassData passData = passes[0];
    StructuredBuffer<ParticleRange> ranges = ResourceDescriptorHeap[bindings.drawBuffer];
    ParticleRange range = ranges[bindings.drawIndex];
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[bindings.viewBuffer];
    StructuredBuffer<float4x4> sources = ResourceDescriptorHeap[passData.sources];
    RWStructuredBuffer<ParticleResult> particles = ResourceDescriptorHeap[passData.particles];
    RWStructuredBuffer<uint4> masks = ResourceDescriptorHeap[passData.masks];
    if (lane < 4) { VisibleBits[lane] = 0; }
    GroupMemoryBarrierWithGroupSync();
    uint id = group.x * ParticleTileSize + lane;
    if (id < range.particleCount)
    {
        float4x4 source = sources[range.sourceBase + id / range.copies];
        ParticleResult p = Simulate(range, id, source, views[0].viewToWorld);
        if (Visible(mul(views[0].worldToClip, p.world), range))
        {
            particles[range.particleBase + id] = p;
            InterlockedOr(VisibleBits[lane / 32], 1u << (lane % 32));
        }
    }
    GroupMemoryBarrierWithGroupSync();
    if (lane == 0) { masks[range.tileBase + group.x] = uint4(VisibleBits[0], VisibleBits[1], VisibleBits[2], VisibleBits[3]); }
}

uint Count(uint4 bits)
{
    uint4 n = countbits(bits);
    return n.x + n.y + n.z + n.w;
}

DrawTransform MakeTransform(float4x4 world, ViewUniforms view)
{
    float3x3 m = (float3x3)world;
    float3x3 cofactor = float3x3(cross(m[1], m[2]), cross(m[2], m[0]), cross(m[0], m[1]));
    float det = dot(m[0], cofactor[0]);
    float3x3 normal = det != 0 ? cofactor / det : float3x3(1,0,0, 0,1,0, 0,0,1);
    DrawTransform result;
    result.localToClip = mul(view.worldToClip, world);
    result.localToWorld = world;
    result.normalToWorld = float4x4(float4(normal[0], 0), float4(normal[1], 0), float4(normal[2], 0),
                                    float4(-mul(world._m03_m13_m23, normal), 1));
    float4x4 rotation = view.worldToView;
    rotation._m03_m13_m23 = 0;
    result.normalToView = mul(rotation, result.normalToWorld);
    return result;
}

// Prefix counts preserve slot order without relying on wave size or workgroup scheduling.
groupshared uint TileBase;

[numthreads(ParticleTileSize, 1, 1)]
void BuildDrawsCS(uint3 group : SV_GroupID, uint lane : SV_GroupIndex)
{
    StructuredBuffer<ParticlePassData> passes = ResourceDescriptorHeap[bindings.passBuffer];
    ParticlePassData passData = passes[0];
    StructuredBuffer<ParticleRange> ranges = ResourceDescriptorHeap[bindings.drawBuffer];
    ParticleRange range = ranges[bindings.drawIndex];
    StructuredBuffer<ParticleResult> particles = ResourceDescriptorHeap[passData.particles];
    StructuredBuffer<uint4> masks = ResourceDescriptorHeap[passData.masks];
    StructuredBuffer<ParticleDraw> draws = ResourceDescriptorHeap[passData.draws];
    RWByteAddressBuffer arguments = ResourceDescriptorHeap[passData.arguments];
    if (lane == 0) { TileBase = 0; }
    GroupMemoryBarrierWithGroupSync();
    for (uint i = lane; i < group.x; i += ParticleTileSize)
    {
        InterlockedAdd(TileBase, Count(masks[range.tileBase + i]));
    }
    GroupMemoryBarrierWithGroupSync();
    uint4 mask = masks[range.tileBase + group.x];
    if (lane == 0 && group.x + 1 == range.tileCount)
    {
        for (uint i = 0; i < range.drawCount; ++i)
        {
            ParticleDraw draw = draws[range.drawBase + i];
            arguments.Store4(draw.argumentIndex * 16, uint4(draw.vertexCount, TileBase + Count(mask), 0, 0));
            if (draw.headerBytes > 0)
            {
                ByteAddressBuffer src = ResourceDescriptorHeap[passData.sourceInputs];
                RWByteAddressBuffer dst = ResourceDescriptorHeap[passData.outputInputs];
                for (uint b = 0; b < draw.headerBytes; b += 4) { dst.Store(draw.outputOffset + b, src.Load(draw.sourceOffset + b)); }
            }
        }
    }
    uint word = lane / 32, bit = 1u << (lane % 32);
    if ((mask[word] & bit) == 0) { return; }
    uint output = TileBase + countbits(mask[word] & (bit - 1));
    for (uint i = 0; i < word; ++i) { output += countbits(mask[i]); }
    uint id = group.x * ParticleTileSize + lane;
    ParticleResult particle = particles[range.particleBase + id];
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[bindings.viewBuffer];
    RWStructuredBuffer<DrawTransform> transforms = ResourceDescriptorHeap[passData.transforms];
    transforms[range.particleBase + output] = MakeTransform(particle.world, views[0]);
    for (uint i = 0; i < range.drawCount; ++i)
    {
        ParticleDraw draw = draws[range.drawBase + i];
        if (!draw.stride) { continue; }
        ByteAddressBuffer src = ResourceDescriptorHeap[passData.sourceInputs];
        RWByteAddressBuffer dst = ResourceDescriptorHeap[passData.outputInputs];
        uint from = draw.sourceOffset + draw.headerBytes + (range.firstSource + id / range.copies) * draw.stride;
        uint to = draw.outputOffset + draw.headerBytes + output * draw.stride;
        for (uint b = 0; b < draw.stride; b += 4)
        {
            uint value = src.Load(from + b);
            if (b - draw.stateOffset < 16 && draw.stateOffset != 0xffffffffu)
            { value = asuint(particle.state[(b - draw.stateOffset) / 4]); }
            dst.Store(to + b, value);
        }
    }
}
