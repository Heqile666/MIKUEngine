#pragma once
#include <filesystem>
#include <string>

struct IDxcBlob;
struct IDxcContainerReflection;

namespace MIKU
{
    struct ShaderParameterLayout;
    struct ShaderParameterUsage;

    bool ValidateSurfaceShaderReflection(IDxcContainerReflection& container, IDxcBlob& dxil, const std::string& entry,
        const ShaderParameterLayout& layout, ShaderParameterUsage& usage, const std::filesystem::path& source, std::string* error);
}
