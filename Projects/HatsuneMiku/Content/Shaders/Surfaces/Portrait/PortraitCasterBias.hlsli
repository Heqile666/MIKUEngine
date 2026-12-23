#ifndef PORTRAIT_CASTER_BIAS_INCLUDED
#define PORTRAIT_CASTER_BIAS_INCLUDED

// Only orthographic shadow draws have a constant homogeneous W. Recover the
// cast direction from the live light projection as it follows its component.
void ModifyCasterVertex(inout VertexOutput Input)
{
    ViewUniforms View = GetViewUniforms();
    // A fitted directional pass (2) uses receiver bias. Applying a portrait
    // crop's normalized displacement there would lift feet off the floor.
    if (View.shadowDepthPass != 1u || any(View.worldToShadow[3].xyz != 0)) { return; }
    float3 Axis = normalize(View.worldToShadow[2].xyz);
    float Cosine = saturate(abs(dot(Input.normal, Axis)));
    float Slope = Cosine > 0 ? saturate(sqrt(saturate(1 - Cosine * Cosine)) / Cosine) : 1;
    Input.position.z -= (CastBias.x + Slope * CastBias.y) * Input.position.w;
}
#endif
