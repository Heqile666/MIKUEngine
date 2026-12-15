#include "mikupch.h"
#include "SceneAssets.h"
#include "Engine/Scene/Components.h"

namespace MIKU
{
    bool SceneAssets::SurfaceBindingsChanged(const MeshAsset& asset, const MeshComponent& mesh) const
    {
        if (changed.empty()) { return false; }
        if (changed.count(mesh.asset)) { return true; }
        for (size_t i = 0; i < asset.sections.size(); ++i)
        {
            const auto* slot = asset.FindOverride(mesh, i);
            if (!asset.IsVisibleSection(mesh, i, slot)) { continue; }
            if (slot && ((slot->baseColorTexture && changed.count(*slot->baseColorTexture)) ||
                BindingsChanged({}, slot->shaderParameters))) { return true; }
            const auto& defaults = asset.info.slots[asset.info.sectionSlots[i]];
            if (BindingsChanged(ResolveSurfaceShader(defaults, slot), defaults.shaderParameters)) { return true; }
        }
        return false;
    }

    SurfaceRef SceneAssets::BindSurface(const MeshAsset& asset, size_t section, const MeshSlotOverrides* slot) const
    {
        const auto index = asset.info.sectionSlots[section];
        const auto& defaults = asset.info.slots[index];
        const auto& textures = asset.slotTextures[index];
        SurfaceBinding result;
        result.baseColor = textures.baseColor;
        result.baseColorFactor = defaults.baseColorFactor;
        if (slot)
        {
            result.baseColorFactor *= slot->tint;
            if (slot->baseColorTexture)
            {
                if (const auto* color = FindModelTexture(*slot->baseColorTexture)) { result.baseColor = color->resource; }
            }
        }
        const auto& name = ResolveSurfaceShader(defaults, slot);
        const auto shader = shaderAssets.find(name);
        if (shader != shaderAssets.end() && shader->second->target == ShaderTarget::Surface)
        {
            BindShaderParameters(result.parameters, shader->second, defaults.shaderParameters,
                slot ? &slot->shaderParameters : nullptr, result.baseColor);
        }
        result.renderState = ResolveSurfaceState(defaults.renderState,
            result.parameters.shader ? &result.parameters.shader->layout : nullptr);
        return renderResources ? renderResources->CacheSurface(textures.id, std::move(result)) : SurfaceRef{};
    }
}
