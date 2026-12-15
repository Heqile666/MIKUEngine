#include "mikupch.h"
#include "SceneAssets.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/DdsTexture.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"

namespace MIKU
{
    bool SceneAssets::RegisterShaderTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                      std::string* error, bool reload)
    {
        if (error) { error->clear(); }
        if (ShaderResourceTypeHint(key) == ShaderParameterType::ByteAddressBuffer)
        { return Log::Error("Expected a texture, received a buffer: " + key, error); }
        if ((!reload || BuiltinShaderResourceType(key)) && HasShaderTexture(key)) { return true; }
        return LoadTextureViews(contentRoot, key, true, reload && !BuiltinShaderResourceType(key) && HasModelTexture(key), error);
    }

    bool SceneAssets::RegisterModelTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                     std::string* error, bool reload)
    {
        if (error) { error->clear(); }
        if ((!reload || key.empty()) && HasModelTexture(key)) { return true; }
        return LoadTextureViews(contentRoot, key, reload && !BuiltinShaderResourceType(key) && HasShaderTexture(key), true, error);
    }

    bool SceneAssets::LoadTextureViews(const std::filesystem::path& contentRoot, const std::string& key,
                                 bool linear, bool srgb, std::string* error)
    {
        std::filesystem::path file;
        const auto builtin = BuiltinShaderResourceType(key);
        const bool whiteCube = builtin == ShaderParameterType::TextureCube;
        const bool whiteVolume = builtin == ShaderParameterType::Texture3D;
        const bool builtInWhite = (srgb ? key.empty() : key == ShaderDefaultWhiteTexture) || whiteCube || whiteVolume;
        if (!builtInWhite)
        {
            if (contentRoot.empty() || !IsValidAssetKey(key)) { return Log::Error("Invalid texture asset key: " + key, error); }
            std::error_code ec;
            const std::filesystem::path root = std::filesystem::canonical(contentRoot, ec);
            if (ec) { return Log::Error("Cannot resolve texture directory", error); }
            file = ResolveAssetFile(root, std::filesystem::u8path(key));
            if (file.empty()) { return Log::Error("Cannot resolve texture: " + key, error); }
        }
        if (!renderResources) { return Log::Error("This world has no render resources", error); }
        const bool ddsFile = AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::Dds);
        const std::optional<TextureSource> dds = ddsFile ? LoadDdsTexture(file, error) : std::optional<TextureSource>{};
        if (ddsFile && !dds) { return false; }
        const DecodedImage image(ddsFile ? std::filesystem::path{} : file);
        if (!image.Data()) { return Log::Error(image.GetError(), error); }
        auto& resources = *renderResources;
        const char* label = key.empty() ? "Default model base color" : key.c_str();
        TextureAsset raw, color;
        if (linear)
        {
            if (dds)
            {
                raw.resource = resources.Texture(label, *dds);
            }
            else if (builtInWhite)
            {
                raw.resource = resources.WhiteTexture(label, builtin.value_or(ShaderParameterType::Texture2D));
            }
            else
            {
                raw.resource = resources.Color(label, image.Data(), image.GetWidth(), image.GetHeight(), TextureColorSpace::Linear);
                raw.srgb = resources.Color(label, image.Data(), image.GetWidth(), image.GetHeight(), TextureColorSpace::Srgb);
                if (!raw.srgb) { return Log::Error("Cannot upload sRGB view: " + key, error); }
            }
            if (!raw.resource) { return Log::Error("Cannot upload texture: " + key, error); }
            if (HasShaderTexture(key) && shaderTextures.at(key).resource->type != raw.resource->type)
            { return Log::Error("Reimport changed shader resource dimension: " + key, error); }
        }
        if (srgb)
        {
            if (dds || whiteCube || whiteVolume) { return Log::Error("Base color requires an RGBA image: " + key, error); }
            color.resource = raw.srgb ? raw.srgb : resources.Color(label, image.Data(), image.GetWidth(), image.GetHeight(), TextureColorSpace::Srgb);
            if (!color.resource) { return Log::Error("Cannot upload base color: " + key, error); }
            color.alpha = AlphaMask::FromImage(image);
        }
        if (linear) { shaderTextures.insert_or_assign(key, std::move(raw)); }
        if (srgb) { modelTextures.insert_or_assign(key, std::move(color)); }
        MarkChanged(key);
        return true;
    }

    const TextureAsset* SceneAssets::FindModelTexture(const std::string& key) const
    {
        const TextureMap::const_iterator found = modelTextures.find(key);
        return found == modelTextures.end() ? nullptr : &found->second;
    }

    bool SceneAssets::HasModelTexture(const std::string& key) const { return FindModelTexture(key) != nullptr; }

    std::vector<std::string> SceneAssets::GetModelTextureKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(modelTextures.size());
        for (const TextureMap::value_type& texture : modelTextures)
        { if (!texture.first.empty()) { keys.push_back(texture.first); } }
        return keys;
    }

}
