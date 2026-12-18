#pragma once
#include "Engine/Materials/Material.h"

namespace MIKU
{
    struct MeshSlot
    {
        std::string name;
        Material material;
        bool outlineOnly = false;
    };

    struct MeshSlotOverrides
    {
        std::string materialAsset;
        std::string shaderAsset;
        glm::vec4 tint{1.f};
        bool visible = true;
        ShaderParameterValues shaderParameters;
        bool operator==(const MeshSlotOverrides& other) const
        {
            return materialAsset == other.materialAsset && shaderAsset == other.shaderAsset && tint == other.tint && visible == other.visible &&
                   shaderParameters == other.shaderParameters;
        }
        bool HasMaterialOverrides() const
        { return !materialAsset.empty() || !shaderAsset.empty() || tint != glm::vec4(1.f) || !shaderParameters.empty(); }
        bool IsDefault() const { return visible && !HasMaterialOverrides(); }
    };

    inline const std::string& ResolveSurfaceShader(const Material& defaults, const MeshSlotOverrides* slot)
    {
        return slot && !slot->shaderAsset.empty() ? slot->shaderAsset : defaults.shader;
    }
}
