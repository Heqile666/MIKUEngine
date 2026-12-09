#pragma once
#include "Foundation/FundamentalTypes.h"
#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include <vector>

namespace MIKU
{
    class RenderGraph;
    class RenderGraphPersistentBuffer;
    class RenderGraphPersistentTexture;

    struct SurfaceTextureBinding
    {
        uint32 byteOffset;
        RenderGraphPersistentTexture* texture;
    };

    struct SurfaceBufferBinding
    {
        uint32 byteOffset;
        RenderGraphPersistentBuffer* buffer;
    };

    // Shared by mesh surfaces and full-screen effects. Descriptor indices belong to the renderer.
    struct ShaderParameterBindings
    {
        std::vector<uint32> words;
        std::vector<SurfaceTextureBinding> textures;
        std::vector<SurfaceBufferBinding> buffers;
    };

    bool AppendShaderParameters(RenderGraph& graph, const ShaderParameterBindings& bindings,
        std::vector<uint32>& words, std::vector<RenderGraphTextureHandle>& textures,
        std::vector<RenderGraphBufferHandle>& buffers, uint32& byteOffset);
}
