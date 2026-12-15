#pragma once
#include <array>
#include <cstddef>
#include <string_view>

namespace MIKU
{
    // Domain selects the shader interface. A screen program also has a required output role.
    enum class ShaderDomain { Surface, ScreenPass, PostProcess };
    enum class ShaderTarget { Surface, SceneLighting, ShadingMask, PostProcess };

    constexpr ShaderDomain DomainOf(ShaderTarget target)
    {
        return target == ShaderTarget::Surface ? ShaderDomain::Surface :
            target == ShaderTarget::PostProcess ? ShaderDomain::PostProcess : ShaderDomain::ScreenPass;
    }

    constexpr const char* ShaderTargetName(ShaderTarget target)
    {
        switch (target)
        {
        case ShaderTarget::Surface: return "Surface";
        case ShaderTarget::SceneLighting: return "ScreenPass/SceneLighting";
        case ShaderTarget::ShadingMask: return "ScreenPass/ShadingMask";
        case ShaderTarget::PostProcess: return "PostProcess";
        }
        return "Unknown";
    }

    enum class ShaderID
    {
#define MIKU_BUILTIN_SHADER(id, stage, source, entry) id,
#include "Rendering/Shader/BuiltinShaders.inc"
#undef MIKU_BUILTIN_SHADER
        Count
    };
}
