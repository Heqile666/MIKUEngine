#pragma once

#include "Rendering/RenderBackend/RenderBackendTypes.h"
#include <functional>

namespace MIKU
{
    using RenderGraphTextureDescription = RenderBackendTextureDesc;
    using RenderGraphBufferDescription = RenderBackendBufferDescription;

    enum class RenderGraphPassFlags : uint32
    {
        None           = 0,
        Copy           = (1 << 0),
        Compute        = (1 << 1),
        AsyncCompute   = (1 << 2),
        Graphics       = (1 << 3),
        MeshShading    = (1 << 4),
        NeverGetCulled = (1 << 6),
        SkipRenderPass = (1 << 7),
        DebugLabelRegion_DEPRECATED = (1 << 8),
        Readback       = Copy | NeverGetCulled,
    };
    MIKU_ENUM_CLASS_OPERATORS(RenderGraphPassFlags);

    class RenderBackendCommandList;
    class RenderGraphResourceRegistry;
    using RenderGraphExecuteCallback = std::function<void(RenderBackendCommandList&, const RenderGraphResourceRegistry&)>;
}
