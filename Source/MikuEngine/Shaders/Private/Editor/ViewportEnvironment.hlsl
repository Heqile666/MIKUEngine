cbuffer ViewConstants : register(b999)
{
    float4x4 worldToClip;
    float4x4 clipToWorld;
};

struct ViewportVertex
{
    float4 position : SV_Position;
    float2 ndc : TEXCOORD0;
    float3 ray : TEXCOORD1;
    float3 rayOrigin : TEXCOORD2;
};

ViewportVertex VSMain(uint id : SV_VertexID)
{
    ViewportVertex output;
    float2 uv = float2((id << 1) & 2, id & 2);
    output.ndc = uv * 2.0 - 1.0;
    output.position = float4(output.ndc, 0.0, 1.0);
    // Unproject the near and far boundaries for both orthographic and perspective rays.
    float4 nearPoint = mul(clipToWorld, float4(output.ndc, 1, 1));
    float4 farPoint = mul(clipToWorld, float4(output.ndc, 0, 1));
    output.rayOrigin = nearPoint.xyz / nearPoint.w;
    output.ray = farPoint.xyz - output.rayOrigin * farPoint.w;
    return output;
}

float4 StudioPS(ViewportVertex input) : SV_Target
{
    float elevation = normalize(input.ray).y;
    float3 horizon = float3(0.155, 0.184, 0.218);
    float3 pole = elevation > 0 ? float3(0.080, 0.098, 0.127) : float3(0.106, 0.126, 0.154);
    float3 studio = lerp(horizon, pole, smoothstep(0.0, 0.58, abs(elevation)));
    float vignette = 1.0 - 0.11 * saturate(dot(input.ndc, input.ndc) * 0.5);
    return float4(studio * vignette, 1);
}

float GridCoverage(float2 position, float spacing, float2 footprint, float width)
{
    float2 pixels = abs(frac(position / spacing + 0.5) - 0.5) * spacing / footprint;
    return 1.0 - smoothstep(width - 0.45, width + 0.55, min(pixels.x, pixels.y));
}

struct GridPixel { float4 color : SV_Target; float depth : SV_Depth; };

GridPixel GridPS(ViewportVertex input)
{
    float3 ray = normalize(input.ray);
    float vertical = (ray.y < 0 ? -1.0 : 1.0) * max(abs(ray.y), 0.00001);
    float distance = -input.rayOrigin.y / vertical;
    float3 hit = input.rayOrigin + ray * distance;
    hit.y = 0;
    float2 footprint = max(fwidth(hit.xz), 0.000001);
    float4 clipPoint = mul(worldToClip, float4(hit, 1));
    if (distance <= 0 || clipPoint.w <= 0 || clipPoint.z < 0 || clipPoint.z > clipPoint.w) { discard; }

    // Transition between world-space scales as the projected line density approaches one pixel.
    float level = max(0.0, log2(max(footprint.x, footprint.y) * 8.0 / 0.1) / log2(5.0));
    float spacing = 0.1 * pow(5.0, floor(level));
    float mixLevel = smoothstep(0, 1, frac(level));
    float minor = GridCoverage(hit.xz, spacing, footprint, 0.45) * 0.19 * (1.0 - mixLevel);
    float major = GridCoverage(hit.xz, spacing * 5.0, footprint, 0.60) * lerp(0.32, 0.19, mixLevel);
    float coarse = GridCoverage(hit.xz, spacing * 25.0, footprint, 0.65) * 0.32;
    float alpha = max(max(minor, major), coarse);
    float3 color = float3(0.59, 0.65, 0.71);

    float2 axis = 1.0 - smoothstep(0.40, 1.35, abs(hit.xz) / footprint);
    color = lerp(color, float3(0.63, 0.42, 0.44), axis.y);
    color = lerp(color, float3(0.36, 0.52, 0.70), axis.x);
    alpha = max(alpha, max(axis.x, axis.y) * 0.50);
    float reach = max(12.0, abs(input.rayOrigin.y) * 36.0);
    alpha *= (1.0 - smoothstep(reach * 0.22, reach, distance)) * smoothstep(0.018, 0.16, abs(ray.y));
    GridPixel output;
    output.color = float4(color, alpha);
    output.depth = clipPoint.z / clipPoint.w;
    return output;
}
