#pragma once
#include "Foundation/FundamentalTypes.h"
#include "MeshThumbnailGeometry.h"

namespace MIKU
{
    class RenderGraph;
    class RenderGraphPersistentTexture;
    class ShaderLibrary;

    // The geometry and export destination must remain valid through graph execution.
    bool AddMeshThumbnailPass(RenderGraph& graph, ShaderLibrary& shaders, const MeshThumbnailGeometry& geometry,
                              uint32 size, RenderGraphPersistentTexture*& output);
}
