#pragma once
#include "Foundation/FundamentalTypes.h"
#include "Rendering/Renderer/MeshThumbnailGeometry.h"

namespace MIKU
{
    class RenderGraph;
    class RenderGraphPersistentTexture;
    class ShaderCollection;

    // The geometry and export destination must remain valid through graph execution.
    bool AddMeshThumbnailPass(RenderGraph& graph, ShaderCollection& shaders, const MeshThumbnailGeometry& geometry,
                              uint32 size, RenderGraphPersistentTexture*& output);
}
