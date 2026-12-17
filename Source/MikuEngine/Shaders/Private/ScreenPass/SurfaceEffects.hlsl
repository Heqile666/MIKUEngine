#include "Private/ScreenPass/ScreenPassCommon.hlsli"
#include "Shared/SceneDrawData.h"

ViewUniforms SurfaceView()
{
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[bindings.viewBuffer];
    return views[bindings.viewIndex];
}

float3 Reconstruct(float2 uv, float depth, float4x4 clipToView)
{
    float4 p = mul(clipToView, float4(uv * float2(2, -2) + float2(-1, 1), depth, 1));
    return p.xyz / max(p.w, 1e-7);
}

bool Project(float3 p, float4x4 viewToClip, out float2 uv)
{
    float4 clip = mul(viewToClip, float4(p, 1));
    uv = clip.xy / max(clip.w, 1e-7) * float2(0.5, -0.5) + 0.5;
    return clip.w > 0 && clip.z > 0 && clip.z < clip.w && all(uv > 0) && all(uv < 1);
}

SamplerState pointClamp : register(s101);

// The first 2x2 footprint uses the opaque depth, clamped as a block at
// odd view extents. The other levels read the preceding half-float target.
float ReflectionDepthPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    uint w, h;
    depth.GetDimensions(w, h);
    uint2 size = uint2(w, h);
    uint2 pixel = min(2u * uint2(input.position.xy), max(size, 2u) - 2u);
    float4 taps = depth.GatherRed(pointClamp, (float2(pixel) + 1) / size);
    float z = min(min(taps.x, taps.y), min(taps.z, taps.w));
    if (passData.parameters.x != 0)
    {
        ViewUniforms view = SurfaceView();
        // Compare perspective rays in near / distance, independent of
        // the far clipping plane. No background mesh means infinite range.
        if (view.viewToClip[3][2] != 0)
        {
            float bias = view.viewToClip[2][2];
            if (z > 0) { z = (z + bias) / (1 + bias); }
            else if (passData.colorIndex != 0xffffffffu)
            {
                Texture2D<float> sky = ResourceDescriptorHeap[passData.colorIndex];
                float4 background = sky.GatherRed(pointClamp, (float2(pixel) + 1) / size);
                float4 d = lerp(background, (taps + bias) / (1 + bias), float4(taps > 0));
                z = min(min(d.x, d.y), min(d.z, d.w));
            }
        }
        uint bits = f32tof16(z);
        z = f16tof32(bits - uint(f16tof32(bits) > z));
    }
    return z;
}

// Inverse of HierarchicalReflectionSurface in MeshSurface.hlsli.
float3 ReflectionNormal(float3 field, out float roughness)
{
    uint3 packed = f32tof16(abs(field)) - 0x2000u;
    uint3 bits = packed & 7u;
    roughness = float(bits.x | (bits.y << 3) | (bits.z << 6)) / 255;
    return normalize(float3(packed >> 3) * (2.0 / 1023) - 1);
}

// Trace the projected ray in four groups of four. The footprint grows
// every two steps. Return straight RGB and the same confidence convention
// as the short-range path. Only this frame's opaque snapshot is sampled.
float4 TraceHierarchicalReflection(ViewUniforms view, float2 pixel, float3 p, float3 ray, float roughness)
{
    if (passData.quarterDepthIndex == 0xffffffffu || passData.eighthDepthIndex == 0xffffffffu) { return 0; }
    Texture2D<float> quarter = ResourceDescriptorHeap[passData.quarterDepthIndex];
    Texture2D<float> eighth = ResourceDescriptorHeap[passData.eighthDepthIndex];
    float distance = min(-p.z, 10000);
    if (ray.z > 0) { distance = min(distance, -0.95 * p.z / ray.z); }
    float3 end = p + distance * ray;
    float4 a = mul(view.viewToClip, float4(p, 1));
    float4 b = mul(view.viewToClip, float4(end, 1));
    if (a.w <= 0 || b.w <= 0 || distance <= 0) { return 0; }
    float4 axial = mul(view.viewToClip, float4(p.xy, p.z - distance, 1));
    bool perspective = view.viewToClip[3][2] != 0;
    if (perspective)
    {
        a.z = b.z = axial.z = view.depthReconstruction.z;
    }
    float3 origin = a.xyz / a.w;
    float3 span = b.xyz / b.w - origin;
    float radius = length(span.xy) * 0.5;
    if (radius <= 1e-8) { return 0; }
    float2 edge = 1 - max(abs(radius * origin.xy + span.xy) - radius, 0) / max(abs(span.xy), 1e-20);
    span *= min(edge.x, edge.y) / radius;
    float thickness = max(perspective ? abs(span.z) : 0, 4 * (origin.z - axial.z / axial.w)) / 16;
    float2 scale = passData.parameters.xy;
    float2 noiseUV = pixel + passData.parameters.z * float2(32.665, 11.815);
    float jitter = frac(frac(dot(noiseUV, float2(0.06711056, 0.00583715))) * 52.982918) - 0.5;
    float3 delta = float3(span.xy * float2(0.5, -0.5) * scale, span.z) / 16;
    float3 start = float3((origin.xy * float2(0.5, -0.5) + 0.5) * scale, origin.z) + jitter * delta;
    float previous = 0;
    float mip = 1;
    [loop] for (uint i = 0; i < 16; i += 4)
    {
        float4 gap;
        [unroll] for (uint j = 0; j < 4; ++j)
        {
            float3 samplePoint = start + float(i + j + 1) * delta;
            float lod = j < 2 ? mip : mip + roughness * 0.5;
            float z = lod < 1.5 ? quarter.SampleLevel(pointClamp, samplePoint.xy, 0)
                                : eighth.SampleLevel(pointClamp, samplePoint.xy, 0);
            gap[j] = samplePoint.z - z;
        }
        bool4 found = abs(gap + thickness) < thickness;
        if (any(found))
        {
            float before = found.x ? previous : found.y ? gap.x : found.z ? gap.y : gap.z;
            float after = found.x ? gap.x : found.y ? gap.y : found.z ? gap.z : gap.w;
            float t = i + (found.x ? 0 : found.y ? 1 : found.z ? 2 : 3) + saturate(before / (before - after));
            float2 hit = (start.xy + t * delta.xy) / scale;
            float2 fade = saturate(abs(hit * 2 - 1) * 5 - 4);
            Texture2D<float4> scene = ResourceDescriptorHeap[passData.colorIndex];
            return float4(max(0, scene.SampleLevel(pointClamp, hit, 0).rgb), saturate(1 - dot(fade, fade)));
        }
        previous = gap.w;
        mip += roughness;
    }
    return 0;
}

// TranslucentSurfaceData stores a world normal and the receiver's own reverse-Z
// depth. Opaque depth is left untouched and used only for ray intersections.
float4 ScreenSpaceReflectionsPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> receivers = ResourceDescriptorHeap[passData.normalIndex];
    float4 receiver = receivers.Load(int3(input.position.xy, 0));
    if (receiver.a <= 0) { return 0; }
    ViewUniforms view = SurfaceView();
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    Texture2D<float4> scene = ResourceDescriptorHeap[passData.colorIndex];
    float2 uv = input.position.xy * view.viewportSize.zw;
    float3 position = Reconstruct(uv, receiver.a, view.clipToView);
    bool hierarchical = receiver.b < 0;
    float roughness = 0;
    float3 worldNormal = receiver.xyz * 2 - 1;
    if (hierarchical) { worldNormal = ReflectionNormal(receiver.xyz, roughness); }
    float3 normal = normalize(mul((float3x3)view.worldToView, worldNormal));
    float3 incident = view.viewToClip[3][2] == 0 ? float3(0, 0, -1) : normalize(position);
    float3 ray = reflect(incident, normal);
    if (hierarchical)
    {
        return TraceHierarchicalReflection(view, input.position.xy, position, ray, roughness);
    }
    if (dot(ray, normal) <= 0) { return 0; }
    float pixelSize = 2 * view.viewportSize.w / abs(view.viewToClip[1][1]);
    if (view.viewToClip[3][2] != 0) { pixelSize *= abs(position.z); }
    float bias = max(0.001, pixelSize * 1.5);
    float3 origin = position + normal * bias;
    float previous = bias;
    float stepSize = max(bias * 3, 0.008 * abs(position.z));
    [loop] for (uint i = 0; i < 24; ++i)
    {
        float distance = previous + stepSize;
        float3 samplePosition = origin + ray * distance;
        float2 sampleUV;
        if (!Project(samplePosition, view.viewToClip, sampleUV)) { break; }
        float z = depth.Load(int3(sampleUV * view.viewportSize.xy, 0));
        if (z > 0 && samplePosition.z <= Reconstruct(sampleUV, z, view.clipToView).z)
        {
            float low = previous, high = distance;
            [unroll] for (uint j = 0; j < 5; ++j)
            {
                float mid = (low + high) * 0.5;
                float3 p = origin + ray * mid;
                float2 testUV;
                Project(p, view.viewToClip, testUV);
                float surface = depth.Load(int3(testUV * view.viewportSize.xy, 0));
                if (surface > 0 && p.z <= Reconstruct(testUV, surface, view.clipToView).z)
                {
                    high = mid;
                    sampleUV = testUV;
                    z = surface;
                }
                else { low = mid; }
            }
            float gap = Reconstruct(sampleUV, z, view.clipToView).z - (origin.z + ray.z * high);
            float thickness = max(4 * bias, 0.012 * abs(samplePosition.z));
            float2 edge = min(sampleUV, 1 - sampleUV);
            float confidence = smoothstep(0, 0.045, min(edge.x, edge.y)) *
                               (1 - smoothstep(thickness, 2 * thickness, gap)) * smoothstep(bias, 4 * bias, high);
            return float4(scene.SampleLevel(linearClamp, sampleUV, 0).rgb, confidence);
        }
        previous = distance;
        stepSize *= 1.23;
    }
    return 0;
}

// Return the distance in metres to the nearest visible opaque edge. Search
// in screen space, then measure in view space to reject unrelated silhouettes.
float SurfaceContactPS(ScreenVertex input) : SV_Target0
{
    ViewUniforms view = SurfaceView();
    Texture2D<float4> receivers = ResourceDescriptorHeap[passData.normalIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    float2 uv = input.position.xy * passData.inverseSize;
    float z = receivers.Load(int3(uv * view.viewportSize.xy, 0)).a;
    if (z <= 0) { return 1; }
    float3 origin = Reconstruct(uv, z, view.clipToView);
    float w = mul(view.viewToClip, float4(origin, 1)).w;
    float2 scale = 0.5 * abs(float2(view.viewToClip[0][0], view.viewToClip[1][1])) / max(w, 1e-6);
    float nearestSq = 1;
    const float2 dirs[8] = {float2(1,0), float2(-1,0), float2(0,1), float2(0,-1),
        float2(0.7071,0.7071), float2(-0.7071,0.7071), float2(0.7071,-0.7071), float2(-0.7071,-0.7071)};
    [loop] for (uint i = 0; i < 8; ++i)
    {
        float2 stepUV = dirs[i] * scale;
        float low = 0;
        [loop] for (float high = 0.015625; high <= 1; high *= 2)
        {
            float2 sampleUV = uv + stepUV * high;
            if (any(sampleUV <= 0) || any(sampleUV >= 1)) { break; }
            if (receivers.Load(int3(sampleUV * view.viewportSize.xy, 0)).a > 0) { low = high; continue; }
            float edge = high;
            [unroll] for (uint j = 0; j < 4; ++j)
            {
                float mid = 0.5 * (edge + low);
                float2 testUV = uv + stepUV * mid;
                if (receivers.Load(int3(testUV * view.viewportSize.xy, 0)).a > 0) { low = mid; }
                else { edge = mid; }
            }
            sampleUV = uv + stepUV * edge;
            float d = depth.Load(int3(sampleUV * view.viewportSize.xy, 0));
            if (d > 0)
            {
                float3 delta = Reconstruct(sampleUV, d, view.clipToView) - origin;
                nearestSq = min(nearestSq, dot(delta, delta));
            }
            break;
        }
    }
    return sqrt(nearestSq);
}

// In weighted mode RG is UV displacement, B weighted device depth and A total
// coverage. Preserve a foreground silhouette when the offset crosses it.
float4 DistortionApplyPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> field = ResourceDescriptorHeap[passData.normalIndex];
    Texture2D<float4> scene = ResourceDescriptorHeap[passData.colorIndex];
    float4 d = field.Load(int3(input.position.xy, 0));
    float4 original = scene.Load(int3(input.position.xy, 0));
    ViewUniforms view = SurfaceView();
    if (view.additiveDistortion)
    {
        float2 shifted = input.position.xy * view.viewportSize.zw + (d.rg - d.ba) * 0.25;
        float2 edge = view.viewportSize.zw * 0.5;
        if (any(shifted < edge) || any(shifted > 1 - edge)) { return original; }
        return scene.SampleLevel(pointClamp, shifted, 0);
    }
    if (d.a <= 1e-5) { return original; }
    float2 uv = input.position.xy * view.viewportSize.zw + d.xy / max(1, d.a);
    if (any(uv <= 0) || any(uv >= 1)) { return original; }
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    if (depth.Load(int3(uv * view.viewportSize.xy, 0)) > d.z / d.a * 1.002) { return original; }
    return float4(scene.SampleLevel(linearClamp, uv, 0).rgb, original.a);
}
