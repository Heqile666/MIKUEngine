#pragma once
#include "Rendering/Shader/ShaderParameters.h"
#include "Rendering/Shader/SurfaceState.h"
#include <filesystem>
#include <glm/glm.hpp>
#include <memory>
#include <optional>

namespace MIKU
{
    struct MeshSlot
    {
        std::string name;
        std::filesystem::path baseColor;
        bool outlineOnly = false;
        glm::vec4 baseColorFactor{1.0f};
        std::shared_ptr<const std::vector<std::uint8_t>> embeddedBaseColor;
        // Imported slot default, normalized to the owning project's Content.
        std::string defaultShader;
        ShaderParameterValues shaderParameters;
        SurfaceRenderState renderState;
    };

    struct MeshSlotOverrides
    {
        std::string shaderAsset;
        glm::vec4 tint{1.f};
        bool visible = true;
        ShaderParameterValues shaderParameters;
        // No override inherits glTF. An explicitly empty key selects the white fallback.
        std::optional<std::string> baseColorTexture;
        bool operator==(const MeshSlotOverrides& other) const
        {
            return shaderAsset == other.shaderAsset && tint == other.tint && visible == other.visible &&
                   shaderParameters == other.shaderParameters && baseColorTexture == other.baseColorTexture;
        }
        bool IsDefault() const
        { return shaderAsset.empty() && tint == glm::vec4(1.f) && visible && shaderParameters.empty() && !baseColorTexture; }
    };

    inline const std::string& ResolveSurfaceShader(const MeshSlot& defaults, const MeshSlotOverrides* slot)
    {
        return slot && !slot->shaderAsset.empty() ? slot->shaderAsset : defaults.defaultShader;
    }
}
