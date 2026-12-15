#pragma once
#include "Engine/Scene/EntityRegistry.h"
#include "Rendering/Shader/Shader.h"

namespace MIKU
{
    // Include hidden actors and inactive passes. They can be shown again without reimporting.
    // The visitor can canonicalize keys on load. Return false to stop at the first error or match.
    template<class Registry, class Visitor>
    bool VisitActorShaders(Registry& registry, SceneEntity entity, Visitor visit)
    {
        if (auto* environment = registry.template TryGet<WorldEnvironmentComponent>(entity))
        {
            auto& mask = environment->settings.shadingMask;
            auto& lighting = environment->settings.sceneLighting;
            if (!visit(ShaderTarget::ShadingMask, mask.shader, mask.parameters) ||
                !visit(ShaderTarget::SceneLighting, lighting.shader, lighting.parameters)) { return false; }
        }
        if (auto* volume = registry.template TryGet<PostProcessVolumeComponent>(entity))
        {
            auto& settings = volume->settings;
            if (!visit(ShaderTarget::PostProcess, settings.postProcessShader, settings.postProcessParameters)) { return false; }
        }
        if (auto* mesh = registry.GetMesh(entity))
        {
            for (auto& [name, slot] : mesh->slotOverrides)
            { if (!visit(ShaderTarget::Surface, slot.shaderAsset, slot.shaderParameters)) { return false; } }
        }
        return true;
    }
}
