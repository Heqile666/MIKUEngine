#include "BasePass/DefaultSurface.hlsli"

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleDefaultSurface(input);
    if (draw.viewMode == 2) { return float4(0.54, 0.78, 0.87, draw.blendAlpha ? color.a : 1.0); }
    return SurfaceOutput(color.rgb, color.a);
}
