#pragma once
#include "Rendering/RenderBackend/RenderBackendTypes.h"
#include <optional>

namespace MIKU
{
    // Optional surface state. The ordinary opaque/translucent defaults need no override.
    struct SurfaceRenderState
    {
        // Unspecified uses the opaque/masked default; translucent depth participation is explicit.
        std::optional<bool> depthPrepass;
        bool prepassNormalWrite = true;
        std::optional<RenderBackendDepthStencilStateDescription> prepassDepthStencil;
        std::optional<RenderBackendDepthStencilStateDescription> depthStencil;
        std::optional<RenderBackendColorBlendAttachmentState> colorBlend;
        uint8 stencilReference = 0;
        std::optional<uint8> prepassStencilReference;
        int32 translucencySortPriority = 0;
    };
}
