#include "mikupch.h"
#include "SceneAssets.h"
#include "Engine/Scene/PostProcessSettings.h"
#include "Engine/Scene/WorldEnvironmentSettings.h"
#include "Rendering/Renderer/Scene/Scene.h"

namespace MIKU
{
    bool SceneAssets::BindingsChanged(const std::string& shader, const ShaderParameterValues& values) const
    {
        if (changed.empty()) { return false; }
        if (!shader.empty() && changed.count(shader)) { return true; }
        for (const auto& item : values)
        {
            const auto& value = item.second;
            if (IsShaderResourceParameter(value.type) && changed.count(value.resourceKey)) { return true; }
        }
        return false;
    }

    void SceneAssets::BindShaderParameters(ShaderBindings& bindings, const ShaderRef& shader,
        const ShaderParameterValues& defaults, const ShaderParameterValues* overrides, const TextureRef& baseColor) const
    {
        bindings.Initialize(shader);
        for (const ShaderParameter& parameter : shader->layout.parameters)
        {
            if (!parameter.usedByEntry) { continue; }
            const ShaderParameterValue& value = ResolveShaderParameterValue(parameter, defaults, overrides);
            if (parameter.defaultValue.type == ShaderParameterType::ByteAddressBuffer)
            {
                auto found = shaderBuffers.find(value.resourceKey);
                if (found == shaderBuffers.end()) { found = shaderBuffers.find(DefaultShaderResource(parameter.defaultValue.type)); }
                if (found == shaderBuffers.end()) { MIKU_CORE_ERROR("Missing default shader buffer"); continue; }
                bindings.Set(parameter, found->second);
            }
            else if (IsShaderTextureParameter(parameter.defaultValue.type))
            {
                // Explicit overrides, including a cleared (white) texture, take precedence.
                if (&value == &parameter.defaultValue && parameter.fallback != TextureFallback::White)
                {
                    const TextureRef& fallback = parameter.fallback == TextureFallback::BaseColor
                        ? baseColor : fallbackTextures.at(parameter.fallback);
                    if (fallback)
                    {
                        bindings.Set(parameter, fallback);
                        continue;
                    }
                }
                TextureMap::const_iterator texture = shaderTextures.find(value.resourceKey);
                if (texture == shaderTextures.end() || texture->second.resource->type != parameter.defaultValue.type)
                { texture = shaderTextures.find(DefaultShaderResource(parameter.defaultValue.type)); }
                // Registration creates the white view before publishing any layout that samples a texture.
                if (texture == shaderTextures.end()) { MIKU_CORE_ERROR("Missing default shader texture"); continue; }
                const auto& resource = parameter.srgb && texture->second.srgb ? texture->second.srgb : texture->second.resource;
                bindings.Set(parameter, resource);
            }
            else
            {
                bindings.Set(parameter, value);
            }
        }
    }

    ShaderBindings SceneAssets::BindScreenPass(ShaderTarget target, const std::string& key,
                                              const ShaderParameterValues& values) const
    {
        ShaderBindings result;
        const auto it = shaderAssets.find(key);
        if (it != shaderAssets.end() && it->second->target == target)
        { BindShaderParameters(result, it->second, values); }
        return result;
    }

    SceneEnvironmentProxy SceneAssets::ResolveEnvironment(const WorldEnvironmentSettings& settings) const
    {
        const auto& mask = settings.shadingMask;
        const auto& lighting = settings.sceneLighting;
        return {settings, BindScreenPass(ShaderTarget::ShadingMask, mask.shader, mask.parameters),
                          BindScreenPass(ShaderTarget::SceneLighting, lighting.shader, lighting.parameters)};
    }

    ShaderBindings SceneAssets::BindPostProcess(const PostProcessSettings& settings) const
    {
        return BindScreenPass(ShaderTarget::PostProcess, settings.postProcessShader, settings.postProcessParameters);
    }
}
