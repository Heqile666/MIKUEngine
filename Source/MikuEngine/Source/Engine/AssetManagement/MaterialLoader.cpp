#include "mikupch.h"
#include "AssetManager.h"

namespace MIKU
{
    const Material* AssetManager::FindMaterial(const std::string& key) const
    {
        const auto it = materials.find(key);
        return it == materials.end() ? nullptr : &it->second;
    }

    std::vector<std::string> AssetManager::GetMaterialKeys() const
    {
        std::vector<std::string> keys;
        for (const auto& item : materials) { keys.push_back(item.first); }
        return keys;
    }

    const Material& AssetManager::ResolveMaterial(const MeshSlot& slot, const MeshSlotOverrides* edits) const
    {
        const auto& key = edits && !edits->materialAsset.empty() ? edits->materialAsset : slot.material.asset;
        const auto* material = FindMaterial(key);
        return material && material->domain == MaterialDomain::Surface ? *material : slot.material;
    }

    bool AssetManager::RegisterMaterial(const std::filesystem::path& root, const std::string& key,
                                        std::string* error, bool reload, AssetLoadProgress* progress,
                                        std::optional<MaterialDomain> expected)
    {
        if (const auto* current = FindMaterial(key))
        {
            if (expected && current->domain != *expected)
            { return Log::Error("Material domain mismatch: " + key, error); }
            if (!reload) { return true; }
            expected = current->domain;
        }
        auto material = Material::Load(root, key, error);
        if (!material) { return false; }
        if (expected && material->domain != *expected)
        { return Log::Error("Expected a " + std::string(*expected == MaterialDomain::Surface ? "Surface" : "PostProcess") +
                            " material: " + key, error); }
        const bool post = material->domain == MaterialDomain::PostProcess;
        const auto& shader = material->shader;
        const bool addedShader = !shader.empty() && !HasShaderAsset(shader);
        if (shader.empty())
        {
            if (!RegisterShaderTexture({}, ShaderDefaultWhiteTexture, error)) { return false; }
        }
        else if (!RegisterShaderAsset(root, shader, error, false, progress,
                                      post ? ShaderTarget::PostProcess : ShaderTarget::Surface)) { return false; }
        if (post && material->stage != PostProcessStage::ReplacingTonemapper &&
            GetShaderLayout(shader)->RequiresReplacingTonemapper())
        {
            if (addedShader) { ReleaseShader(shader); }
            return Log::Error("Shader requires the ReplacingTonemapper stage: " + shader, error);
        }
        std::vector<std::string> added;
        if (!PrepareShaderResources(root, material->parameters, added, error, progress) ||
            !ValidateShaderValues(shader, material->parameters, error))
        {
            if (addedShader) { ReleaseShader(shader); }
            for (const auto& resource : added) { ReleaseResource(resource); }
            return false;
        }

        // Publish one new version for every component using the asset, including overrides on other meshes.
        materials.insert_or_assign(key, std::move(*material));
        MarkChanged(key);
        return true;
    }
}
