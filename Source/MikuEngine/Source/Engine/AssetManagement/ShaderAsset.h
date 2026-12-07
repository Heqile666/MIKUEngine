#pragma once
#include "Engine/AssetManagement/HlslSurfaceSource.h"
#include "Rendering/Material/SphereMapMode.h"
#include "Rendering/Material/ShaderParameters.h"
#include "Rendering/Renderer/SurfaceShader.h"
#include <filesystem>
#include <optional>
#include <string>

namespace MIKU
{
    // Only version 1 assets could carry concrete texture values on a program.
    struct LegacyShaderTextures
    {
        std::filesystem::path rampTexture;
        std::filesystem::path sphereTexture;
        SphereMapMode sphereMode = SphereMapMode::None;
        bool HasTextures() const { return !rampTexture.empty() || !sphereTexture.empty(); }
    };

    struct ShaderAsset
    {
        SurfaceProgram program = SurfaceProgram::Lit;
        SurfaceShaderInputs inputs = GetSurfaceProgramType(SurfaceProgram::Lit).inputs;
        std::filesystem::path pixelShader;
        std::filesystem::path source;
        std::string entry;
        ShaderParameterLayout layout;
        LegacyShaderTextures legacy;
        std::optional<HlslSurfaceSource> standalone;

        static std::optional<ShaderAsset> Load(const std::filesystem::path& file, std::string* error = nullptr);
    };

    // Content Browser classification, without loading a compiler or logging for HLSL helpers.
    bool IsSurfaceShaderSource(const std::filesystem::path& file);
}
