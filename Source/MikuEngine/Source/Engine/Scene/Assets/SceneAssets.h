#pragma once
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/Animation/MeshSkinning.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include <map>
#include <set>

namespace MIKU
{
    class DecodedImage;
    class AssetLoadProgress;
    struct MeshComponent;
    struct SceneEnvironmentProxy;
    struct WorldEnvironmentSettings;
    struct PostProcessSettings;

    struct MeshAssetInfo
    {
        std::vector<std::string> sectionNames;
        std::vector<MeshSlot> slots;
        std::optional<size_t> FindSlot(const std::string& name) const
        {
            for (size_t i = 0; i < slots.size(); ++i) { if (slots[i].name == name) { return i; } }
            return std::nullopt;
        }
        bool UsesSlot(const MeshComponent& mesh, size_t index) const;
        std::vector<std::string> boneNames;
        std::string skeletonAsset;
        std::vector<std::uint32_t> sectionSlots;
        glm::vec3 boundsMin{}, boundsMax{};
        std::vector<std::map<std::string, uint32>> sectionAttributes;
    };

    struct PickVertex { glm::vec3 position; glm::vec2 uv; };
    struct AlphaMask
    {
        int width, height;
        std::vector<std::uint8_t> values;
        static std::shared_ptr<const AlphaMask> FromImage(const DecodedImage& image);
        float Sample(glm::vec2 uv) const;
    };
    struct MeshSection
    {
        uint32 firstVertex, vertexCount;
        glm::vec3 boundsMin{}, boundsMax{};
        bool outlineOnly = false;
        std::map<std::string, MeshAttributeStream> attributes;
    };
    // GPU storage is kept out of the CPU slot metadata used by the editor.
    struct MeshSlotTextures : ResourceVersion
    {
        TextureRef baseColor;
        std::shared_ptr<const AlphaMask> alpha;
    };

    struct MeshAsset
    {
        MeshAssetInfo info;
        std::vector<MeshSlotTextures> slotTextures;
        std::vector<PickVertex> pickVertices;
        std::unique_ptr<MeshSkinning> skin;
        std::filesystem::path contentRoot;
        std::shared_ptr<const SkeletonAsset> sharedSkeleton;
        using ClipBindings = std::map<std::string, std::shared_ptr<const CompiledAnimation>>;
        mutable ClipBindings animations;
        GeometryRef geometry;
        std::vector<MeshSection> sections;
        const MeshSlotOverrides* FindOverride(const MeshComponent& mesh, size_t section) const;
        bool IsVisibleSection(const MeshComponent& mesh, size_t section, const MeshSlotOverrides* override) const;
    };
    using MeshAssetMap = std::map<std::string, MeshAsset>;

    struct TextureAsset
    {
        TextureRef resource;
        TextureRef srgb;
        std::shared_ptr<const AlphaMask> alpha;
    };

    // Project-relative asset names and decoded data belong here. Device storage is shared via RenderResources.
    class SceneAssets
    {
    public:
        SceneAssets() = default;
        explicit SceneAssets(RenderResources& resources) : renderResources(&resources) {}

        bool RegisterShaderAsset(const std::filesystem::path& contentRoot, const std::string& key,
                                 std::string* error = nullptr, bool reload = false, AssetLoadProgress* progress = nullptr,
                                 std::optional<ShaderTarget> expected = ShaderTarget::Surface);
        bool HasShaderAsset(const std::string& key, ShaderTarget target) const
        {
            const auto it = shaderAssets.find(key);
            return it != shaderAssets.end() && it->second->target == target;
        }
        bool HasShaderAsset(const std::string& key) const { return shaderAssets.count(key) != 0; }
        const ShaderLayout* GetShaderLayout(const std::string& key) const;
        const ShaderParameterLayout* GetLightParameterLayout(const std::string& key) const
        {
            const auto* layout = GetShaderLayout(key);
            return layout && layout->lightParameters.byteSize ? &layout->lightParameters : nullptr;
        }
        std::vector<std::string> GetShaderAssetKeys() const;
        bool RegisterShaderTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                   std::string* error = nullptr, bool reload = false);
        bool HasShaderTexture(const std::string& key) const { return shaderTextures.count(key) != 0; }
        bool PrepareShaderResource(const std::filesystem::path& root, ShaderParameterValue& value, std::string* error);
        bool ValidateResourceReferences(const ShaderParameterValues& values, std::string* error) const;
        bool HasShaderResource(const std::string& key) const { return HasShaderTexture(key) || shaderBuffers.count(key) != 0; }
        bool PrepareShaderResources(const std::filesystem::path& contentRoot, ShaderParameterValues& values,
                                    std::vector<std::string>& added, std::string* error, AssetLoadProgress* progress);
        bool ValidateShaderResource(const ShaderParameter& parameter, const std::string& key, std::string* error) const;
        bool ValidateShaderValues(const std::string& shader, const ShaderParameterValues& values, std::string* error) const;
        bool RegisterShaderResource(const std::filesystem::path& contentRoot, const std::string& key,
                                    std::string* error = nullptr, bool reload = false);
        std::vector<std::string> GetShaderResourceKeys() const;
        bool RegisterModelTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                  std::string* error = nullptr, bool reload = false);
        bool HasModelTexture(const std::string& key) const;
        std::vector<std::string> GetModelTextureKeys() const;
        bool ReloadResource(const std::filesystem::path& contentRoot, const std::string& key,
                           std::string* error = nullptr);
        bool PrepareMeshAsset(const SceneAsset& asset, MeshAsset& prepared, std::string* error);
        bool RegisterModelShaderResources(const SceneAsset& source, MeshAssetInfo& info, std::string* error,
                                          std::vector<std::string>* addedShaders = nullptr,
                                          std::vector<std::string>* addedResources = nullptr, AssetLoadProgress* progress = nullptr);
        MeshAssetMap meshes;
        // Per-world invalidations are consumed once at the game/render scene sync point.
        void MarkChanged(const std::string& key) { changed.insert(key); }
        void ClearChanges() { changed.clear(); }
        bool BindingsChanged(const std::string& shader, const ShaderParameterValues& values) const;
        bool SurfaceBindingsChanged(const MeshAsset& asset, const MeshComponent& mesh) const;
        const TextureAsset* FindModelTexture(const std::string& key) const;
        void ReleaseShader(const std::string& key) { if (shaderAssets.erase(key)) { MarkChanged(key); } }
        void ReleaseResource(const std::string& key) { if (shaderTextures.erase(key) || shaderBuffers.erase(key)) { MarkChanged(key); } }
        void ReleaseModelTexture(const std::string& key) { if (modelTextures.erase(key)) { MarkChanged(key); } }
        SurfaceRef BindSurface(const MeshAsset& asset, size_t section, const MeshSlotOverrides* slot) const;
        SceneEnvironmentProxy ResolveEnvironment(const WorldEnvironmentSettings& settings) const;
        ShaderBindings BindPostProcess(const PostProcessSettings& settings) const;
        bool UpdatePose(GeometryRef& version, const std::vector<SceneVertex>& vertices,
                        const std::vector<MeshVertexRange>& ranges) const;
    private:
        RenderResources* renderResources = nullptr;
        using TextureMap = std::map<std::string, TextureAsset>;
        TextureMap shaderTextures, modelTextures;
        std::map<std::string, BufferRef> shaderBuffers;
        std::optional<ShaderParameterType> FindResourceType(const std::string& key) const;
        std::map<TextureFallback, TextureRef> fallbackTextures;
        std::map<std::string, ShaderRef> shaderAssets;
        std::set<std::string> changed;
        ShaderBindings BindScreenPass(ShaderTarget target, const std::string& key,
                                      const ShaderParameterValues& values) const;
        void BindShaderParameters(ShaderBindings& bindings, const ShaderRef& shader,
            const ShaderParameterValues& defaults, const ShaderParameterValues* overrides = nullptr,
            const TextureRef& baseColor = {}) const;
        bool LoadTextureViews(const std::filesystem::path& contentRoot, const std::string& key,
                              bool linear, bool srgb, std::string* error);
    };
}
