#pragma once
#include <glm/glm.hpp>
#include <cstdint>

namespace MIKU
{
    enum class SceneColorFormat { Automatic, R11G11B10Float, RGBA16Float };

    struct SceneEnvironment
    {
        glm::dmat4 worldToReference{1.0};
        SceneColorFormat sceneColor = SceneColorFormat::Automatic;
        glm::vec3 clearColor{0.08f, 0.10f, 0.13f};
        std::uint32_t lightingDownsample = 2;
        bool separateTranslucency = false;
        bool additiveDistortion = false;
        // Keep the scene and DOF intermediates in half float until the separate layer resolves.
        bool HighPrecisionColor() const { return separateTranslucency || sceneColor != SceneColorFormat::R11G11B10Float; }
    };
}
