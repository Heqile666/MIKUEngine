#include "mikupch.h"
#include "World.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/DdsTexture.h"
#include <fstream>
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/RenderSystem.h"
#include "Rendering/Renderer/SceneGpuResources.h"

namespace MIKU
{
    bool World::EnsureDefaultShaderTexture(std::string* error)
    {
        return RegisterShaderTexture({}, ShaderDefaultWhiteTexture, error);
    }

    bool World::RegisterShaderResource(const std::filesystem::path& contentRoot, const std::string& key,
                                       std::string* error, bool reload)
    {
        if (!reload && HasShaderResource(key)) { return true; }
        const std::filesystem::path asset = std::filesystem::u8path(key);
        if (key != "zero_buffer" && asset.extension() != ".buffer")
        { return RegisterShaderTexture(contentRoot, key, error, reload); }
        std::vector<uint8> data(sizeof(uint32), 0);
        if (key != "zero_buffer")
        {
            std::error_code code;
            const std::filesystem::path root = std::filesystem::canonical(contentRoot, code);
            const std::filesystem::path file = code ? std::filesystem::path{} : std::filesystem::canonical(root / asset, code);
            const std::filesystem::path relative = file.lexically_relative(root);
            if (code || !IsValidMeshAssetKey(key) || relative.empty() || relative.has_root_path() || *relative.begin() == "..")
            { return Log::Error("Invalid shader buffer asset: " + key, error); }
            std::ifstream stream(file, std::ios::binary | std::ios::ate);
            const std::streamoff length = stream ? static_cast<std::streamoff>(stream.tellg()) : std::streamoff(-1);
            if (length <= 0 || length > UINT32_MAX || length % sizeof(uint32))
            { return Log::Error("Invalid shader buffer payload: " + key, error); }
            data.resize(static_cast<std::size_t>(length));
            stream.seekg(0);
            if (!stream.read(reinterpret_cast<char*>(data.data()), length))
            { return Log::Error("Cannot read shader buffer: " + key, error); }
        }
        MikuEngine* engine = MikuEngine::GetInstance();
        RenderSystem* renderer = engine ? engine->GetSubsystem<RenderSystem>() : nullptr;
        TextureResource pending;
        pending.resources = renderer ? renderer->CreateSceneGpuResources() : nullptr;
        if (!pending.resources) { return Log::Error("Renderer is not initialized", error); }
        pending.buffer = pending.resources->UploadRawBuffer(key.c_str(), data.data(), static_cast<uint32>(data.size()));
        if (!pending.buffer) { return Log::Error("Cannot upload shader buffer: " + key, error); }
        std::swap(shaderResources[key], pending);
        if (pending.buffer) { UpdateScene(); }
        return true;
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
        const bool whiteCube = key == "white_cube";
        const bool whiteVolume = key == "white_volume";
        const bool builtInWhite = (srgb ? key.empty() : key == ShaderDefaultWhiteTexture) || whiteCube || whiteVolume;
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
        if (!renderer) { return Log::Error("Renderer is not initialized", error); }
        const bool ddsFile = file.extension() == ".dds";
        const std::optional<DdsTexture> dds = ddsFile ? DdsTexture::Load(file, error) : std::optional<DdsTexture>{};
        if (ddsFile && !dds) { return false; }
        const DecodedImage image(ddsFile ? std::filesystem::path{} : file);
        if (!image.Data()) { return Log::Error(image.GetError(), error); }
        const auto upload = [&](TextureColorSpace space, TextureResource& texture) {
            texture.resources = renderer->CreateSceneGpuResources();
            if (!texture.resources) { return Log::Error("Renderer is not initialized", error); }
            const char* label = key.empty() ? "Default model base color" : key.c_str();
            if (dds) { texture.view = texture.resources->UploadTexture(label, dds->description, dds->pixels.data()); }
            else if (whiteCube || whiteVolume)
            {
                RenderBackendTextureDesc description = whiteCube ? RenderBackendTextureDesc::CreateCube(1, RenderBackendTextureFormat::R8G8B8A8Unorm,
                    RenderBackendTextureCreateFlags::ShaderResource) : RenderBackendTextureDesc::Create3D(1, 1, 1,
                    RenderBackendTextureFormat::R8G8B8A8Unorm, RenderBackendTextureCreateFlags::ShaderResource);
                description.flags = RenderBackendTextureCreateFlags::ShaderResource;
                description.initialState = RenderBackendResourceState::ShaderResource;
                const uint8 white[24] = {255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255};
                texture.view = texture.resources->UploadTexture(label, description, white);
            }
            else { texture.view = texture.resources->UploadColorTexture(label, image.Data(), image.GetWidth(), image.GetHeight(), space); }
            if (!texture.view) { return Log::Error("Cannot upload texture: " + key, error); }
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
        if (linear) { std::swap(shaderResources[key], raw); }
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
        for (const TextureMap::value_type& entry : shaderResources)
        {
            if (entry.second.view && entry.first != ShaderDefaultWhiteTexture && entry.first != "white_cube" && entry.first != "white_volume")
            { result.push_back(entry.first); }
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
        if (key == ShaderDefaultWhiteTexture || key == "white_cube" || key == "white_volume" || key == "zero_buffer" || !HasShaderResource(key)) { return; }
        const auto usesTexture = [&key](const ShaderParameterValues& values) {
            return std::any_of(values.begin(), values.end(), [&key](const ShaderParameterValues::value_type& entry) {
                return IsShaderResourceParameter(entry.second.type) && entry.second.texture == key;
            });
        };
        if (usesTexture(entities.GetRenderSettings().postProcessParameters)) { return; }
        if (usesTexture(entities.GetRenderSettings().shadingMaskParameters)) { return; }
        if (usesTexture(entities.GetRenderSettings().lightingParameters)) { return; }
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
        shaderResources.erase(key);
    }
}
