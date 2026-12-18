#pragma once
#include "Shared/DeferredMaterial.h"
#include "Rendering/Renderer/Resources/ShaderBindings.h"
#include "Rendering/RenderGraph/RenderGraphParameters.h"

namespace MIKU
{
    class RenderGraph;
    struct ShaderLayout;
    void BindDeferredFields(ShaderLayout& layout, ShaderResource& program);
    bool BindDeferredMaterial(RenderGraph& graph, const ShaderBindings& bindings, const ShaderBindings& meshInputs,
                              uint32 drawIndex, RenderGraphParameters& records);
}
