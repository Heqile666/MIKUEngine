#include "mikupch.h"
#include "MaterialBindings.h"
#include "Engine/AssetManagement/AssetManager.h"
#include "Engine/Components/PostProcessSettings.h"
#include "Engine/Components/WorldEnvironmentSettings.h"
#include "Rendering/Renderer/Scene/Scene.h"

namespace MIKU::MaterialBindings
{
    bool BindingsChanged(const AssetManager& assets, const std::string& shader, const ShaderParameterValues& values)
    {
        if (!assets.HasChanges()) { return false; }
        if (!shader.empty() && assets.HasChanged(shader)) { return true; }
        for (const auto& item : values)
        {
            const auto& value = item.second;
            if (IsShaderResourceParameter(value.type) && assets.HasChanged(value.resourceKey)) { return true; }
        }
        return false;
    }

    static ShaderBindings BindScreenPass(const AssetManager& assets, ShaderTarget target, const std::string& key,
                                          const ShaderParameterValues& values)
    {
        ShaderBindings result;
        if (const auto shader = assets.FindShader(key, target))
        { result.BindParameters(shader, assets.GetShaderResources(), values); }
        return result;
    }

    SceneEnvironmentProxy ResolveEnvironment(const AssetManager& assets, const WorldEnvironmentSettings& settings)
    {
        const auto& mask = settings.shadingMask;
        const auto& lighting = settings.sceneLighting;
        return {settings, BindScreenPass(assets, ShaderTarget::ShadingMask, mask.shader, mask.parameters),
                          BindScreenPass(assets, ShaderTarget::SceneLighting, lighting.shader, lighting.parameters)};
    }

    ShaderBindings BindPostProcess(const AssetManager& assets, const PostProcessSettings& settings)
    {
        return BindScreenPass(assets, ShaderTarget::PostProcess, settings.postProcessShader, settings.postProcessParameters);
    }
}
