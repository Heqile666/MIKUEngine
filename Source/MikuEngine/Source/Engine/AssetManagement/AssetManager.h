#pragma once
#include "MeshAsset.h"
#include "AlphaMask.h"
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace MIKU
{
    class AssetLoadProgress;
    struct LightingSettings;

    // One registry per world. Content-relative keys and reloads stay local to this instance.
    // RuntimeAssetDatabase caches imported data and RenderResources owns the shared device caches.
    class AssetManager
    {
    public:
        AssetManager() = default;
        explicit AssetManager(RenderResources& resources) : renderResources(&resources) {}

        const MeshAssetMap& GetMeshes() const { return meshes; }
        const MeshAssetInfo* FindMeshAsset(const std::string& key) const;
        std::vector<std::string> GetMeshAssetKeys() const;
        bool RegisterMeshAsset(const std::string& assetKey, const SceneAsset& asset, std::string* error = nullptr,
                               std::vector<std::string>* addedShaders = nullptr, std::vector<std::string>* addedResources = nullptr,
                               AssetLoadProgress* progress = nullptr);

        bool RegisterMaterial(const std::filesystem::path& contentRoot, const std::string& key,
                              std::string* error = nullptr, bool reload = false, AssetLoadProgress* progress = nullptr,
                              std::optional<MaterialDomain> expected = MaterialDomain::Surface);
        const Material* FindMaterial(const std::string& key) const;
        std::vector<std::string> GetMaterialKeys() const;
        const Material& ResolveMaterial(const MeshSlot& slot, const MeshSlotOverrides* edits) const;
        bool PrepareEnvironment(const std::filesystem::path& contentRoot, LightingSettings& settings,
                                std::vector<std::string>& addedResources, std::string* error = nullptr,
                                AssetLoadProgress* progress = nullptr);
        bool ValidateEnvironment(const LightingSettings& settings, std::string* error = nullptr) const;
        bool RegisterShaderAsset(const std::filesystem::path& contentRoot, const std::string& key,
                                 std::string* error = nullptr, bool reload = false, AssetLoadProgress* progress = nullptr,
                                 std::optional<ShaderTarget> expected = ShaderTarget::Surface);
        bool HasShaderAsset(const std::string& key) const { return shaderAssets.count(key) != 0; }
        bool HasShaderAsset(const std::string& key, ShaderTarget target) const;
        ShaderRef FindShader(const std::string& key, ShaderTarget target) const;
        const ShaderLayout* GetShaderLayout(const std::string& key) const;
        const ShaderParameterLayout* GetLightParameterLayout(const std::string& key) const;
        std::vector<std::string> GetShaderAssetKeys() const;
        void ReleaseShader(const std::string& key);

        bool RegisterShaderTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                   std::string* error = nullptr, bool reload = false);
        bool RegisterShaderResource(const std::filesystem::path& contentRoot, const std::string& key,
                                    std::string* error = nullptr, bool reload = false);
        bool HasShaderTexture(const std::string& key) const { return shaderResources.textures.count(key) != 0; }
        bool HasShaderResource(const std::string& key) const;
        const AlphaMask* FindAlphaMask(const std::string& key) const;
        bool PrepareShaderResource(const std::filesystem::path& root, ShaderParameterValue& value, std::string* error);
        bool PrepareShaderResources(const std::filesystem::path& contentRoot, ShaderParameterValues& values,
                                    std::vector<std::string>& added, std::string* error, AssetLoadProgress* progress);
        bool ValidateResourceReferences(const ShaderParameterValues& values, std::string* error) const;
        bool ValidateShaderResource(const ShaderParameter& parameter, const std::string& key, std::string* error) const;
        bool ValidateShaderValues(const std::string& shader, const ShaderParameterValues& values, std::string* error) const;
        std::vector<std::string> GetShaderResourceKeys() const;
        bool ReloadResource(const std::filesystem::path& contentRoot, const std::string& key, std::string* error = nullptr);
        void ReleaseResource(const std::string& key);

        RenderResources* GetRenderResources() const { return renderResources; }
        const ShaderParameterResources& GetShaderResources() const { return shaderResources; }

        // The scene sync consumes invalidations after all affected proxies have been updated.
        bool HasChanges() const { return !changed.empty(); }
        bool HasChanged(const std::string& key) const { return changed.count(key) != 0; }
        void ClearChanges() { changed.clear(); }

    private:
        // Only the world can replace or release a published mesh after checking its active instances.
        friend class World;
        bool LoadShader(const std::filesystem::path& contentRoot, const std::string& key, std::string* error, bool reload,
                        AssetLoadProgress* progress, std::optional<ShaderTarget> expected);
        bool PrepareMeshAsset(const SceneAsset& asset, MeshAsset& prepared, std::string* error);
        // Return the displaced slots so the caller can release dependencies after synchronizing the scene.
        MeshAssetInfo PublishMesh(const std::string& key, MeshAsset&& prepared);
        MeshAssetInfo ReleaseMesh(const std::string& key);
        bool RegisterModelShaderResources(const SceneAsset& source, MeshAssetInfo& info, std::string* error,
                                          std::vector<std::string>* addedShaders = nullptr,
                                          std::vector<std::string>* addedResources = nullptr,
                                          AssetLoadProgress* progress = nullptr);

        void MarkChanged(const std::string& key) { changed.insert(key); }
        bool LoadTextureViews(const std::filesystem::path& root, const std::string& key,
                              const std::vector<std::uint8_t>* embedded, std::string* error);
        std::optional<ShaderParameterType> FindResourceType(const std::string& key) const;

        RenderResources* renderResources = nullptr;
        MeshAssetMap meshes;
        std::map<std::string, Material> materials;
        std::map<std::string, std::shared_ptr<const AlphaMask>> alphaMasks;
        std::map<std::string, ShaderRef> shaderAssets;
        ShaderParameterResources shaderResources;
        std::set<std::string> changed;
    };
}
