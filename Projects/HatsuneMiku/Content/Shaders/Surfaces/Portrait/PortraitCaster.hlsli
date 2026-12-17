#ifndef PORTRAIT_CASTER_INCLUDED
#define PORTRAIT_CASTER_INCLUDED

#include "PortraitCasterBias.hlsli"

void ModifySurfaceVertex(inout VertexOutput Input)
{
    ModifyCasterVertex(Input);
}
#endif
