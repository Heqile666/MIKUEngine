#pragma once
#include "Components.h"
#include "Rendering/Shader/Shader.h"

namespace MIKU
{
    // Include hidden entities and inactive passes. They can be shown again without reimporting.
    // The visitor can canonicalize keys on load. Return false to stop at the first error or match.
    template<class Registry, class Visitor>
    bool VisitEntityShaders(Registry& registry, SceneEntity entity, Visitor visit)
    {
        if (auto* mesh = registry.GetMesh(entity))
        {
            for (auto& [name, slot] : mesh->slotOverrides)
            { if (!visit(ShaderTarget::Surface, slot.shaderAsset, slot.shaderParameters)) { return false; } }
        }
        return true;
    }
}
