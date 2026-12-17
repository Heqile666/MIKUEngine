#pragma once
#include "Engine/Scene/Assets/SceneAssets.h"
#include "Engine/Scene/Level.h"
#include "Engine/Animation/MeshSkinning.h"
#include "Rendering/Renderer/Scene/Scene.h"
#include "Rendering/Shader/ShaderParameters.h"
#include "Rendering/Shader/Shader.h"
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <unordered_map>

namespace MIKU
{
    class AssetLoadProgress;
    class SceneViewFamily;
    struct SceneViewDescription;

    struct WorldRayHit
    {
        SceneEntity entity = NullSceneEntity;
        glm::vec3 position{};
        float distance = 0.0f;
        std::string slotName;
        size_t instanceIndex = 0;
    };

    struct SkeletonPoseView
    {
        const std::vector<MeshBone>* bones = nullptr;
        const std::vector<glm::mat4>* modelTransforms = nullptr;
    };

    class World
    {
    public:
        // A CPU-only world can edit maps without a device. Renderable worlds borrow the host's device resources.
        explicit World(const std::string& name, std::filesystem::path animationCacheDirectory = {});
        World(const std::string& name, RenderResources& resources, std::filesystem::path animationCacheDirectory = {});
        ~World();
        World(const World&) = delete;
        World& operator=(const World&) = delete;

        const std::string& GetName() const { return name; }
        Level& GetPersistentLevel() { return persistentLevel; }
        const Level& GetPersistentLevel() const { return persistentLevel; }
        const WorldSettings& GetWorldSettings() const { return persistentLevel.GetWorldSettings(); }
        EntityRegistry& GetEntityRegistry() { return persistentLevel.GetEntityRegistry(); }
        const EntityRegistry& GetEntityRegistry() const { return persistentLevel.GetEntityRegistry(); }
        Actor SpawnActor(std::string name = "Actor") { return persistentLevel.SpawnActor(std::move(name)); }
        bool DestroyActor(const Actor& actor) { return persistentLevel.DestroyActor(actor); }
        bool ReplacePersistentLevel(EntityRegistry replacement, std::string* error = nullptr);
        // Flush component changes explicitly. Looking up the scene never mutates it.
        const Scene& SyncScene();
        // View construction uses the last explicit world sync. Each camera gets independent resolved settings.
        PostProcessSettings ResolvePostProcess(const glm::vec3& camera) const;
        SceneViewFamily BuildViewFamily(std::initializer_list<SceneViewDescription> views) const;
        const Scene& GetScene() const { return scene; }
        // Populate a single model-space proxy using this entity's current pose and slot overrides.
        bool BuildMeshPreviewProxy(SceneEntity entity, PrimitiveSceneProxy& proxy) const;
        // Borrowed for immediate use, until the next change to the entity or its pose.
        SkeletonPoseView GetSkeletonPose(SceneEntity entity) const;
        void Tick(float deltaSeconds);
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

        const MeshAssetInfo* FindMeshAsset(const std::string& key) const;
        std::vector<std::string> GetMeshAssetKeys() const;
        bool GetMeshBounds(const MeshComponent& mesh, glm::vec3& minimum, glm::vec3& maximum) const;
        bool GetEntityMeshBounds(SceneEntity entity, glm::vec3& minimum, glm::vec3& maximum) const;
        bool RaycastMeshes(const glm::vec3& origin, const glm::vec3& direction, float maxDistance, WorldRayHit& hit) const;
        bool ValidateLevelAssets(const EntityRegistry& candidate, std::string* error = nullptr) const;
        bool RegisterMeshAsset(const std::string& assetKey, const SceneAsset& asset, std::string* error = nullptr,
                               std::vector<std::string>* addedShaders = nullptr, std::vector<std::string>* addedResources = nullptr,
                               AssetLoadProgress* progress = nullptr);
        SceneAssets& GetAssets() { return sceneAssets; }
        const SceneAssets& GetAssets() const { return sceneAssets; }
        void DiscardUnusedShaderResource(const std::string& key);
        void DiscardUnusedModelTexture(const std::string& key);
        void DiscardUnusedShaderAsset(const std::string& key);
        bool ReplaceMeshAsset(const std::string& key, const SceneAsset& asset, std::string* error = nullptr);
        void DiscardUnusedMeshAsset(const std::string& key, bool discardDependencies = true);
        // Build a standalone model view with a default directional light.
        bool LoadModel(const std::string& key, const SceneAsset& asset, std::string* error = nullptr,
                       AssetLoadProgress* progress = nullptr);

    private:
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
            GeometryRef geometry;
            PendingVertexUpdates pendingUpload;
            std::uint64_t revision = 0;
        };
        // Game-side registration contains only the last submitted inputs and CPU animation state.
        struct PrimitiveRegistration
        {
            std::unique_ptr<PosedMesh> pose;
            const MeshAsset* meshAsset = nullptr;
            MeshComponent mesh;
            glm::mat4 localToWorld{1.f};
            std::uint64_t lastSeen = 0, poseRevision = 0;
            bool visible = false;
            uint64 poseBuffer = 0;
            double sampledParticleTime = 0.0;
            bool gpuEmitter = false;
            std::vector<uint64> sortedGroups, particleGroups;
        };
        using PrimitiveMap = std::map<SceneEntity, PrimitiveRegistration>;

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
        void DiscardUnusedModelShaderResources(const MeshAssetInfo& info);
        bool ValidateMeshInstance(const EntityRegistry& registry, SceneEntity entity, const MeshAsset& asset,
                                  std::string* error) const;
        struct SceneNode
        {
            TransformComponent local;
            SceneEntity parent = NullSceneEntity;
            glm::mat4 world{1.f};
            glm::quat rotation{1.f, 0.f, 0.f, 0.f};
            std::uint64_t visited = 0, resolved = 0, changed = 0;
            bool visible = false;
            std::unique_ptr<DirectionalLightComponent> directional;
            std::unique_ptr<PointLightComponent> point;
            std::unique_ptr<SpotLightComponent> spot;
            std::unique_ptr<PostProcessVolumeComponent> volume;
            bool HasLight() const { return directional || point || spot; }
        };
        void UpdateSceneNodes(bool& lightsDirty, bool& volumesDirty);
        void CollectLighting(SceneUpdateBatch& updates, const WorldEnvironmentSettings& settings);
        struct VolumeBounds
        {
            SceneEntity entity;
            glm::mat4 worldToLocal{1.f};
            glm::vec3 scale{1.f};
            float WeightAt(const PostProcessVolumeComponent& volume, const glm::vec3& camera) const;
        };
        void UpdatePostProcessVolumes();
        SceneUpdateBatch CollectSceneUpdates();
        void CollectParticleUpdates(SceneUpdateBatch& updates);
        void CollectPrimitiveUpdate(SceneUpdateBatch& updates, SceneEntity entity, PrimitiveRegistration& registration,
                                    const MeshAsset& asset, const MeshComponent& mesh, const glm::mat4& localToWorld,
                                    bool visible, PosedMesh* pose);
        void BuildMeshBatches(PrimitiveSceneProxy& proxy, const MeshAsset& asset, const MeshComponent& mesh,
                              const PosedMesh* pose, bool allowGpuParticles = true) const;
        void ClearPrimitives();

        std::string name;
        std::filesystem::path animationCacheDirectory;
        Level persistentLevel;
        SceneAssets sceneAssets;
        double worldTimeSeconds = 0.0;
        std::uint64_t collectionIndex = 0;
        bool renderResourcesDirty = true;
        std::unordered_map<SceneEntity, SceneNode> sceneNodes;
        mutable PrimitiveMap primitives;
        std::vector<VolumeBounds> postProcessVolumes;
        WorldEnvironmentSettings lastEnvironment;
        Scene scene;
    };
}
