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
        return LoadTextureViews(contentRoot, key, nullptr, error);
    }

    bool AssetManager::LoadTextureViews(const std::filesystem::path& root, const std::string& key,
                                        const std::vector<std::uint8_t>* embedded, std::string* error)
    {
        if (!renderResources) { return Log::Error("Asset loading requires render resources", error); }
        const char* label = key.c_str();
        ShaderTextureViews views;
        std::shared_ptr<const AlphaMask> alpha;
        if (const auto builtin = BuiltinShaderResourceType(key))
        {
            views.linear = renderResources->WhiteTexture(label, *builtin);
        }
        else
        {
            std::filesystem::path file;
            if (!embedded)
            {
                if (root.empty() || key.empty() || !IsValidAssetKey(key))
                { return Log::Error("Invalid texture asset key: " + key, error); }
                std::error_code ec;
                const auto directory = std::filesystem::canonical(root, ec);
                if (ec) { return Log::Error("Cannot resolve texture directory", error); }
                file = ResolveAssetFile(directory, std::filesystem::u8path(key));
                if (file.empty()) { return Log::Error("Cannot resolve texture: " + key, error); }
            }
            if (AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::Dds))
            {
                const auto dds = LoadDdsTexture(file, error);
                if (!dds) { return false; }
                views.linear = renderResources->Texture(label, *dds);
                // Native sRGB DDS descriptors already perform the sampling conversion.
                switch (dds->format)
                {
                case PixelFormat::R8G8B8A8UnormSrgb: case PixelFormat::B8G8R8A8UnormSrgb:
                case PixelFormat::BC1UnormSrgb: case PixelFormat::BC2UnormSrgb:
                case PixelFormat::BC3UnormSrgb: case PixelFormat::BC7UnormSrgb:
                    views.srgb = views.linear;
                    break;
                default: break;
                }
                if (dds->type == TextureDimension::Texture2D && dds->arrayLayerCount == 1 &&
                    uint64(dds->width) * dds->height <= dds->pixels.size() / 4 &&
                    (dds->format == PixelFormat::R8G8B8A8Unorm || dds->format == PixelFormat::R8G8B8A8UnormSrgb ||
                     dds->format == PixelFormat::B8G8R8A8Unorm || dds->format == PixelFormat::B8G8R8A8UnormSrgb))
                {
                    alpha = AlphaMask::FromRgba(dds->pixels.data(), dds->width, dds->height);
                }
            }
            else
            {
                const DecodedImage image = embedded ? DecodedImage(embedded->data(), embedded->size()) : DecodedImage(file);
                if (!image.Data()) { return Log::Error(image.GetError(), error); }
                const auto width = image.GetWidth(), height = image.GetHeight();
                views.linear = renderResources->Color(label, image.Data(), width, height, TextureColorSpace::Linear);
                views.srgb = renderResources->Color(label, image.Data(), width, height, TextureColorSpace::Srgb);
                if (!views.srgb) { return Log::Error("Cannot upload sRGB view: " + key, error); }
                alpha = AlphaMask::FromRgba(image.Data(), width, height);
            }
        }
        if (!views.linear) { return Log::Error("Cannot upload texture: " + key, error); }
        if (HasShaderTexture(key) && shaderResources.textures.at(key).linear->type != views.linear->type)
        { return Log::Error("Reimport changed shader resource dimension: " + key, error); }
        // Publish picking data and GPU bindings together only after a successful reload.
        shaderResources.textures.insert_or_assign(key, std::move(views));
        if (alpha) { alphaMasks.insert_or_assign(key, std::move(alpha)); }
        else { alphaMasks.erase(key); }
        MarkChanged(key);
        return true;
    }
}
