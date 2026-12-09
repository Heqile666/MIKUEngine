#pragma once
#include "Rendering/Material/ShaderParameters.h"
#include <filesystem>
#include <string>

namespace MIKU
{
    // Both translations use one source snapshot so a reimport cannot mix revisions.
    struct HlslSurfaceSource
    {
        std::string authored;
        std::string bindless;
        bool hasDepthNormalsEntry = false;
    };

    bool LoadHlslSurfaceSource(const std::filesystem::path& file, HlslSurfaceSource& source,
                               ShaderParameterLayout& layout, std::string* error);

    // Shared by descriptor accessors and single-file HLSL globals.
    std::string SurfaceParameterReadExpression(const ShaderParameter& parameter);
}
