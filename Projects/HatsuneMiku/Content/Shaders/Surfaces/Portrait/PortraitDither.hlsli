#ifndef PORTRAIT_DITHER_INCLUDED
#define PORTRAIT_DITHER_INCLUDED

// Alpha test in the depth, outline and color programs uses the same
// five-sample pattern and the same tile of blue noise.
float PortraitDitherAt(float2 Pixel, float Alpha, float Bias)
{
    uint2 Phase = uint2(Pixel + GetViewUniforms().sampleIndex);
    float Pattern = float(((Phase.y << 1u) + Phase.x) % 5u);
    float Noise = DitherNoise.SampleBias(anisotropicWrap, Pixel / 64, Bias).x;
    return Alpha >= 0.99 ? 1 : Alpha + (Pattern + Noise) * 0.16665 - 0.8333;
}

float PortraitDitherCoverage(VertexOutput Input, float Alpha)
{
    return PortraitDitherAt(Input.position.xy, Alpha, MaterialMipBias());
}

bool IsPortraitDirectionalCaster()
{
    ViewUniforms View = GetViewUniforms();
    return View.shadowDepthPass && all(View.worldToShadow[3].xyz == 0);
}

// The shadow program has a tile-local noise lattice and no display-grid
// LOD compensation. Moving a tile in the atlas must not change coverage.
float PortraitCasterCoverage(VertexOutput Input, Texture2D Base)
{
    bool Directional = IsPortraitDirectionalCaster();
    float Bias = Directional ? 0 : MaterialMipBias();
    float2 Origin = Directional ? GetViewUniforms().rasterViewport.xy : 0;
    float Alpha = Base.SampleBias(anisotropicWrap, Input.uv, Bias).a;
    return PortraitDitherAt(Input.position.xy - Origin, Alpha, Bias);
}
#endif
