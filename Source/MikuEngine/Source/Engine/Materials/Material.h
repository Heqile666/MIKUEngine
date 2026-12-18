#pragma once
#include "Rendering/Shader/ShaderParameters.h"
#include "Rendering/SurfaceState.h"
#include "Rendering/Renderer/View/ViewPostProcess.h"
#include <filesystem>
#include <glm/glm.hpp>
#include <optional>
#include <string>

namespace MIKU
{
    enum class MaterialDomain { Surface, PostProcess };
    const char* PostProcessStageName(PostProcessStage stage);

    // A named .mat or a model's embedded material. Asset and shader keys are relative to Content.
    struct Material
    {
        std::string asset;
        std::string shader;
        ShaderParameterValues parameters;
        glm::vec4 baseColorFactor{1.f};
        SurfaceRenderState renderState;
        MaterialDomain domain = MaterialDomain::Surface;
        PostProcessStage stage = PostProcessStage::AfterTonemapping;

        // Even identically named inputs belong to the program the material was authored for.
        const ShaderParameterValues& ParametersFor(const std::string& effectiveShader) const
        {
            static const ShaderParameterValues empty;
            return shader == effectiveShader ? parameters : empty;
        }

        static std::optional<Material> Load(const std::filesystem::path& contentRoot, const std::string& key,
                                            std::string* error = nullptr);
    };
}
