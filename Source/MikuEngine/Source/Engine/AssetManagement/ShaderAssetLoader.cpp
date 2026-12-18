#include "mikupch.h"
#include "AssetManager.h"
#include "AssetLoadProgress.h"
#include "AssetKey.h"
#include "AssetFileExtensions.h"
#include "LightingSettings.h"
#include "ShaderAsset.h"
#include "ShaderAssetCompiler.h"
#include <array>
#include <cmath>
#include <string_view>

namespace MIKU
{
    namespace fs = std::filesystem;

    const std::string& LightingSettings::GetShadowShader() const
    {
        static const std::string none, contact = "/Engine/Lighting/ContactShadows/ContactShadows.hlsl",
                                      studio = "/Engine/Lighting/Studio/CharacterShadows.hlsl";
        switch (lightingModel)
        {
        case LightingModel::ContactShadows:
        case LightingModel::Silhouette: return contact;
        case LightingModel::Studio: return studio;
        default: return none;
        }
    }

    const std::string& LightingSettings::GetLightingShader() const
    {
        static const std::string none, contact = "/Engine/Lighting/ContactShadows/ContactLighting.hlsl",
                                      studio = "/Engine/Lighting/Studio/StudioLighting.hlsl",
                                      silhouette = "/Engine/Lighting/ContactShadows/SilhouetteLighting.hlsl";
        switch (lightingModel)
        {
        case LightingModel::ContactShadows: return contact;
        case LightingModel::Studio: return studio;
        case LightingModel::Silhouette: return silhouette;
        default: return none;
        }
    }

    bool AssetManager::ValidateEnvironment(const LightingSettings& settings, std::string* error) const
    {
        if (settings.lightingModel == LightingModel::Default)
        {
            return (settings.shadowParameters.empty() && settings.lightingParameters.empty()) ||
                Log::Error("Default lighting cannot have custom parameters", error);
        }
        const auto validate = [&](const std::string& key, ShaderTarget target, const ShaderParameterValues& values) {
            const auto shader = FindShader(key, target);
            if (!shader) { return Log::Error("Missing engine lighting program: " + key, error); }
            for (const auto& [name, value] : values)
            {
                const auto* field = shader->layout.Find(name);
                if (!field || field->defaultValue.type != value.type)
                { return Log::Error("Unknown or incompatible lighting parameter: " + name, error); }
                if (IsShaderResourceParameter(value.type))
                {
                    if (!ValidateShaderResource(*field, value.resourceKey, error)) { return false; }
                    continue;
                }
                for (std::size_t i = 0; i < ShaderParameterComponents(value.type); ++i)
                {
                    if (!std::isfinite(value.numbers[i]))
                    { return Log::Error("Non-finite lighting parameter: " + name, error); }
                }
            }
            return true;
        };
        return validate(settings.GetShadowShader(), ShaderTarget::ShadingMask, settings.shadowParameters) &&
               validate(settings.GetLightingShader(), ShaderTarget::SceneLighting, settings.lightingParameters);
    }

    bool AssetManager::PrepareEnvironment(const fs::path& contentRoot, LightingSettings& settings,
                                          std::vector<std::string>& addedResources, std::string* error,
                                          AssetLoadProgress* progress)
    {
        if (settings.lightingModel == LightingModel::Default) { return ValidateEnvironment(settings, error); }
        const auto& shadow = settings.GetShadowShader();
        const auto& lighting = settings.GetLightingShader();
        if (shadow.empty() || lighting.empty()) { return Log::Error("Unknown engine lighting model", error); }
        const bool hadShadow = HasShaderAsset(shadow);
        const bool hadLighting = HasShaderAsset(lighting);
        if (LoadShader(contentRoot, shadow, error, false, progress, ShaderTarget::ShadingMask) &&
            LoadShader(contentRoot, lighting, error, false, progress, ShaderTarget::SceneLighting) &&
            PrepareShaderResources(contentRoot, settings.shadowParameters, addedResources, error, progress) &&
            PrepareShaderResources(contentRoot, settings.lightingParameters, addedResources, error, progress) &&
            ValidateEnvironment(settings, error)) { return true; }
        if (!hadShadow) { ReleaseShader(shadow); }
        if (!hadLighting) { ReleaseShader(lighting); }
        return false;
    }

    bool AssetManager::RegisterShaderAsset(const fs::path& contentRoot, const std::string& key, std::string* error, bool reload,
                                    AssetLoadProgress* progress, std::optional<ShaderTarget> expected)
    {
        if (key.empty() || !IsValidShaderAssetKey(key)) { return Log::Error("Invalid shader asset key: " + key, error); }
        return LoadShader(contentRoot, key, error, reload, progress, expected);
    }

    bool AssetManager::LoadShader(const fs::path& contentRoot, const std::string& key, std::string* error, bool reload,
                                  AssetLoadProgress* progress, std::optional<ShaderTarget> expected)
    {
        const auto previous = shaderAssets.find(key);
        if (previous != shaderAssets.end())
        {
            if (expected && *expected != previous->second->target)
            { return Log::Error(key + " requires a " + ShaderTargetName(*expected) + " shader", error); }
            if (!reload) { return true; }
            expected = previous->second->target;
        }
        if (progress && !progress->Continue(error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::ReadShader, key); }
        std::error_code ec;
        // Only PrepareEnvironment can request a reserved engine key.
        constexpr std::string_view prefix = "/Engine/";
        const bool builtin = key.compare(0, prefix.size(), prefix) == 0;
        if (builtin && !renderResources) { return Log::Error("Asset loading requires render resources", error); }
        const fs::path root = fs::canonical(builtin ? renderResources->GetShaderDirectory() / "Include" : contentRoot, ec);
        if (ec) { return Log::Error("Cannot resolve shader root for " + key, error); }
        const fs::path file = ResolveAssetFile(root, fs::u8path(builtin ? key.substr(prefix.size()) : key));
        if (file.empty()) { return Log::Error("Cannot resolve shader file: " + key, error); }
        auto asset = ShaderAsset::Load(file, error);
        if (!asset) { return false; }
        if (expected && asset->target != *expected)
        {
            return Log::Error(key + " is " + ShaderTargetName(asset->target) +
                              ", expected " + ShaderTargetName(*expected), error);
        }
        if (!renderResources) { return Log::Error("Asset loading requires render resources", error); }
        auto& layout = asset->layout;
        if (!asset->hlsl.lightParameterFile.empty())
        {
            const auto& includeKey = asset->hlsl.lightParameterFile;
            const auto include = ResolveAssetFile(root, fs::u8path(includeKey));
            if (include.empty()) { return Log::Error("Cannot resolve light parameters: " + includeKey, error); }
            if (!LoadLightParameterLayout(include, layout.lightParameters, error)) { return false; }
        }
        if (previous != shaderAssets.end())
        {
            for (const auto& prior : previous->second->layout.inputs.fields)
            {
                const auto* next = layout.inputs.Find(prior.field.name);
                if (layout.Find(prior.field.name) ||
                    (next && (next->kind != prior.kind || next->field.defaultValue.type != prior.field.defaultValue.type)))
                { return Log::Error("Incompatible mesh input type on reimport: " + key + " / " + prior.field.name, error); }
            }
            // An existing override must never silently change resource dimension on reimport.
            const auto compatible = [&](const ShaderParameterLayout& prior, const ShaderParameterLayout& next, bool lights) {
                for (const auto& field : prior.parameters)
                {
                    const auto* replacement = next.Find(field.name);
                    if (!lights && layout.inputs.Find(field.name))
                    { return Log::Error("Shader parameter changed to a mesh input: " + key + " / " + field.name, error); }
                    if (lights && replacement && replacement->range && (!field.range ||
                            (*replacement->range)[0] > (*field.range)[0] || (*replacement->range)[1] < (*field.range)[1]))
                    { return Log::Error("Light field range narrowed on reimport: " + key + " / " + field.name, error); }
                    if (replacement && (field.defaultValue.type != replacement->defaultValue.type ||
                            field.unsignedInteger != replacement->unsignedInteger))
                    { return Log::Error("Incompatible shader parameter type on reimport: " + key + " / " + field.name, error); }
                }
                return true;
            };
            if (!compatible(previous->second->layout, layout, false) ||
                !compatible(previous->second->layout.lightParameters, layout.lightParameters, true)) { return false; }
        }
        for (const ShaderParameter& parameter : layout.parameters)
        {
            if (IsShaderResourceParameter(parameter.defaultValue.type))
            {
                if (!RegisterShaderResource({}, DefaultShaderResource(parameter.defaultValue.type), error)) { return false; }
                const TextureFallback fallback = parameter.fallback;
                if (fallback == TextureFallback::White || shaderResources.fallbackTextures.count(fallback)) { continue; }
                std::array<uint8, 4> rgba = {128, 128, 128, 128};
                if (fallback == TextureFallback::Normal) { rgba = {128, 128, 255, 255}; }
                if (fallback == TextureFallback::Black) { rgba = {0, 0, 0, 0}; }
                auto texture = renderResources->Color("Shader fallback", rgba.data(), 1, 1, TextureColorSpace::Linear);
                if (!texture) { return Log::Error("Cannot create shader texture fallback for " + parameter.name, error); }
                shaderResources.fallbackTextures.emplace(fallback, std::move(texture));
            }
        }
        ShaderAssetCompiler compiler(*asset, root, renderResources->GetShaderDirectory(), builtin ? contentRoot : root);
        ShaderProgramCode code;
        if (layout.vertexModifier || layout.inputs.HasVertexAttributes())
        {
            code.vertex = compiler.CompileVertex(error);
            if (code.vertex.empty()) { return false; }
        }
        const auto compile = [&](const std::string& entry, const char* label, PixelShaderCode& result) {
            if (progress && !progress->Continue(error)) { return false; }
            if (progress) { progress->Report(AssetLoadStage::PrepareShader, key + label); }
            result.entry = entry;
            result.file = compiler.CompilePixel(entry, result.usage, error);
            // A modifier may read fields that are optimized away in every pixel entry.
            if (layout.vertexModifier) { result.usage.mask.assign(layout.byteSize / sizeof(std::uint32_t), '1'); }
            return !result.file.empty();
        };
        if (!compile(asset->entry, "", code.primary)) { return false; }
        if (layout.hasGBufferEntry && !compile("GBufferPSMain", " (G-buffer)", code.gBuffer)) { return false; }
        if ((layout.hasCoverage || layout.hasDepthNormalsEntry) && !compile("DepthNormalsPSMain", " (depth / normals)", code.depthNormals)) { return false; }
        if ((layout.hasCoverage || layout.hasShadowDepthEntry) && !compile("ShadowDepthPSMain", " (shadow depth)", code.shadowDepth)) { return false; }
        if (layout.hasCustomDepthEntry && !compile("CustomDepthPSMain", " (custom depth)", code.customDepth)) { return false; }
        if (layout.hasAmbientOcclusion && !compile("AmbientOcclusionPSMain", " (ambient occlusion)", code.ambientOcclusion)) { return false; }
        if (layout.hasScreenFog && !compile("ScreenFogPSMain", " (screen fog)", code.screenFog)) { return false; }
        if (layout.hasLightWrapSetup && !compile("LightWrapSetupPSMain", " (light wrap setup)", code.lightWrapSetup)) { return false; }
        if (layout.hasLightWrapComposite && !compile("LightWrapCompositePSMain", " (light wrap composite)", code.lightWrapComposite)) { return false; }
        if (layout.hasLocalExposureEntry && !compile("LocalExposurePSMain", " (local exposure)", code.localExposure)) { return false; }
        if (layout.hasColorGradingEntry && !compile("ColorGradingPSMain", " (color grading)", code.colorGrading)) { return false; }
        if (asset->target == ShaderTarget::PostProcess && layout.RequiresReplacingTonemapper())
        {
            for (const auto& [name, material] : materials)
            {
                if (material.shader == key && material.stage != PostProcessStage::ReplacingTonemapper)
                { return Log::Error("Shader now requires ReplacingTonemapper but is used by " + name, error); }
            }
        }
        if (layout.staticColorGrading && code.colorGrading.usage.WordCount())
        { return Log::Error("A static color grading LUT cannot depend on shader parameters: " + key, error); }
        if (progress && !progress->Continue(error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::CreatePipeline, key); }
        auto pending = renderResources->CreateShader(asset->target, std::move(layout), std::move(code), error);
        if (!pending) { return false; }
        shaderAssets.insert_or_assign(key, std::move(pending));
        MarkChanged(key);
        if (progress) { progress->ShaderLoaded(); }
        return true;
    }

    bool AssetManager::RegisterModelShaderResources(const SceneAsset& source, MeshAssetInfo& info, std::string* error,
                                             std::vector<std::string>* addedShaders, std::vector<std::string>* addedResources,
                                             AssetLoadProgress* progress)
    {
        if (!RegisterShaderTexture({}, ShaderDefaultWhiteTexture, error)) { return false; }
        std::vector<std::string> added;
        for (const MeshSlot& slot : info.slots)
        {
            const auto& key = slot.material.shader;
            if (key.empty() || HasShaderAsset(key, ShaderTarget::Surface)) { continue; }
            if (source.contentRoot.empty() || !RegisterShaderAsset(source.contentRoot, key, error, false, progress))
            {
                for (const std::string& pending : added) { shaderAssets.erase(pending); }
                if (source.contentRoot.empty()) { return Log::Error("Missing Content root for default shader " + key, error); }
                return false;
            }
            added.push_back(key);
        }
        std::vector<std::string> resources;
        for (auto& slot : info.slots)
        {
            if (!PrepareShaderResources(source.contentRoot, slot.material.parameters, resources, error, progress) ||
                !ValidateShaderValues(slot.material.shader, slot.material.parameters, error))
            {
                for (const auto& key : added) { shaderAssets.erase(key); }
                for (const auto& key : resources) { ReleaseResource(key); }
                return false;
            }
        }
        if (addedShaders) { addedShaders->insert(addedShaders->end(), added.begin(), added.end()); }
        if (addedResources) { addedResources->insert(addedResources->end(), resources.begin(), resources.end()); }
        return true;
    }
}
