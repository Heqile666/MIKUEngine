#include "mikupch.h"
#include "SceneAssets.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Engine/AssetManagement/ShaderAssetCompiler.h"

namespace MIKU
{
    namespace fs = std::filesystem;

    bool SceneAssets::RegisterShaderAsset(const fs::path& contentRoot, const std::string& key, std::string* error, bool reload,
                                    AssetLoadProgress* progress, std::optional<ShaderTarget> expected)
    {
        if (key.empty() || !IsValidShaderAssetKey(key)) { return Log::Error("Invalid shader asset key: " + key, error); }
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
        const fs::path root = fs::canonical(contentRoot, ec);
        if (ec) { return Log::Error("Cannot resolve shader content root", error); }
        const fs::path file = ResolveAssetFile(root, fs::u8path(key));
        if (file.empty()) { return Log::Error("Expected a shader file inside Content: " + key, error); }
        auto asset = ShaderAsset::Load(file, error);
        if (!asset) { return false; }
        if (asset->standalone && !AssetFileExtensions::IsShaderAssetFile(file))
        { return Log::Error("Choose the owning .shader descriptor: " + key, error); }
        if (expected && asset->target != *expected)
        {
            return Log::Error(key + " is " + ShaderTargetName(asset->target) +
                              ", expected " + ShaderTargetName(*expected), error);
        }
        if (!renderResources) { return Log::Error("This world has no render resources", error); }
        auto& layout = asset->layout;
        if (asset->standalone && !asset->standalone->lightParameterFile.empty())
        {
            const auto& includeKey = asset->standalone->lightParameterFile;
            const auto include = ResolveAssetFile(root, fs::u8path(includeKey));
            if (include.empty()) { return Log::Error("Cannot resolve light parameters inside Content: " + includeKey, error); }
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
                if (fallback == TextureFallback::White || fallback == TextureFallback::BaseColor ||
                    fallbackTextures.count(fallback)) { continue; }
                std::array<uint8, 4> rgba = {128, 128, 128, 128};
                if (fallback == TextureFallback::Normal) { rgba = {128, 128, 255, 255}; }
                if (fallback == TextureFallback::Black) { rgba = {0, 0, 0, 0}; }
                auto texture = renderResources->Color("Shader fallback", rgba.data(), 1, 1, TextureColorSpace::Linear);
                if (!texture) { return Log::Error("Cannot create shader texture fallback for " + parameter.name, error); }
                fallbackTextures.emplace(fallback, std::move(texture));
            }
        }
        ShaderAssetCompiler compiler(*asset, file, root, renderResources->GetShaderDirectory());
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
        if (asset->standalone)
        {
            if ((layout.hasCoverage || layout.hasDepthNormalsEntry) && !compile("DepthNormalsPSMain", " (depth / normals)", code.depthNormals)) { return false; }
            if ((layout.hasCoverage || layout.hasShadowDepthEntry) && !compile("ShadowDepthPSMain", " (shadow depth)", code.shadowDepth)) { return false; }
            if (layout.hasCustomDepthEntry && !compile("CustomDepthPSMain", " (custom depth)", code.customDepth)) { return false; }
            if (layout.hasScreenFog && !compile("ScreenFogPSMain", " (screen fog)", code.screenFog)) { return false; }
            if (layout.hasLightWrapSetup && !compile("LightWrapSetupPSMain", " (light wrap setup)", code.lightWrapSetup)) { return false; }
            if (layout.hasLightWrapComposite && !compile("LightWrapCompositePSMain", " (light wrap composite)", code.lightWrapComposite)) { return false; }
            if (layout.hasLocalExposureEntry && !compile("LocalExposurePSMain", " (local exposure)", code.localExposure)) { return false; }
            if (layout.hasColorGradingEntry && !compile("ColorGradingPSMain", " (color grading)", code.colorGrading)) { return false; }
            if (layout.staticColorGrading && code.colorGrading.usage.WordCount())
            { return Log::Error("A static color grading LUT cannot depend on shader parameters: " + key, error); }
        }
        if (progress && !progress->Continue(error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::CreatePipeline, key); }
        auto pending = renderResources->CreateShader(asset->target, std::move(layout), std::move(code), error);
        if (!pending) { return false; }
        shaderAssets.insert_or_assign(key, std::move(pending));
        MarkChanged(key);
        if (progress) { progress->ShaderLoaded(); }
        return true;
    }

    const ShaderLayout* SceneAssets::GetShaderLayout(const std::string& key) const
    {
        const std::map<std::string, ShaderRef>::const_iterator found = shaderAssets.find(key);
        return found != shaderAssets.end() ? &found->second->layout : nullptr;
    }

    std::vector<std::string> SceneAssets::GetShaderAssetKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(shaderAssets.size());
        for (const std::map<std::string, ShaderRef>::value_type& entry : shaderAssets) { keys.push_back(entry.first); }
        return keys;
    }

    bool SceneAssets::RegisterModelShaderResources(const SceneAsset& source, MeshAssetInfo& info, std::string* error,
                                             std::vector<std::string>* addedShaders, std::vector<std::string>* addedResources,
                                             AssetLoadProgress* progress)
    {
        std::vector<std::string> added;
        for (const MeshSlot& slot : info.slots)
        {
            const auto& key = slot.defaultShader;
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
            if (!PrepareShaderResources(source.contentRoot, slot.shaderParameters, resources, error, progress) ||
                !ValidateShaderValues(slot.defaultShader, slot.shaderParameters, error))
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
