// @domain Surface

// A neutral multiplier on the back layer. Coverage is controlled by the stencil state.
float4 PSMain(VertexOutput Input) : SV_Target0
{
    return 1;
}
