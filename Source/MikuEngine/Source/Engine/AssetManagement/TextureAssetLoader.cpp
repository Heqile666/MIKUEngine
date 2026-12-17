#include "mikupch.h"
#include "AssetManager.h"
#include "AssetKey.h"
#include "ImageDecoder.h"
#include "DdsTexture.h"
#include "AssetFileExtensions.h"

namespace MIKU
{
    bool AssetManager::RegisterShaderTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                      std::string* error, bool reload)
    {
        if (error) { error->clear(); }
        if (ShaderResourceTypeHint(key) == ShaderParameterType::ByteAddressBuffer)
        { return Log::Error("Expected a texture, received a buffer: " + key, error); }
        if ((!reload || BuiltinShaderResourceType(key)) && HasShaderTexture(key)) { return true; }
        return LoadTextureViews(contentRoot, key, true, reload && !BuiltinShaderResourceType(key) && HasModelTexture(key), error);
    }

    bool AssetManager::RegisterModelTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                     std::string* error, bool reload)
    {
        if (error) { error->clear(); }
        if ((!reload || key.empty()) && HasModelTexture(key)) { return true; }
        return LoadTextureViews(contentRoot, key, reload && !BuiltinShaderResourceType(key) && HasShaderTexture(key), true, error);
    }

    bool AssetManager::LoadTextureViews(const std::filesystem::path& contentRoot, const std::string& key,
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
        if (!renderResources) { return Log::Error("Asset loading requires render resources", error); }
        const bool ddsFile = AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::Dds);
        const std::optional<TextureSource> dds = ddsFile ? LoadDdsTexture(file, error) : std::optional<TextureSource>{};
        if (ddsFile && !dds) { return false; }
        const DecodedImage image(ddsFile ? std::filesystem::path{} : file);
        if (!image.Data()) { return Log::Error(image.GetError(), error); }
        auto& resources = *renderResources;
        const char* label = key.empty() ? "Default model base color" : key.c_str();
        ShaderTextureViews raw;
        TextureAsset color;
        if (linear)
        {
            if (dds)
            {
                raw.linear = resources.Texture(label, *dds);
            }
            else if (builtInWhite)
            {
                raw.linear = resources.WhiteTexture(label, builtin.value_or(ShaderParameterType::Texture2D));
            }
            else
            {
                raw.linear = resources.Color(label, image.Data(), image.GetWidth(), image.GetHeight(), TextureColorSpace::Linear);
                raw.srgb = resources.Color(label, image.Data(), image.GetWidth(), image.GetHeight(), TextureColorSpace::Srgb);
                if (!raw.srgb) { return Log::Error("Cannot upload sRGB view: " + key, error); }
            }
            if (!raw.linear) { return Log::Error("Cannot upload texture: " + key, error); }
            if (HasShaderTexture(key) && shaderResources.textures.at(key).linear->type != raw.linear->type)
            { return Log::Error("Reimport changed shader resource dimension: " + key, error); }
        }
        if (srgb)
        {
            if (dds || whiteCube || whiteVolume) { return Log::Error("Base color requires an RGBA image: " + key, error); }
            color.resource = raw.srgb ? raw.srgb : resources.Color(label, image.Data(), image.GetWidth(), image.GetHeight(), TextureColorSpace::Srgb);
            if (!color.resource) { return Log::Error("Cannot upload base color: " + key, error); }
            color.alpha = AlphaMask::FromImage(image);
        }
        if (linear) { shaderResources.textures.insert_or_assign(key, std::move(raw)); }
        if (srgb) { modelTextures.insert_or_assign(key, std::move(color)); }
        MarkChanged(key);
        return true;
    }
}
