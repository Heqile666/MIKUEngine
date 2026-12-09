#pragma once
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/Scene/EntityRegistry.h"
#include "Engine/Scene/MeshSkinning.h"
#include "Rendering/Renderer/RenderScene.h"
#include "Rendering/Material/ShaderParameters.h"
#include "Rendering/Renderer/SurfaceShader.h"
#include <map>
#include <memory>
#include <optional>

namespace MIKU
{
    class SceneGpuResources;
    class CompiledPixelShader;
    class DecodedImage;
    class AssetLoadProgress;

    struct MeshSlotTextures
    {
        std::filesystem::path baseColor;
        std::shared_ptr<const std::vector<std::uint8_t>> embeddedBaseColor;
        std::filesystem::path ramp, sphere;
        SphereMapMode sphereMode = SphereMapMode::None;
    };

    struct MeshAssetInfo
    {
        std::vector<std::string> sectionNames;
        std::vector<std::string> materialSlots;
        std::vector<std::string> defaultShaders;
        std::vector<ShaderParameterValues> slotParameters;
        std::vector<MeshSlotTextures> slotTextures;
        std::vector<std::string> boneNames;
        std::string skeletonAsset;
        std::vector<std::uint32_t> sectionMaterialSlots;
        glm::vec3 boundsMin{}, boundsMax{};
    };

    struct WorldRayHit
    {
        SceneEntity entity = NullSceneEntity;
        glm::vec3 position{};
        float distance = 0.0f;
        std::string materialSlot;
    };

    struct SkeletonPoseView
    {
        const std::vector<MeshBone>* bones = nullptr;
        const std::vector<glm::mat4>* modelTransforms = nullptr;
    };

    class World
    {
    public:
        explicit World(const std::string& name, std::filesystem::path animationCacheDirectory = {});
        ~World();
        World(const World&) = delete;
        World& operator=(const World&) = delete;

        const std::string& GetName() const { return name; }
        EntityRegistry& GetEntityRegistry() { return entities; }
        const EntityRegistry& GetEntityRegistry() const { return entities; }
        bool ReplaceWorld(EntityRegistry replacement, std::string* error = nullptr);
        // Refresh derived render data on the calling thread before building a view.
        RenderScene& UpdateScene() const;
        // Populate a single model-space proxy using this entity's current pose and material overrides.
        bool BuildMeshPreviewProxy(SceneEntity entity, PrimitiveSceneProxy& proxy) const;
        // Borrowed for immediate use, until the next change to the entity or its pose.
        SkeletonPoseView GetSkeletonPose(SceneEntity entity) const;
        void AdvanceAnimations(float deltaSeconds);
        void SetAnimationTime(SceneEntity entity, float seconds);
        void SetAnimationPlaying(SceneEntity entity, bool playing);
        float GetAnimationTime(SceneEntity entity) const;
        bool IsAnimationPlaying(SceneEntity entity) const;
        const CompiledAnimation* GetBoundAnimation(SceneEntity entity) const;
        bool IsAnimationCompatible(const std::string& meshKey, const AnimationClip& clip, std::string* error = nullptr) const;
        bool PreviewAnimationClip(SceneEntity entity, const AnimationClip& clip, std::string* error = nullptr);
        void SetAnimationPreviewLoop(SceneEntity entity, bool loop);
        void ClearAnimationPreview(SceneEntity entity);
        bool RegisterAnimationClip(const std::string& meshKey, const std::string& clipKey, const AnimationClip& clip,
                                   std::string* error = nullptr);
        bool SaveAnimationClip(const std::filesystem::path& file, const std::string& meshKey, const std::string& clipKey,
                               const AnimationClip& clip, std::string* error = nullptr);
        // Background imports can finish after the editor has released their original target mesh.
        bool SaveImportedAnimationClip(const std::filesystem::path& file, const std::string& clipKey,
                                       const AnimationClip& clip, std::string* error = nullptr);
        bool LoadAnimationClip(const std::filesystem::path& file, const std::string& key, std::string* error = nullptr);
        bool ReloadAnimationClip(const std::filesystem::path& file, const std::string& key, std::string* error = nullptr);
        bool HasAnimationClip(const std::string& key) const { return animationClips.count(key) != 0; }
        std::vector<std::string> GetAnimationClipKeys() const;
        void DiscardUnusedAnimationClip(const std::string& key);

        const std::vector<std::string>& GetMeshSectionNames() const;
        const MeshAssetInfo* FindMeshAsset(const std::string& key) const;
        std::vector<std::string> GetMeshAssetKeys() const;
        bool GetMeshBounds(const MeshComponent& mesh, glm::vec3& minimum, glm::vec3& maximum) const;
        bool GetEntityMeshBounds(SceneEntity entity, glm::vec3& minimum, glm::vec3& maximum) const;
        bool RaycastMeshes(const glm::vec3& origin, const glm::vec3& direction, float maxDistance, WorldRayHit& hit) const;
        bool ValidateMeshReferences(const EntityRegistry& candidate, std::string* error = nullptr) const;
        bool RegisterMeshAsset(const std::string& assetKey, const SceneAsset& asset, std::string* error = nullptr,
                               std::vector<std::string>* addedShaders = nullptr, std::vector<std::string>* addedTextures = nullptr,
                               AssetLoadProgress* progress = nullptr);
        bool RegisterShaderAsset(const std::filesystem::path& contentRoot, const std::string& key,
                                 std::string* error = nullptr, bool reload = false, AssetLoadProgress* progress = nullptr);
        bool HasShaderAsset(const std::string& key) const { return shaderAssets.count(key) != 0; }
        const ShaderParameterLayout* GetShaderParameterLayout(const std::string& key) const;
        std::vector<std::string> GetShaderAssetKeys() const;
        bool RegisterShaderTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                   std::string* error = nullptr, bool reload = false);
        bool HasShaderTexture(const std::string& key) const
        { const TextureMap::const_iterator resource = shaderResources.find(key); return resource != shaderResources.end() && resource->second.view; }
        bool HasShaderResource(const std::string& key) const { return shaderResources.count(key) != 0; }
        bool RegisterShaderResource(const std::filesystem::path& contentRoot, const std::string& key,
                                    std::string* error = nullptr, bool reload = false);
        std::vector<std::string> GetShaderTextureKeys() const;
        void DiscardUnusedShaderTexture(const std::string& key);
        bool RegisterModelTexture(const std::filesystem::path& contentRoot, const std::string& key,
                                  std::string* error = nullptr, bool reload = false);
        bool HasModelTexture(const std::string& key) const;
        std::vector<std::string> GetModelTextureKeys() const;
        void DiscardUnusedModelTexture(const std::string& key);
        bool ReloadTexture(const std::filesystem::path& contentRoot, const std::string& key,
                           std::string* error = nullptr);
        void DiscardUnusedShaderAsset(const std::string& key);
        bool ReplaceMeshAsset(const std::string& key, const SceneAsset& asset, std::string* error = nullptr);
        void DiscardUnusedMeshAsset(const std::string& key, bool discardDependencies = true);
        bool Load(const SceneAsset& asset, std::string* error = nullptr, EntityRegistry* initialEntities = nullptr,
                  AssetLoadProgress* progress = nullptr);

        // Compatibility for hosts using the original Scene interface.
        EntityRegistry& GetWorld() { return GetEntityRegistry(); }
        const EntityRegistry& GetWorld() const { return GetEntityRegistry(); }
        RenderScene* GetRenderScene() const { return &UpdateScene(); }

    private:
        struct ShaderResource;
        void BindShaderParameters(ShaderParameterBindings& bindings, const ShaderResource& shader,
            const ShaderParameterValues& defaults, const ShaderParameterValues& overrides,
            const ShaderParameterValues* slotOverrides = nullptr) const;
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
            MeshBatch batch;
            glm::vec3 boundsMin{}, boundsMax{};
            bool outlineOnly = false;
            std::shared_ptr<const AlphaMask> alpha;
        };
        struct MeshAsset
        {
            MeshAssetInfo info;
            std::vector<PickVertex> pickVertices;
            std::unique_ptr<MeshSkinning> skin;
            std::filesystem::path contentRoot;
            std::shared_ptr<const SkeletonAsset> sharedSkeleton;
            using ClipBindings = std::map<std::string, std::shared_ptr<const CompiledAnimation>>;
            mutable ClipBindings animations;
            std::unique_ptr<SceneGpuResources> resources;
            std::vector<MeshSection> sections;
            const MeshMaterialOverride* FindOverride(const MeshComponent& mesh, size_t section) const;
            bool IsVisibleSection(const MeshComponent& mesh, size_t section, const MeshMaterialOverride* override) const;
        };
        struct PosedMesh
        {
            const MeshAsset* asset = nullptr;
            std::map<std::string, glm::vec3> rotations;
            std::vector<BonePose> localPose;
            std::vector<glm::mat4> modelTransforms;
            std::shared_ptr<const CompiledAnimation> sampledClip;
            AnimationSampler sampler;
            float sampleTime = 0.f;
            std::vector<SceneVertex> vertices;
            std::vector<MeshSkinning::Bounds> blockBounds;
            std::vector<std::pair<glm::vec3, glm::vec3>> sectionBounds;
            std::unique_ptr<SceneGpuResources> resources;
            RenderGraphPersistentBuffer* vertexBuffer = nullptr;
            PendingSkinUpload pendingUpload;
        };
        struct PrimitiveSceneInfo
        {
            PrimitiveSceneProxy proxy;
            std::unique_ptr<PosedMesh> pose;
            const MeshAsset* meshAsset = nullptr;
            std::uint32_t sectionIndex = 0;
            bool registered = false;
            std::uint64_t lastSeenRevision = 0;
        };
        using MeshAssetMap = std::map<std::string, MeshAsset>;
        using PrimitiveMap = std::map<SceneEntity, PrimitiveSceneInfo>;

        struct AnimationPlayer
        {
            std::string meshKey, clipKey;
            std::shared_ptr<const CompiledAnimation> clip;
            bool preview = false, playing = false;
            float seconds = 0.f;
            std::optional<bool> previewLoop;
        };
        std::shared_ptr<const CompiledAnimation> BindClip(const MeshAsset& mesh, const std::string& key,
                                                          std::string* error = nullptr) const;
        std::string AnimationCompatibilityError(const MeshAsset& mesh, const AnimationClip& clip, bool reload = false) const;
        std::shared_ptr<const CompiledAnimation> CompileClip(const MeshAsset& mesh, const AnimationClip& source,
                                                              bool preview, std::string* error) const;
        bool UpdateClipBindings(const MeshAsset* target, const std::string& key, const AnimationClip& source,
                                const std::filesystem::path* destination, std::string* error);
        AnimationPlayer* ResolvePlayer(SceneEntity entity) const;
        std::map<std::string, AnimationClip> animationClips;
        mutable std::map<SceneEntity, AnimationPlayer> players;

        PosedMesh* GetPose(SceneEntity entity, const MeshAsset& asset) const;
        bool UploadPose(PosedMesh& pose) const;
        bool GetBounds(const MeshComponent& mesh, const MeshAsset& asset, const PosedMesh* pose,
                       glm::vec3& minimum, glm::vec3& maximum) const;
        bool PrepareMeshAsset(const SceneAsset& asset, MeshAsset& prepared, std::string* error);
        bool RegisterModelShaderResources(const SceneAsset& source, const MeshAssetInfo& info, std::string* error,
                                          std::vector<std::string>* addedShaders = nullptr,
                                          std::vector<std::string>* addedTextures = nullptr, AssetLoadProgress* progress = nullptr);
        void DiscardUnusedModelShaderResources(const MeshAssetInfo& info);
        bool EnsureDefaultShaderTexture(std::string* error);
        bool ValidateMaterialSlots(const MeshComponent& mesh, const MeshAssetInfo& info,
                                   const std::string& entityName, std::string* error) const;
        void BindSurfaceShader(MeshBatch& batch, const MeshAssetInfo& info, std::uint32_t slot,
                               const MeshComponent& mesh, const MeshMaterialOverride* slotOverride) const;
        void UpdatePrimitive(PrimitiveSceneInfo& primitive, const MeshAsset& meshAsset, const MeshComponent& mesh,
                             const glm::mat4& localToWorld, bool visible, PosedMesh* pose) const;
        void BuildMeshBatches(PrimitiveSceneProxy& proxy, const MeshAsset& asset, const MeshComponent& mesh,
                              const PosedMesh* pose) const;
        void ClearPrimitives();

        std::string name;
        std::filesystem::path animationCacheDirectory;
        EntityRegistry entities;
        MeshAssetMap assets;
        struct TextureResource
        {
            std::unique_ptr<SceneGpuResources> resources;
            RenderGraphPersistentTexture* view = nullptr;
            std::shared_ptr<const AlphaMask> alpha;
            RenderGraphPersistentBuffer* buffer = nullptr;
        };
        using TextureMap = std::map<std::string, TextureResource>;
        // Shader parameters sample raw UNORM data. Built-in model channels sample sRGB color.
        TextureMap shaderResources;
        TextureMap modelTextures;
        const TextureResource* FindModelTexture(const std::string& key) const;
        bool LoadTextureViews(const std::filesystem::path& contentRoot, const std::string& key,
                              bool linear, bool srgb, std::string* error);
        struct ShaderResource
        {
            RenderBackendShaderHandle program;
            RenderBackendShaderHandle depthNormalsProgram;
            SurfaceShaderInputs inputs;
            ShaderParameterLayout layout;
            std::shared_ptr<const CompiledPixelShader> customProgram;
            std::shared_ptr<const CompiledPixelShader> customDepthNormals;
            std::unique_ptr<SceneGpuResources> legacyResources;
            RenderGraphPersistentTexture* legacyRamp = nullptr;
            RenderGraphPersistentTexture* legacySphere = nullptr;
            SphereMapMode legacySphereMode = SphereMapMode::None;
        };
        std::map<std::string, ShaderResource> shaderAssets;
        mutable std::uint64_t sceneRevision = 0;
        mutable PrimitiveMap primitives;
        mutable RenderScene renderScene;
    };
}
