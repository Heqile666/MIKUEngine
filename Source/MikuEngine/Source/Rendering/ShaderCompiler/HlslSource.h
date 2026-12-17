#pragma once
#include "Rendering/Shader/ShaderLayout.h"
#include "Rendering/Shader/Shader.h"
#include <filesystem>
#include <string>
#include <string_view>
#include <optional>

namespace MIKU
{
    // Both translations use one source snapshot so a reimport cannot mix revisions.
    struct HlslSource
    {
        ShaderTarget target = ShaderTarget::Surface;
        std::string lightParameterFile;
        std::vector<std::filesystem::path> parameterFiles;
        std::string authored;
        std::string bindless;
    };

    bool LoadHlslSource(const std::filesystem::path& file, const std::filesystem::path& includeRoot,
                        HlslSource& source, ShaderLayout& layout, std::string* error);

    bool LoadLightParameterLayout(const std::filesystem::path& file, ShaderParameterLayout& layout, std::string* error);

    std::optional<ShaderTarget> ReadShaderTarget(const std::filesystem::path& file);
    std::string MeshVertexTranslationUnit(const ShaderLayout& layout, bool standalone, const std::filesystem::path& source,
                                          const std::filesystem::path& includes);
    std::string SurfaceTranslationUnit(const ShaderLayout& layout, bool standalone, const std::filesystem::path& source,
                                       const std::filesystem::path& includeDirectory);

    // The vertex modifier and pixel entries use the same packed primitive and instance fields.
    std::string MeshDataAssignments(const MeshInputLayout& inputs, std::string_view argument, std::string_view buffer);

    // Shared by descriptor accessors and single-file HLSL globals.
    std::string SurfaceParameterReadExpression(const ShaderParameter& parameter);
}
