#pragma once
#include <filesystem>
#include <string>

struct IDxcBlob;
struct IDxcContainerReflection;

namespace MIKU
{
    struct ShaderParameterLayout;

    bool ValidateSurfaceShaderReflection(IDxcContainerReflection& container, IDxcBlob& dxil,
        const ShaderParameterLayout& layout, const std::filesystem::path& source, std::string* error);
}
