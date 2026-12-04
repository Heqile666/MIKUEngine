#pragma once
#include <array>
#include <cstddef>
#include <string_view>

namespace MIKU
{
    enum class ShaderID
    {
#define MIKU_BUILTIN_SHADER(id, stage, source, entry) id,
#include "BuiltinShaders.inc"
#undef MIKU_BUILTIN_SHADER
        Count
    };
    enum class SurfaceProgram { Lit, Toon, Unlit, Custom };

    // Every mesh draw provides base color. These optional bindings are supplied by the mesh slot.
    struct SurfaceShaderInputs
    {
        bool ramp = false;
        bool sphere = false;
    };

    struct SurfaceProgramType
    {
        SurfaceProgram program;
        std::string_view key;
        const char* displayName;
        ShaderID shader;
        SurfaceShaderInputs inputs;
    };

    inline constexpr std::array<SurfaceProgramType, 4> SurfaceProgramTypes{{
        {SurfaceProgram::Lit,    "lit",   "Lit",    ShaderID::ScenePS, {false, true}},
        {SurfaceProgram::Toon,   "toon",  "Toon",   ShaderID::ToonPS,  {true, true}},
        {SurfaceProgram::Unlit,  "unlit", "Unlit",  ShaderID::UnlitPS, {}},
        {SurfaceProgram::Custom, {},      "Custom", ShaderID::Count,   {}}
    }};

    constexpr const SurfaceProgramType& GetSurfaceProgramType(SurfaceProgram program)
    {
        return SurfaceProgramTypes[static_cast<std::size_t>(program)];
    }
}
