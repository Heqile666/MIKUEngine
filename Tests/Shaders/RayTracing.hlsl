cbuffer DispatchConstants : register(b999)
{
    uint SceneIndex;
    uint OutputIndex;
    uint OutputOffset;
    uint ArgumentsIndex;
};

RayDesc CameraRay(uint pixel)
{
    RayDesc ray;
    ray.Origin = float3(2.0 * pixel, 0, -1);
    ray.Direction = float3(0, 0, 1);
    ray.TMin = 0.0;
    ray.TMax = 10.0;
    return ray;
}

#ifdef INLINE_QUERY
[numthreads(3, 1, 1)]
void QueryCS(uint3 index : SV_DispatchThreadID)
{
    RaytracingAccelerationStructure scene = ResourceDescriptorHeap[SceneIndex];
    RayQuery<RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES> query;
    query.TraceRayInline(scene, RAY_FLAG_NONE, 0xff, CameraRay(index.x));
    while (query.Proceed()) {}
    RWByteAddressBuffer output = ResourceDescriptorHeap[OutputIndex];
    output.Store(OutputOffset + 4 * index.x, query.CommittedStatus() == COMMITTED_TRIANGLE_HIT ? query.CommittedInstanceID() : 15);
    if (index.x == 0)
    {
        RWByteAddressBuffer args = ResourceDescriptorHeap[ArgumentsIndex];
        args.Store3(4, uint3(3, 1, 1));
    }
}
#else
cbuffer RecordConstants : register(b0, space1)
{
    uint RecordValue;
};

struct Payload { uint value; };
struct BoxAttributes { float2 uv; };

[shader("raygeneration")]
void TracePrimary()
{
    uint pixel = DispatchRaysIndex().x;
    RaytracingAccelerationStructure scene = ResourceDescriptorHeap[SceneIndex];
    Payload payload = { 0 };
    TraceRay(scene, RAY_FLAG_NONE, 0xff, 0, 1, 0, CameraRay(pixel), payload);
    RWByteAddressBuffer output = ResourceDescriptorHeap[OutputIndex];
    output.Store(OutputOffset + 4 * pixel, payload.value);
}

[shader("miss")]
void Background(inout Payload payload)
{
    payload.value = RecordValue;
}

[shader("closesthit")]
void TriangleHit(inout Payload payload, BuiltInTriangleIntersectionAttributes attributes)
{
    payload.value = RecordValue + InstanceID();
}

[shader("intersection")]
void IntersectBox()
{
    BoxAttributes attributes = { float2(0, 0) };
    ReportHit(1.0, 0, attributes);
}

[shader("closesthit")]
void BoxHit(inout Payload payload, BoxAttributes attributes)
{
    payload.value = RecordValue + InstanceID();
}
#endif
