#pragma once
#include "Rendering/Shader/ShaderParameters.h"
#include "Rendering/Renderer/Scene/SceneEnvironment.h"

namespace MIKU
{
    struct ScreenPassSettings
    {
        std::string shader;
        ShaderParameterValues parameters;

        bool operator==(const ScreenPassSettings& other) const
        { return shader == other.shader && parameters == other.parameters; }
    };

    // The active WorldEnvironmentComponent supplies these authored screen-pass references.
    struct WorldEnvironmentSettings : SceneEnvironment
    {
        ScreenPassSettings shadingMask;
        ScreenPassSettings sceneLighting;

        bool UsesHdr() const
        { return sceneColor != SceneColorFormat::Automatic || !shadingMask.shader.empty() || !sceneLighting.shader.empty(); }
        bool operator==(const WorldEnvironmentSettings& other) const
        {
            return worldToReference == other.worldToReference && sceneColor == other.sceneColor &&
                   separateTranslucency == other.separateTranslucency &&
                   additiveDistortion == other.additiveDistortion && clearColor == other.clearColor &&
                   shadingMask == other.shadingMask && sceneLighting == other.sceneLighting &&
                   lightingDownsample == other.lightingDownsample;
        }
    };
}
