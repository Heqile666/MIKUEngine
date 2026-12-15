#pragma once
#include "Rendering/ShaderCompiler/HlslSource.h"
#include "Rendering/Shader/ShaderLayout.h"
#include "Rendering/Shader/Shader.h"
#include <filesystem>
#include <optional>
#include <string>

namespace MIKU
{
    struct ShaderAsset
    {
        ShaderTarget target = ShaderTarget::Surface;
        std::filesystem::path source;
        std::string entry;
        ShaderLayout layout;
        std::optional<HlslSource> standalone;

        static std::optional<ShaderAsset> Load(const std::filesystem::path& file, std::string* error = nullptr);
    };
}
