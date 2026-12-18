#pragma once
#include "Rendering/Shader/ShaderParameters.h"

namespace MIKU
{
    enum class LightingModel { Default, ContactShadows, Studio, Silhouette };

    // A model selects a fixed pair of engine programs. Only parameter values belong to the scene.
    struct LightingSettings
    {
        LightingModel lightingModel = LightingModel::Default;
        ShaderParameterValues shadowParameters;
        ShaderParameterValues lightingParameters;

        const std::string& GetShadowShader() const;
        const std::string& GetLightingShader() const;
    };
}
