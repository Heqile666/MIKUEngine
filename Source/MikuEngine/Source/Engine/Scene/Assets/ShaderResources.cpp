#include "mikupch.h"
#include "SceneAssets.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include <fstream>

namespace MIKU
{
    namespace fs = std::filesystem;

    std::optional<ShaderParameterType> SceneAssets::FindResourceType(const std::string& key) const
    {
        if (shaderBuffers.count(key)) { return ShaderParameterType::ByteAddressBuffer; }
        const auto found = shaderTextures.find(key);
        if (found == shaderTextures.end()) { return std::nullopt; }
        return found->second.resource->type;
    }

    bool SceneAssets::ValidateShaderResource(const ShaderParameter& parameter, const std::string& key, std::string* error) const
    {
        const auto type = FindResourceType(key);
        if (!type || *type != parameter.defaultValue.type ||
            (parameter.srgb && key != ShaderDefaultWhiteTexture &&
                (!IsShaderTextureParameter(*type) || !shaderTextures.at(key).srgb)))
        {
            return Log::Error("Expected " + std::string(ShaderParameterTypeName(parameter.defaultValue.type)) +
                (parameter.srgb ? " (sRGB)" : "") + " for " + parameter.name + ": " + key, error);
        }
        return true;
    }

    // Mesh and slot edits can outlive a shader switch. Validate against the resource, not
    // against the current program: a different layout may simply leave this value inactive.
    bool SceneAssets::ValidateResourceReferences(const ShaderParameterValues& values, std::string* error) const
    {
        for (const auto& [name, value] : values)
        {
            if (!IsShaderResourceParameter(value.type)) { continue; }
            if (FindResourceType(value.resourceKey) != value.type)
            { return Log::Error("Unknown or incompatible resource for " + name + ": " + value.resourceKey, error); }
        }
        return true;
    }

    bool SceneAssets::ValidateShaderValues(const std::string& shader, const ShaderParameterValues& values, std::string* error) const
    {
        const auto* layout = GetShaderLayout(shader);
        if (!layout) { return true; }
        for (const auto& item : values)
        {
            const auto* parameter = layout->Find(item.first);
            if (!parameter) { continue; } // An override can be inactive after switching programs.
            if (IsShaderResourceParameter(parameter->defaultValue.type) && IsShaderResourceParameter(item.second.type) &&
                !ValidateShaderResource(*parameter, item.second.resourceKey, error)) { return false; }
        }
        return true;
    }

    bool SceneAssets::RegisterShaderResource(const fs::path& contentRoot, const std::string& key,
                                             std::string* error, bool reload)
    {
        if (error) { error->clear(); }
        if (!reload && HasShaderResource(key)) { return true; }
        if (ShaderResourceTypeHint(key) != ShaderParameterType::ByteAddressBuffer)
        { return RegisterShaderTexture(contentRoot, key, error, reload); }
        std::vector<uint8> data(sizeof(uint32), 0);
        if (!BuiltinShaderResourceType(key))
        {
            const auto asset = fs::u8path(key);
            std::error_code code;
            const fs::path root = fs::canonical(contentRoot, code);
            const auto file = code ? fs::path{} : ResolveAssetFile(root, asset);
            if (file.empty() || !IsValidAssetKey(key))
            { return Log::Error("Invalid shader buffer asset: " + key, error); }
            std::ifstream stream(file, std::ios::binary | std::ios::ate);
            const std::streamoff length = stream ? static_cast<std::streamoff>(stream.tellg()) : std::streamoff(-1);
            if (length < 0 || !IsValidShaderBufferSize(static_cast<std::uintmax_t>(length)))
            { return Log::Error("Invalid shader buffer payload: " + key, error); }
            data.resize(static_cast<std::size_t>(length));
            stream.seekg(0);
            if (!stream.read(reinterpret_cast<char*>(data.data()), length))
            { return Log::Error("Cannot read shader buffer: " + key, error); }
        }
        if (!renderResources) { return Log::Error("This world has no render resources", error); }
        auto pending = renderResources->Buffer(key.c_str(), data.data(), static_cast<uint32>(data.size()));
        if (!pending) { return Log::Error("Cannot upload shader buffer: " + key, error); }
        shaderBuffers.insert_or_assign(key, std::move(pending));
        MarkChanged(key);
        return true;
    }

    // A saved path has no descriptor dimension. Resolve its type even on cache hits.
    bool SceneAssets::PrepareShaderResource(const fs::path& root, ShaderParameterValue& value, std::string* error)
    {
        if (!RegisterShaderResource(root, value.resourceKey, error)) { return false; }
        const auto type = FindResourceType(value.resourceKey);
        if (!type) { return Log::Error("Shader resource was not registered: " + value.resourceKey, error); }
        value.type = *type;
        value.hasSrgbView = IsShaderTextureParameter(value.type) &&
            (value.resourceKey == ShaderDefaultWhiteTexture || shaderTextures.at(value.resourceKey).srgb);
        return true;
    }

    bool SceneAssets::PrepareShaderResources(const fs::path& root, ShaderParameterValues& values,
                                             std::vector<std::string>& added, std::string* error, AssetLoadProgress* progress)
    {
        for (auto& [name, value] : values)
        {
            if (!IsShaderResourceParameter(value.type)) { continue; }
            const bool upload = !HasShaderResource(value.resourceKey);
            if (upload && progress)
            {
                if (!progress->Continue(error)) { return false; }
                progress->Report(AssetLoadStage::UploadResource, value.resourceKey);
            }
            if (!PrepareShaderResource(root, value, error)) { return false; }
            if (!upload) { continue; }
            added.push_back(value.resourceKey);
            if (progress) { progress->ResourceLoaded(); }
        }
        return true;
    }

    bool SceneAssets::ReloadResource(const fs::path& contentRoot, const std::string& key, std::string* error)
    {
        if (error) { error->clear(); }
        if (key.empty() || BuiltinShaderResourceType(key)) { return true; }
        if (shaderBuffers.count(key)) { return RegisterShaderResource(contentRoot, key, error, true); }
        const bool linear = HasShaderTexture(key);
        const bool srgb = modelTextures.count(key) != 0;
        return (!linear && !srgb) || LoadTextureViews(contentRoot, key, linear, srgb, error);
    }

    std::vector<std::string> SceneAssets::GetShaderResourceKeys() const
    {
        std::vector<std::string> result;
        result.reserve(shaderTextures.size() + shaderBuffers.size());
        for (const auto& entry : shaderTextures) { if (!BuiltinShaderResourceType(entry.first)) { result.push_back(entry.first); } }
        for (const auto& entry : shaderBuffers) { if (!BuiltinShaderResourceType(entry.first)) { result.push_back(entry.first); } }
        return result;
    }
}
