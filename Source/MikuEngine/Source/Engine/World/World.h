#pragma once
#include "Engine/Animation/ClothCollision.h"
#include "Engine/AssetManagement/AssetManager.h"
#include "Engine/Audio/AudioDevice.h"
#include "EntityRegistry.h"
#include "Level.h"
#include "Rendering/Renderer/Scene/Scene.h"
#include <initializer_list>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <unordered_map>

namespace MIKU
{
    struct SkeletalMeshPose;
    struct SecondaryMotionInstance;
    struct GarmentStatus;
    struct HairStatus;
    struct SectionPhysicsProfile;

    struct PoseStats
    {
        size_t dirtyBlocks = 0, uploadBytes = 0;
        double skinMs = 0;
    };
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
        // The same post-cloth, model-space corners used by picking and rendering.
        const std::vector<SceneVertex>* vertices = nullptr;
        const std::vector<ClothContactPoint>* clothContacts = nullptr;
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
        Level& GetPersistentLevel() { return registry.persistentLevel; }
        const Level& GetPersistentLevel() const { return registry.persistentLevel; }
        Level* GetLevel(LevelId id) { return registry.LoadedLevel(id); }
        const Level* GetLevel(LevelId id) const { return registry.GetLevel(id); }
        const std::vector<LevelStreaming>& GetStreamingLevels() const { return registry.GetStreamingLevels(); }
        const WorldSettings& GetWorldSettings() const { return registry.GetWorldSettings(); }
        EntityRegistry& GetEntityRegistry() { return registry; }
        const EntityRegistry& GetEntityRegistry() const { return registry; }
        bool SetCurrentLevel(LevelId id) { return registry.SetCurrentLevel(id); }
        using PrepareLevelAssets = std::function<bool(EntityRegistry&)>;
        bool OpenMap(const std::filesystem::path& file, const std::filesystem::path& contentRoot,
                     std::string* error = nullptr, const PrepareLevelAssets& prepare = {}, bool recovery = false);
        bool SaveWorld(const std::filesystem::path& file, const std::filesystem::path& contentRoot,
                       std::string* error = nullptr, bool recovery = false);
        bool AddStreamingLevel(LevelStreaming entry, const std::filesystem::path& contentRoot,
                               std::string* error = nullptr, const PrepareLevelAssets& prepare = {});
        bool LoadStreamLevel(LevelId id, const std::filesystem::path& contentRoot, std::string* error = nullptr,
                             const PrepareLevelAssets& prepare = {});
        bool UnloadStreamLevel(LevelId id, std::string* error = nullptr);
        bool RemoveStreamingLevel(LevelId id, std::string* error = nullptr);
        bool SetLevelVisible(LevelId id, bool visible, std::string* error = nullptr);
        bool SetLevelAlwaysLoaded(LevelId id, bool alwaysLoaded, std::string* error = nullptr);
        bool SetLevelVolumes(LevelId id, const std::vector<LevelStreamingVolume>& volumes, std::string* error = nullptr);
        bool MoveEntitiesToLevel(const std::vector<SceneEntity>& entities, LevelId id, std::string* error = nullptr)
        { return registry.MoveEntitiesToLevel(entities, id, error); }
        bool UpdateLevelStreaming(const glm::vec3& viewpoint, const std::filesystem::path& contentRoot,
                                  std::string* error = nullptr, const PrepareLevelAssets& prepare = {});
        void PreviewLevelStreaming(const glm::vec3& viewpoint);
        void EndLevelStreamingPreview();
        bool ReplacePersistentLevel(EntityRegistry replacement, std::string* error = nullptr);
        void NewMap();
        // Flush component changes explicitly. Looking up the scene never mutates it.
        const Scene& SyncScene();
        // View construction uses the last explicit world sync. Each camera gets independent resolved settings.
        PostProcessSettings ResolvePostProcess(const glm::vec3& camera) const;
        SceneViewFamily BuildViewFamily(std::initializer_list<SceneViewDescription> views) const;
        const Scene& GetScene() const;
        float GetWorldTimeSeconds() const { return static_cast<float>(worldTimeSeconds); }
        // Last synchronized proxy, borrowed until the next scene update.
        const PrimitiveSceneProxy* FindPrimitiveSceneProxy(SceneEntity entity) const;
        // Populate a single model-space proxy using this entity's current pose and slot overrides.
        bool BuildMeshPreviewProxy(SceneEntity entity, PrimitiveSceneProxy& proxy) const;
        // Borrowed for immediate use, until the next change to the entity or its pose.
        SceneEntity GetPoseSource(SceneEntity entity) const;
        SkeletonPoseView GetSkeletonPose(SceneEntity entity) const;
        PoseStats GetPoseStats(SceneEntity entity) const;
        const SecondaryMotionDebug* GetSecondaryMotionDebug(SceneEntity entity, std::uint32_t section = MeshComponent::AllSections) const;
        void ResetSecondaryMotion(SceneEntity entity, std::uint32_t section = MeshComponent::AllSections);
        GarmentStatus GetGarmentStatus(SceneEntity entity, std::uint32_t section = MeshComponent::AllSections) const;
        HairStatus GetHairStatus(SceneEntity entity, std::uint32_t section = MeshComponent::AllSections) const;
        const SectionPhysicsProfile* GetSectionPhysicsProfile(SceneEntity entity, std::uint32_t section = MeshComponent::AllSections) const;
        bool BakeGarment(SceneEntity entity, std::string& error, std::uint32_t section = MeshComponent::AllSections);
        void CancelGarmentBake(SceneEntity entity, std::uint32_t section = MeshComponent::AllSections);
        // The primary view selects one quality per pose source before Tick. Previews reuse it.
        void SetMotionView(std::optional<glm::vec3> position) { motionView = position; }
        void Tick(float deltaSeconds);
        void SetAudioContentRoot(const std::filesystem::path& contentRoot);
        std::vector<std::string> GetAudioAssetKeys() const;
        const AudioLibrary* GetAudioLibrary(SceneEntity entity, std::string* error = nullptr);
        bool PlayAudio(SceneEntity entity, std::string* error = nullptr);
        void PauseAudio(SceneEntity entity);
        void StopAudio(SceneEntity entity);
        AudioPlayback GetAudioPlayback(SceneEntity entity) const;
        void UpdateAudio();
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

        bool GetMeshBounds(const MeshComponent& mesh, glm::vec3& minimum, glm::vec3& maximum) const;
        bool GetEntityMeshBounds(SceneEntity entity, glm::vec3& minimum, glm::vec3& maximum) const;
        bool RaycastMeshes(const glm::vec3& origin, const glm::vec3& direction, float maxDistance, WorldRayHit& hit) const;
        // Snap to the nearest corner of the first visible triangle under the cursor.
        bool FindNearestVertex(const glm::vec3& origin, const glm::vec3& direction, float maxDistance,
                               const std::vector<SceneEntity>& excluded, glm::vec3& point) const;
        bool ValidateLevelAssets(const EntityRegistry& candidate, std::string* error = nullptr) const;
        AssetManager& GetAssetManager() { return assetManager; }
        const AssetManager& GetAssetManager() const { return assetManager; }
        void DiscardUnusedShaderResource(const std::string& key);
        void DiscardUnusedShaderAsset(const std::string& key);
        bool ReplaceMeshAsset(const std::string& key, const SceneAsset& asset, std::string* error = nullptr);
        void DiscardUnusedMaterial(const std::string& key);
        void DiscardUnusedMeshAsset(const std::string& key, bool discardDependencies = true);
        // Build a standalone model view with a default directional light.
        bool LoadModel(const std::string& key, const SceneAsset& asset, std::string* error = nullptr,
                       AssetLoadProgress* progress = nullptr);

    private:
        void BindRegistry();
        void BindAudioSources();
        void RemoveAudioSource(entt::registry&, SceneEntity entity);
        std::filesystem::path audioContentRoot;
        std::map<std::string, AudioLibrary> audioLibraries;
        std::map<SceneEntity, AudioSourceComponent> audioSources;
        AudioDevice audioDevice;

        struct AnimationPlayer
        {
            std::string meshKey, clipKey;
            std::shared_ptr<const CompiledAnimation> clip;
            bool preview = false, playing = false;
            float seconds = 0.f;
            std::optional<bool> previewLoop;
            float tickStart = 0.f;
            bool advanced = false;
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

        mutable std::map<SceneEntity, std::unique_ptr<SkeletalMeshPose>> poses;
        // Inherited sections share one state. Each edited surface and its outline share a local state.
        using MotionInstances = std::map<std::uint32_t, std::unique_ptr<SecondaryMotionInstance>>;
        mutable std::map<SceneEntity, MotionInstances> secondaryMotion;
        SecondaryMotionInstance* FindMotion(SceneEntity entity, const SkeletalMeshComponent& component,
                                            std::uint32_t section) const;
        SecondaryMotionInstance& BindMotion(SceneEntity entity, const SkeletalMeshComponent& component,
                                          const MeshAsset& asset, const AnimationPlayer* player, std::uint32_t section) const;
        SecondaryMotionInstance* GarmentSource(SceneEntity entity, std::uint32_t section) const;
        void SeekMotion(SceneEntity entity);
        std::uint64_t motionRevision = 0;
        std::optional<glm::vec3> motionView;
        void AdvanceSecondaryMotion(float deltaSeconds);
        void RemoveSkeletalMesh(entt::registry&, SceneEntity entity);
        const SecondaryMotionInstance* GetMotionPose(SceneEntity source, const SkeletalMeshComponent& component,
                                                    const AnimationPlayer* player, std::uint32_t section) const;
        SkeletalMeshPose* GetPose(SceneEntity entity, const MeshAsset& asset) const;
        bool GetBounds(const MeshComponent& mesh, const MeshAsset& asset, const SkeletalMeshPose* pose,
                       const ParticleEmitterComponent* emitter, glm::vec3& minimum, glm::vec3& maximum) const;
        void DiscardUnusedModelShaderResources(const MeshAssetInfo& info);
        bool ValidateMeshInstance(const EntityRegistry& registry, SceneEntity entity, const MeshAsset& asset,
                                  std::string* error) const;
        bool TraceMeshes(const glm::vec3& origin, const glm::vec3& direction, float maxDistance, WorldRayHit& hit,
                         const std::vector<SceneEntity>* excluded, glm::vec3* nearestVertex) const;

        std::string name;
        std::filesystem::path animationCacheDirectory, mapPath;
        EntityRegistry registry;
        void ReleaseLevelEntities(LevelStreaming& entry);
        AssetManager assetManager;
        Scene scene;

        // Game-side component snapshots used to build incremental updates for the renderer.
        struct PrimitiveRegistration
        {
            const MeshAsset* meshAsset = nullptr;
            MeshComponent mesh;
            std::unique_ptr<ParticleEmitterComponent> emitter;
            glm::mat4 localToWorld{1.f};
            std::uint64_t lastSeen = 0, poseRevision = 0, poseInputLayout = 0, motionEpoch = 0;
            bool visible = false;
            uint64 poseBuffer = 0;
            double sampledParticleTime = 0.0;
            bool gpuEmitter = false;
            std::vector<uint64> sortedGroups, particleGroups;
        };
        using PrimitiveMap = std::map<SceneEntity, PrimitiveRegistration>;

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

        struct VolumeBounds
        {
            SceneEntity entity;
            glm::mat4 worldToLocal{1.f};
            glm::vec3 scale{1.f};
            float WeightAt(const PostProcessVolumeComponent& volume, const glm::vec3& camera) const;
        };

        void UpdateSceneNodes(bool& lightsDirty, bool& volumesDirty);
        void CollectLighting(SceneUpdateBatch& updates, const WorldEnvironmentSettings& settings);
        void UpdatePostProcessVolumes();
        SceneUpdateBatch CollectSceneUpdates();
        void CollectParticleUpdates(SceneUpdateBatch& updates);
        void CollectPrimitiveUpdate(SceneUpdateBatch& updates, SceneEntity entity, PrimitiveRegistration& registration,
                                    const MeshAsset& asset, const MeshComponent& mesh, const glm::mat4& localToWorld,
                                    bool visible, SkeletalMeshPose* pose);
        void BuildMeshBatches(PrimitiveSceneProxy& proxy, const MeshAsset& asset, const MeshComponent& mesh,
                              const SkeletalMeshPose* pose, const ParticleEmitterComponent* emitter,
                              bool allowGpuParticles = true) const;
        bool UploadPose(SkeletalMeshPose& pose) const;

        double worldTimeSeconds = 0.0;
        std::uint64_t collectionIndex = 0;
        bool renderResourcesDirty = true;
        std::unordered_map<SceneEntity, SceneNode> sceneNodes;
        PrimitiveMap primitives;
        std::vector<VolumeBounds> postProcessVolumes;
        WorldEnvironmentSettings lastEnvironment;
    };
}
