#include "ScreenPass/ScreenPassCommon.hlsli"
#include "PostProcess/TemporalVelocity.hlsli"

// Reversed-Z perspective projection, deviceZ = B / distance - A.
float MotionViewDistance(float deviceZ)
{
    float2 projection = passData.motionProjection.xy;
    float inverseDistance = (deviceZ + projection.x) / projection.y;
    if (projection.x == 0) { inverseDistance += 1e-8; }
    return rcp(inverseDistance);
}

uint MotionDepthKey(float z, int2 offset)
{
    // The low four bits break equal-depth ties in raster order.
    return ((asuint(z) << 2) & 0xfffffff0u) | (uint(offset.y + 1) << 2) | uint(offset.x + 1);
}

int2 SelectMotionPixel(Texture2D<float> depth, int2 pixel, int2 last, out float selectedZ)
{
    float center = depth.Load(int3(pixel, 0));
    float distance = MotionViewDistance(center);
    float farther = distance + 2 * (distance * passData.motionProjection.z);
    float threshold = abs(passData.motionProjection.y / farther - passData.motionProjection.x - center);
    uint best = MotionDepthKey(center, int2(0, 0));
    // Compare opposite samples as a pair so a smooth depth slope retains its own velocity.
    const int2 axes[4] = {int2(1, 0), int2(0, 1), int2(1, 1), int2(1, -1)};
    [unroll] for (int i = 0; i < 4; ++i)
    {
        int2 d = axes[i];
        float a = depth.Load(int3(clamp(pixel + d, 0, last), 0));
        float b = depth.Load(int3(clamp(pixel - d, 0, last), 0));
        if ((a + b) * 0.5 - center > max(abs(a - b) * 0.25, threshold))
        {
            best = max(best, max(MotionDepthKey(a, d), MotionDepthKey(b, -d)));
        }
    }
    selectedZ = asfloat((best >> 2) & 0x3ffffffcu);
    return clamp(pixel + int2(best & 3u, (best >> 2) & 3u) - 1, 0, last);
}

// InterlockedMax selects the nearest history candidate. Store depth above
// the 5-bit direction and 13-bit length in units of 1/32 of an input pixel.
uint PackMotionCandidate(float z, float2 v)
{
    uint depthBits = f32tof16(z) << 18;
    float2 a = abs(v);
    if (!any(a)) { return depthBits; }
    float t = min(a.x, a.y) / max(a.x, a.y);
    float t2 = t * t;
    float angle = ((t2 * 0.08729290217 - 0.30189499259) * t2 + 1) * t;
    if (a.y > a.x) { angle = 1.5707963705 - angle; }
    if (v.x < 0) { angle = 3.1415927410 - angle; }
    if (v.y < 0) { angle = -angle; }
    uint direction = uint(round(angle * 5.09295797348 + 16)) & 31u;
    return depthBits | (direction << 13) | min(uint(ceil(length(v) * 32)), 8191u);
}

float2 MotionTapWeight(float2 fraction, int2 offset)
{
    return float2(offset.x ? fraction.x : 1 - fraction.x, offset.y ? fraction.y : 1 - fraction.y);
}

[numthreads(8, 8, 1)]
void TemporalMotionClearCS(uint3 id : SV_DispatchThreadID)
{
    if (any(id.xy >= uint2(passData.motionSize.xy))) { return; }
    RWTexture2D<uint> votes = ResourceDescriptorHeap[passData.motionVotesIndex];
    RWTexture2D<uint> candidates = ResourceDescriptorHeap[passData.motionDepthIndex];
    votes[id.xy] = 0;
    candidates[id.xy] = 0;
}

[numthreads(8, 8, 1)]
void TemporalMotionDilateCS(uint3 id : SV_DispatchThreadID)
{
    int2 pixel = int2(id.xy);
    int2 size = int2(passData.motionSize.xy);
    if (any(pixel >= size)) { return; }
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    RWTexture2D<float2> dilated = ResourceDescriptorHeap[passData.dilatedVelocityIndex];
    RWTexture2D<float> previousDepth = ResourceDescriptorHeap[passData.dilatedDepthIndex];
    RWTexture2D<uint> votes = ResourceDescriptorHeap[passData.motionVotesIndex];
    RWTexture2D<uint> candidates = ResourceDescriptorHeap[passData.motionDepthIndex];

    float z;
    int2 chosen = SelectMotionPixel(depth, pixel, size - 1, z);
    float4 source = 0;
    if (passData.velocityIndex != 0xffffffffu)
    {
        Texture2D<float4> velocity = ResourceDescriptorHeap[passData.velocityIndex];
        source = velocity.Load(int3(chosen, 0));
    }
    float2 motion = 0;
    float previousZ = z;
    uint2 bits = uint2(round(source.zw * 65535));
    if (source.x > 0)
    {
        motion = DecodeVelocity(source.xy);
        // ZW hold high and low words of the device depth delta. Bit zero is a surface flag.
        previousZ = saturate(z - asfloat((bits.x << 16) | (bits.y & ~1u)));
    }
    if (bindings.viewBuffer != 0xffffffffu)
    {
        // MeshVelocity supplies the previous surface in the current camera.
        // Use the depth-selected texel's unjittered ray, including on a silhouette.
        StructuredBuffer<float4x4> clipToPrevious = ResourceDescriptorHeap[bindings.viewBuffer];
        float2 ray = (chosen + 0.5 - passData.direction) * passData.motionSize.zw * float2(2, -2) + float2(-1, 1);
        // A cleared depth represents a direction at infinity, even with a finite far plane.
        bool sky = z == 0 && source.x == 0;
        float4 old = mul(clipToPrevious[bindings.viewIndex],
                         float4(ray - motion, sky ? -passData.motionProjection.x : previousZ, 1));
        if (old.w <= 0 || (!sky && (old.z < 0 || old.z > old.w)))
        {
            // The maximum encoded displacement is outside the viewport in both axes.
            dilated[pixel] = 1;
            previousDepth[pixel] = 0;
            return;
        }
        motion = ray - old.xy / old.w;
        previousZ = sky ? 0 : old.z / old.w;
    }
    dilated[pixel] = EncodeVelocity(motion);
    previousDepth[pixel] = (bits.y & 1u) ? -previousZ : previousZ;

    float2 halfSize = passData.motionSize.xy * 0.5;
    float2 invSize = passData.motionSize.zw;
    float2 ndc = (pixel + 0.5) * (invSize * float2(2, -2)) + float2(-1, 1);
    float2 previousUV = ((ndc - motion) * (halfSize * float2(1, -1)) + halfSize) * invSize;
    if (any(previousUV <= -0.5 * invSize) || any(previousUV >= 1 + 0.5 * invSize)) { return; }
    float2 history = previousUV * size - 0.5;
    uint packed = PackMotionCandidate(previousZ, motion * halfSize);
    [unroll] for (uint i = 0; i < 4; ++i)
    {
        int2 offset = int2(i & 1, i >> 1);
        int2 tap = int2(floor(history)) + offset;
        float2 w = MotionTapWeight(frac(history), offset);
        uint vote = uint(round(63 * w.x * w.y));
        if (vote && all(tap >= 0) && all(tap < size))
        {
            InterlockedAdd(votes[tap], vote);
            InterlockedMax(candidates[tap], packed);
        }
    }
}

float MotionConsistency(Texture2D<float2> velocity, int2 pixel, int2 last, float2 motion)
{
    float2 scale = rcp(passData.motionSize.zw * float2(2, -2));
    float2 center = motion * scale;
    float limit = 1;
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            if (x == 0 && y == 0) { continue; }
            int2 delta = int2(x, y);
            int2 tap = clamp(pixel + delta, 0, last);
            float2 other = DecodeVelocity(velocity.Load(int3(tap, 0))) * scale;
            limit = min(limit, 1 - dot(saturate(abs(center - other)), float2(abs(delta))));
        }
    }
    return saturate(limit * 1.1);
}

[numthreads(8, 8, 1)]
void TemporalMotionResolveCS(uint3 id : SV_DispatchThreadID)
{
    int2 pixel = int2(id.xy);
    int2 size = int2(passData.motionSize.xy);
    if (any(pixel >= size)) { return; }
    Texture2D<float2> velocity = ResourceDescriptorHeap[passData.dilatedVelocityIndex];
    Texture2D<float> previousDepth = ResourceDescriptorHeap[passData.dilatedDepthIndex];
    Texture2D<uint> votes = ResourceDescriptorHeap[passData.motionVotesIndex];
    Texture2D<uint> candidates = ResourceDescriptorHeap[passData.motionDepthIndex];
    RWTexture2D<float4> output = ResourceDescriptorHeap[passData.motionIndex];

    float2 encoded = velocity.Load(int3(pixel, 0));
    float2 motion = DecodeVelocity(encoded);
    float signedZ = previousDepth.Load(int3(pixel, 0));
    float distance = MotionViewDistance(abs(signedZ));
    // Preserve the UV conversion order when the footprint lies on a texel boundary.
    precise float2 inv = passData.motionSize.zw * float2(1, -1);
    precise float2 ndc = pixel * (inv * 2) + (inv + float2(-1, 1));
    precise float2 previous = ndc - motion;
    precise float2 halfSize = passData.motionSize.xy * 0.5;
    precise float2 previousUV = (previous * (halfSize * float2(1, -1)) + halfSize) * passData.motionSize.zw;
    float2 history = previousUV * size - 0.5;
    float trust = 0;
    uint best = 0;
    bool valid = false;
    [unroll] for (uint i = 0; i < 4; ++i)
    {
        int2 offset = int2(i & 1, i >> 1);
        int2 tap = int2(floor(history)) + offset;
        if (any(tap < 0) || any(tap >= size)) { continue; }
        valid = true;
        uint packed = candidates.Load(int3(tap, 0));
        best = max(best, packed);
        float depth = MotionViewDistance(f16tof32(packed >> 18));
        float depthTrust = saturate(2 - abs(depth - distance) / (6 * passData.motionProjection.z * depth));
        float density = saturate(1 - 3 * abs(float(votes.Load(int3(tap, 0))) / 63 - 1));
        float2 w = MotionTapWeight(frac(history), offset);
        trust += w.x * w.y * max(depthTrust, density);
    }
    bool onScreen = all(history >= -0.5) && all(history <= passData.motionSize.xy - 0.5);
    if (!onScreen) { trust = 0; }

    // The guide uses the uncorrected velocity. Only the display resolve uses the fallback.
    float magnitude = (best & 8191u) / 32.0;
    if (onScreen && valid && trust < 0.5 && magnitude < 256)
    {
        float theta = ((best >> 13) & 31u) * 0.19634954631 - 3.14159274101;
        encoded = EncodeVelocity(float2(cos(theta), sin(theta)) * magnitude * (2 * passData.motionSize.zw));
    }
    uint flags = uint(trust <= 0.5) | (signedZ < 0 ? 2u : 0u);
    float consistency = MotionConsistency(velocity, pixel, size - 1, motion);
    output[pixel] = float4(encoded, float(flags) / 255, consistency);
}
