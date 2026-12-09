#include "mikupch.h"
#include "World.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Engine/AssetManagement/SurfaceShaderCompiler.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/RenderSystem.h"
#include "Rendering/Renderer/SceneGpuResources.h"
#include "Rendering/Renderer/ShaderCollection.h"

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        fs::path ResolveShaderFile(const fs::path& root, const fs::path& relative, std::string* error)
        {
            std::error_code ec;
            const fs::path file = fs::canonical(AssetFileExtensions::ResolveForRead(root / relative), ec);
            const std::string key = file.lexically_relative(root).generic_u8string();
            if (ec || key.empty() || !IsValidMeshAssetKey(key) || !fs::is_regular_file(file, ec))
            { Log::Error("Expected a shader file inside Content: " + relative.u8string(), error); return {}; }
            return file;
        }

        bool UploadLegacyTexture(const fs::path& root, const fs::path& relative, SceneGpuResources& resources,
                                 RenderGraphPersistentTexture*& texture, std::string* error)
        {
            if (relative.empty()) { return true; }
            const fs::path file = ResolveShaderFile(root, relative, error);
            if (file.empty()) { return false; }
            const DecodedImage image(file);
            if (!image.Data()) { return Log::Error(image.GetError(), error); }
            texture = resources.UploadColorTexture(relative.u8string().c_str(), image.Data(), image.GetWidth(), image.GetHeight());
            return texture || Log::Error("Cannot upload legacy shader texture: " + file.u8string(), error);
        }
    }

    bool World::RegisterShaderAsset(const fs::path& contentRoot, const std::string& key, std::string* error, bool reload,
                                    AssetLoadProgress* progress)
    {
        if (key.empty() || !IsValidShaderAssetKey(key)) { return Log::Error("Invalid shader asset key: " + key, error); }
        if (!reload && HasShaderAsset(key)) { return true; }
        if (progress && !progress->Continue(error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::ReadShader, key); }
        std::error_code ec;
        const fs::path root = fs::canonical(contentRoot, ec);
        if (ec) { return Log::Error("Cannot resolve shader content root", error); }
        const fs::path file = ResolveShaderFile(root, fs::u8path(key), error);
        if (file.empty()) { return false; }
        if (AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::ShaderSource) &&
            !AssetFileExtensions::IsShaderAssetFile(file))
        { return Log::Error("Choose a standalone surface shader with a PSMain entry, or its owning .shader descriptor: " + key, error); }
        const std::optional<ShaderAsset> asset = ShaderAsset::Load(file, error);
        if (!asset) { return false; }
        MikuEngine* engine = MikuEngine::GetInstance();
        RenderSystem* renderer = engine ? engine->GetSubsystem<RenderSystem>() : nullptr;
        if (!renderer || !renderer->GetShaderLibrary()) { return Log::Error("Renderer is not initialized", error); }
        ShaderCollection& shaders = *renderer->GetShaderLibrary();
        ShaderResource resource;
        resource.inputs = asset->inputs;
        resource.layout = asset->layout;
        for (const ShaderParameter& parameter : resource.layout.parameters)
        {
            if (IsShaderResourceParameter(parameter.defaultValue.type))
            {
                if (!RegisterShaderResource({}, DefaultShaderResource(parameter.defaultValue.type), error)) { return false; }
            }
        }
        if (asset->legacy.HasTextures())
        {
            resource.legacyResources = renderer->CreateSceneGpuResources();
            if (!resource.legacyResources) { return Log::Error("Renderer is not initialized", error); }
            if (!UploadLegacyTexture(root, asset->legacy.rampTexture, *resource.legacyResources, resource.legacyRamp, error) ||
                !UploadLegacyTexture(root, asset->legacy.sphereTexture, *resource.legacyResources, resource.legacySphere, error))
            { return false; }
            resource.legacySphereMode = asset->legacy.sphereMode;
        }
        if (asset->program == SurfaceProgram::Custom)
        {
            if (progress) { progress->Report(AssetLoadStage::PrepareShader, key); }
            const fs::path pixelShader = asset->source.empty() ? ResolveShaderFile(root, asset->pixelShader, error) :
                CompileSurfaceShader(*asset, file, root, shaders.GetDirectory(), error);
            if (pixelShader.empty()) { return false; }
            // Source artifacts are keyed by compiled inputs; a changed source naturally selects a new handle.
            const char* entry = asset->source.empty() ? "PSMain" : asset->entry.c_str();
            if (progress && !progress->Continue(error)) { return false; }
            if (progress) { progress->Report(AssetLoadStage::CreatePipeline, key); }
            resource.customProgram = shaders.LoadPixelShader(pixelShader, reload && asset->source.empty(), error, entry);
            if (!resource.customProgram) { return false; }
            resource.program = resource.customProgram->GetHandle();
            if (asset->standalone && asset->standalone->hasDepthNormalsEntry)
            {
                ShaderAsset normals = *asset;
                normals.entry = "DepthNormalsPSMain";
                if (progress) { progress->Report(AssetLoadStage::PrepareShader, key + " (depth / normals)"); }
                const fs::path normalShader = CompileSurfaceShader(normals, file, root, shaders.GetDirectory(), error);
                if (normalShader.empty()) { return false; }
                if (progress) { progress->Report(AssetLoadStage::CreatePipeline, key + " (depth / normals)"); }
                resource.customDepthNormals = shaders.LoadPixelShader(normalShader, false, error, normals.entry.c_str());
                if (!resource.customDepthNormals) { return false; }
                resource.depthNormalsProgram = resource.customDepthNormals->GetHandle();
            }
        }
        else
        {
            resource.program = shaders.GetOrLoadShader(GetSurfaceProgramType(asset->program).shader);
        }
        if (!resource.program) { return Log::Error("Cannot load surface program for " + key, error); }
        shaderAssets.insert_or_assign(key, std::move(resource));
        if (progress) { progress->ShaderLoaded(); }
        if (reload) { UpdateScene(); }
        return true;
    }

    const ShaderParameterLayout* World::GetShaderParameterLayout(const std::string& key) const
    {
        const std::map<std::string, ShaderResource>::const_iterator found = shaderAssets.find(key);
        return found != shaderAssets.end() ? &found->second.layout : nullptr;
    }

    std::vector<std::string> World::GetShaderAssetKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(shaderAssets.size());
        for (const std::map<std::string, ShaderResource>::value_type& entry : shaderAssets) { keys.push_back(entry.first); }
        return keys;
    }

    bool World::RegisterModelShaderResources(const SceneAsset& source, const MeshAssetInfo& info, std::string* error,
                                             std::vector<std::string>* addedShaders, std::vector<std::string>* addedTextures,
                                             AssetLoadProgress* progress)
    {
        std::vector<std::string> added;
        for (const std::string& key : info.defaultShaders)
        {
            if (key.empty() || HasShaderAsset(key)) { continue; }
            if (source.contentRoot.empty() || !RegisterShaderAsset(source.contentRoot, key, error, false, progress))
            {
                for (const std::string& pending : added) { shaderAssets.erase(pending); }
                if (source.contentRoot.empty()) { return Log::Error("Missing Content root for default shader " + key, error); }
                return false;
            }
            added.push_back(key);
        }
        std::vector<std::string> textures;
        for (const ShaderParameterValues& slot : info.slotParameters)
        {
            for (const ShaderParameterValues::value_type& entry : slot)
            {
                const ShaderParameterValue& value = entry.second;
                if (!IsShaderResourceParameter(value.type) || value.texture == ShaderDefaultWhiteTexture ||
                    HasShaderResource(value.texture)) { continue; }
                if (progress) { progress->Report(AssetLoadStage::UploadResource, value.texture); }
                if ((progress && !progress->Continue(error)) || !RegisterShaderResource(source.contentRoot, value.texture, error))
                {
                    for (const std::string& key : added) { shaderAssets.erase(key); }
                    for (const std::string& key : textures) { shaderResources.erase(key); }
                    return false;
                }
                textures.push_back(value.texture);
                if (progress) { progress->ResourceLoaded(); }
            }
        }
        if (addedShaders) { addedShaders->insert(addedShaders->end(), added.begin(), added.end()); }
        if (addedTextures) { addedTextures->insert(addedTextures->end(), textures.begin(), textures.end()); }
        return true;
    }

    void World::DiscardUnusedModelShaderResources(const MeshAssetInfo& info)
    {
        for (const std::string& shader : info.defaultShaders)
        {
            if (!shader.empty()) { DiscardUnusedShaderAsset(shader); }
        }
        for (const ShaderParameterValues& slot : info.slotParameters)
        {
            for (const ShaderParameterValues::value_type& entry : slot)
            {
                if (IsShaderResourceParameter(entry.second.type)) { DiscardUnusedShaderTexture(entry.second.texture); }
            }
        }
    }

    void World::DiscardUnusedShaderAsset(const std::string& key)
    {
        if (!HasShaderAsset(key)) { return; }
        if (entities.GetRenderSettings().postProcessShader == key) { return; }
        if (entities.GetRenderSettings().shadingMaskShader == key) { return; }
        if (entities.GetRenderSettings().lightingShader == key) { return; }
        for (const MeshAssetMap::value_type& entry : assets)
        {
            const std::vector<std::string>& defaults = entry.second.info.defaultShaders;
            if (std::find(defaults.begin(), defaults.end(), key) != defaults.end()) { return; }
        }
        for (SceneEntity entity : entities.GetEntities())
        {
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (!mesh) { continue; }
            if (mesh->shaderAsset == key) { return; }
            for (const std::pair<const std::string, MeshMaterialOverride>& slot : mesh->materialOverrides)
            {
                if (slot.second.shaderAsset == key) { return; }
            }
        }
        UpdateScene();
        shaderAssets.erase(key);
    }
}
