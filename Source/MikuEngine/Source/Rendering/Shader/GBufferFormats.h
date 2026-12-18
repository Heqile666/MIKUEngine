#pragma once
#include "Rendering/RenderBackend/RenderBackendTextureFormat.h"
#include <array>

namespace MIKU
{
    // GBufferPSMain output order. Reflection, pipeline validation and scene rendering share this layout.
    inline constexpr std::array<RenderBackendTextureFormat, 5> GBufferFormats = {
        RenderBackendTextureFormat::R10G10B10A2Unorm,
        RenderBackendTextureFormat::R8G8B8A8Unorm,
        RenderBackendTextureFormat::R8G8B8A8UnormSrgb,
        RenderBackendTextureFormat::R8G8B8A8Unorm,
        RenderBackendTextureFormat::R32G32Uint
    };
}
