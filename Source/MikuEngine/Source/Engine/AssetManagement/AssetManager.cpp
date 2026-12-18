#include "mikupch.h"
#include "AssetManager.h"
#include "AssetKey.h"

namespace MIKU
{
    const MeshAssetInfo* AssetManager::FindMeshAsset(const std::string& key) const
    {
        const auto found = meshes.find(key);
        return found == meshes.end() ? nullptr : &found->second.info;
    }

    std::vector<std::string> AssetManager::GetMeshAssetKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(meshes.size());
        for (const MeshAssetMap::value_type& entry : meshes) { keys.push_back(entry.first); }
        return keys;
    }

    MeshAssetInfo AssetManager::PublishMesh(const std::string& key, MeshAsset&& prepared)
    {
        // Import publishes named materials only after the full mesh and all dependencies succeeded.
        for (const auto& slot : prepared.info.slots)
        {
            const auto& material = slot.material;
            if (material.asset.empty() || materials.count(material.asset)) { continue; }
            materials.emplace(material.asset, material);
        }
        const auto [entry, inserted] = meshes.try_emplace(key, std::move(prepared));
        if (inserted) { return {}; }

        // Keep the address stable for existing instances. try_emplace leaves the replacement intact on a hit.
        MeshAssetInfo previous = std::move(entry->second.info);
        entry->second = std::move(prepared);
        MarkChanged(key);
        return previous;
    }

    MeshAssetInfo AssetManager::ReleaseMesh(const std::string& key)
    {
        auto removed = meshes.extract(key);
        if (removed.empty()) { return {}; }
        return std::move(removed.mapped().info);
    }

    bool AssetManager::HasShaderAsset(const std::string& key, ShaderTarget target) const
    {
        const auto found = shaderAssets.find(key);
        return found != shaderAssets.end() && found->second->target == target;
    }

    ShaderRef AssetManager::FindShader(const std::string& key, ShaderTarget target) const
    {
        if (key.empty() && target == ShaderTarget::Surface) { return DefaultSurfaceShader(); }
        const auto found = shaderAssets.find(key);
        return found != shaderAssets.end() && found->second->target == target ? found->second : ShaderRef{};
    }

    const ShaderParameterLayout* AssetManager::GetLightParameterLayout(const std::string& key) const
    {
        const auto* layout = GetShaderLayout(key);
        return layout && layout->lightParameters.byteSize ? &layout->lightParameters : nullptr;
    }

    bool AssetManager::HasShaderResource(const std::string& key) const
    {
        return HasShaderTexture(key) || shaderResources.buffers.count(key) != 0;
    }

    void AssetManager::ReleaseShader(const std::string& key)
    {
        if (shaderAssets.erase(key)) { MarkChanged(key); }
    }

    void AssetManager::ReleaseResource(const std::string& key)
    {
        if (BuiltinShaderResourceType(key)) { return; }
        alphaMasks.erase(key);
        if (shaderResources.textures.erase(key) || shaderResources.buffers.erase(key)) { MarkChanged(key); }
    }

    const ShaderLayout* AssetManager::GetShaderLayout(const std::string& key) const
    {
        if (key.empty()) { return &DefaultSurfaceShader()->layout; }
        const std::map<std::string, ShaderRef>::const_iterator found = shaderAssets.find(key);
        return found != shaderAssets.end() ? &found->second->layout : nullptr;
    }

    std::vector<std::string> AssetManager::GetShaderAssetKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(shaderAssets.size());
        // Engine lighting programs cannot be edited, renamed or removed as project assets.
        for (const auto& entry : shaderAssets) { if (IsValidShaderAssetKey(entry.first)) { keys.push_back(entry.first); } }
        return keys;
    }

    const AlphaMask* AssetManager::FindAlphaMask(const std::string& key) const
    {
        const auto found = alphaMasks.find(key);
        return found == alphaMasks.end() ? nullptr : found->second.get();
    }

    std::vector<std::string> AssetManager::GetShaderResourceKeys() const
    {
        std::vector<std::string> result;
        result.reserve(shaderResources.textures.size() + shaderResources.buffers.size());
        // File operations must not treat built-ins or embedded image hashes as project paths.
        for (const auto& entry : shaderResources.textures)
        {
            if (!BuiltinShaderResourceType(entry.first) && IsValidAssetKey(entry.first)) { result.push_back(entry.first); }
        }
        for (const auto& entry : shaderResources.buffers) { if (!BuiltinShaderResourceType(entry.first)) { result.push_back(entry.first); } }
        return result;
    }
}
