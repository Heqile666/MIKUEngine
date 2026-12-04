#include "mikupch.h"
#include "World.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/RenderSystem.h"
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"
#include "Rendering/Renderer/SceneGpuResources.h"

namespace MIKU
{
    bool World::EnsureDefaultShaderTexture(std::string* error)
    {
        return RegisterShaderTexture({}, ShaderDefaultWhiteTexture, error);
    }

    bool World::RegisterShaderTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                      std::string* error, bool reload)
    {
        if (error) { error->clear(); }
        if ((!reload || key == ShaderDefaultWhiteTexture) && HasShaderTexture(key)) { return true; }
        return LoadTextureViews(contentRoot, key, true, reload && key != ShaderDefaultWhiteTexture && HasModelTexture(key), error);
    }

    bool World::RegisterModelTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                     std::string* error, bool reload)
    {
        if (error) { error->clear(); }
        if ((!reload || key.empty()) && HasModelTexture(key)) { return true; }
        return LoadTextureViews(contentRoot, key, reload && key != ShaderDefaultWhiteTexture && HasShaderTexture(key), true, error);
    }

    bool World::ReloadTexture(const std::filesystem::path& contentRoot, const std::string& key, std::string* error)
    {
        if (error) { error->clear(); }
        if (key.empty()) { return true; } // Built-in white is immutable.
        const bool linear = key != ShaderDefaultWhiteTexture && HasShaderTexture(key);
        const bool srgb = modelTextures.count(key) != 0;
        return (!linear && !srgb) || LoadTextureViews(contentRoot, key, linear, srgb, error);
    }

    bool World::LoadTextureViews(const std::filesystem::path& contentRoot, const std::string& key,
                                 bool linear, bool srgb, std::string* error)
    {
        std::filesystem::path file;
        const bool builtInWhite = srgb ? key.empty() : key == ShaderDefaultWhiteTexture;
        if (!builtInWhite)
        {
            if (contentRoot.empty() || !IsValidMeshAssetKey(key)) { return Log::Error("Invalid texture asset key: " + key, error); }
            std::error_code ec;
            const std::filesystem::path root = std::filesystem::canonical(contentRoot, ec);
            if (ec) { return Log::Error("Cannot resolve texture directory", error); }
            file = std::filesystem::canonical(root / std::filesystem::u8path(key), ec);
            const std::string relative = file.lexically_relative(root).generic_u8string();
            if (ec || relative.empty() || !IsValidMeshAssetKey(relative) ||
                !std::filesystem::is_regular_file(file, ec)) { return Log::Error("Cannot resolve texture: " + key, error); }
        }
        MikuEngine* engine = MikuEngine::GetInstance();
        RenderSystem* renderer = engine ? engine->GetSubsystem<RenderSystem>() : nullptr;
        if (!renderer || !renderer->GetRenderGraphResourcePool()) { return Log::Error("Renderer is not initialized", error); }
        const DecodedImage image(file);
        if (!image.Data()) { return Log::Error(image.GetError(), error); }
        RenderBackend& backend = *renderer->GetRenderBackend();
        const auto upload = [&](TextureColorSpace space, TextureResource& texture) {
            texture.resources = std::make_unique<SceneGpuResources>(backend, *renderer->GetRenderGraphResourcePool());
            const char* label = key.empty() ? "Default model base color" : key.c_str();
            texture.view = texture.resources->UploadColorTexture(label, image.Data(), image.GetWidth(), image.GetHeight(), space);
            if (!texture.view) { return Log::Error("Cannot upload texture: " + key, error); }
            const int32 descriptor = backend.GetTextureSRVBindlessResourceDescriptorIndex(texture.view->GetHandle());
            if (descriptor < 0) { return Log::Error("Texture has no SRV: " + key, error); }
            texture.descriptor = static_cast<uint32>(descriptor);
            return true;
        };
        TextureResource raw, color;
        if (linear && !upload(TextureColorSpace::Linear, raw)) { return false; }
        if (srgb)
        {
            if (!upload(TextureColorSpace::Srgb, color)) { return false; }
            color.alpha = AlphaMask::FromImage(image);
        }
        // Publish all requested views together. Existing batches may still reference both old views.
        if (linear) { std::swap(shaderTextures[key], raw); }
        if (srgb) { std::swap(modelTextures[key], color); }
        if (raw.view || color.view) { UpdateScene(); }
        return true;
    }

    const World::TextureResource* World::FindModelTexture(const std::string& key) const
    {
        const TextureMap::const_iterator found = modelTextures.find(key);
        return found == modelTextures.end() ? nullptr : &found->second;
    }

    bool World::HasModelTexture(const std::string& key) const { return FindModelTexture(key) != nullptr; }

    std::vector<std::string> World::GetShaderTextureKeys() const
    {
        std::vector<std::string> result;
        for (const TextureMap::value_type& entry : shaderTextures)
        {
            if (entry.first != ShaderDefaultWhiteTexture) { result.push_back(entry.first); }
        }
        return result;
    }

    std::vector<std::string> World::GetModelTextureKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(modelTextures.size());
        for (const TextureMap::value_type& texture : modelTextures)
        { if (!texture.first.empty()) { keys.push_back(texture.first); } }
        return keys;
    }

    void World::DiscardUnusedModelTexture(const std::string& key)
    {
        if (key.empty() || !HasModelTexture(key)) { return; }
        for (SceneEntity entity : entities.GetEntities())
        {
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (!mesh) { continue; }
            for (const std::pair<const std::string, MeshMaterialOverride>& slot : mesh->materialOverrides)
            {
                for (const std::pair<const MeshTextureChannel, std::string>& texture : slot.second.textures)
                { if (texture.second == key) { return; } }
            }
        }
        UpdateScene();
        modelTextures.erase(key);
    }

    void World::DiscardUnusedShaderTexture(const std::string& key)
    {
        if (key == ShaderDefaultWhiteTexture || !HasShaderTexture(key)) { return; }
        const auto usesTexture = [&key](const ShaderParameterValues& values) {
            return std::any_of(values.begin(), values.end(), [&key](const ShaderParameterValues::value_type& entry) {
                return entry.second.type == ShaderParameterType::Texture2D && entry.second.texture == key;
            });
        };
        for (const MeshAssetMap::value_type& entry : assets)
        {
            const std::vector<ShaderParameterValues>& slots = entry.second.info.slotParameters;
            if (std::any_of(slots.begin(), slots.end(), usesTexture)) { return; }
        }
        for (SceneEntity entity : entities.GetEntities())
        {
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (!mesh) { continue; }
            if (usesTexture(mesh->shaderParameters)) { return; }
            for (const std::pair<const std::string, MeshMaterialOverride>& slot : mesh->materialOverrides)
            { if (usesTexture(slot.second.shaderParameters)) { return; } }
        }
        UpdateScene();
        shaderTextures.erase(key);
    }
}
