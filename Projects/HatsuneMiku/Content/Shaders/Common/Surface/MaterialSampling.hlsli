#ifndef MATERIAL_SAMPLING_INCLUDED
#define MATERIAL_SAMPLING_INCLUDED

// The material sampler LOD is specified on the display grid. Derivatives
// are measured on the shading grid, so compensate for reconstruction.
float MaterialMipBias()
{
    ViewUniforms View = GetViewUniforms();
    return log2(max(View.viewportSize.x, 1.0) / max(View.displaySize.x, 1.0)) - 0.3;
}
#endif
