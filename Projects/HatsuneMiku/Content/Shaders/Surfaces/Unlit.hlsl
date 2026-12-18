// @domain Surface
Texture2D BaseColorMap; // @srgb

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 surface = SampleSurface(input, BaseColorMap);
    // The editor's wireframe color is already in display space.
    return draw.viewMode == 2 ? float4(0.54, 0.78, 0.87, draw.blendAlpha ? surface.a : 1.0)
                              : SurfaceOutput(surface.rgb, surface.a);
}
