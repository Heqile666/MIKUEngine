#include "mikupch.h"
#include "MaterialBindings.h"
#include "Engine/AssetManagement/AssetManager.h"
#include "Engine/Components/Components.h"

namespace MIKU::MaterialBindings
{
    bool SurfaceBindingsChanged(const AssetManager& assets, const MeshAsset& asset, const MeshComponent& mesh)
    {
        if (!assets.HasChanges()) { return false; }
        if (assets.HasChanged(mesh.asset)) { return true; }
        for (size_t i = 0; i < asset.sections.size(); ++i)
        {
            const auto* slot = mesh.FindSectionOverride(asset, i);
            if (!mesh.IsVisibleSection(asset, i, slot)) { continue; }
            if (slot && ((slot->baseColorTexture && assets.HasChanged(*slot->baseColorTexture)) ||
                BindingsChanged(assets, {}, slot->shaderParameters))) { return true; }
            const auto& defaults = asset.info.slots[asset.info.sectionSlots[i]];
            if (BindingsChanged(assets, ResolveSurfaceShader(defaults, slot), defaults.shaderParameters)) { return true; }
        }
        return false;
    }

    SurfaceRef BindSurface(const AssetManager& assets, const MeshAsset& asset, size_t section, const MeshSlotOverrides* slot)
    {
        auto* resources = assets.GetRenderResources();
        if (!resources) { return {}; }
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
                if (const auto* color = assets.FindModelTexture(*slot->baseColorTexture)) { result.baseColor = color->resource; }
            }
        }
        const auto& name = ResolveSurfaceShader(defaults, slot);
        if (const auto shader = assets.FindShader(name, ShaderTarget::Surface))
        {
            result.parameters.BindParameters(shader, assets.GetShaderResources(), defaults.shaderParameters,
                                             slot ? &slot->shaderParameters : nullptr, result.baseColor);
        }
        result.renderState = ResolveSurfaceState(defaults.renderState,
            result.parameters.shader ? &result.parameters.shader->layout : nullptr);
        return resources->CacheSurface(textures.id, std::move(result));
    }
}
