#pragma once

#include "Engine/Components/Components.h"
#include "LevelStreaming.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Foundation/Log/Log.h"
#include <glm/gtc/quaternion.hpp>
#include <type_traits>
#include <utility>
#include <vector>

namespace MIKU
{
    // Map loading and copying restore authored local transforms. Outliner edits keep the world pose.
    enum class AttachmentRule { KeepRelative, KeepWorld };

    class EntityRegistry
    {
    public:
        SceneEntity CreateEntity(std::string name = "Entity") { return CreateEntityInLevel(currentLevel, std::move(name)); }
        SceneEntity CreateEntityInLevel(LevelId id, std::string name);
        const std::vector<LevelStreaming>& GetStreamingLevels() const { return streamingLevels; }
        const LevelStreaming* FindStreamingLevel(LevelId id) const;
        const Level* GetLevel(LevelId id) const;
        LevelId GetLevelId(SceneEntity entity) const;
        LevelId GetCurrentLevelId() const { return currentLevel; }
        bool SetCurrentLevel(LevelId id);
        bool IsLevelVisible(LevelId id) const;
        bool IsVisible(SceneEntity entity) const;
        void SetMapMetadata(std::string data) { persistentLevel.userData = std::move(data); }
        bool IsWorldRegistry() const { return liveWorld; }
        // Import into a single world-wide EnTT namespace. File-local IDs never escape the source.
        bool AddLevelReference(LevelStreaming entry, const EntityRegistry* source, std::string* error);
        bool LoadLevelEntities(LevelId id, const EntityRegistry& source, std::string* error);
        bool MoveEntitiesToLevel(const std::vector<SceneEntity>& selection, LevelId target, std::string* error);
        bool DestroyEntity(SceneEntity entity);
        MeshComponent* GetMesh(SceneEntity entity);
        const MeshComponent* GetMesh(SceneEntity entity) const;
        void SetMeshType(SceneEntity entity, bool skeletal);
        SceneEntity GetParent(SceneEntity entity) const;
        bool SetParent(SceneEntity child, SceneEntity parent, AttachmentRule rule = AttachmentRule::KeepRelative);
        glm::mat4 GetWorldTransform(SceneEntity entity) const;
        glm::quat GetWorldRotation(SceneEntity entity) const;
        bool AimWorldDirection(SceneEntity entity, glm::vec3 localAxis, glm::vec3 worldDirection);
        bool TryGetLightAimRotation(SceneEntity entity, glm::quat& orientation) const;
        SceneEntity DuplicateEntity(SceneEntity source);
        std::vector<SceneEntity> CopyEntitiesTo(const std::vector<SceneEntity>& source, EntityRegistry& destination,
                                                bool appendCopySuffix = false) const;
        bool CloneTo(EntityRegistry& destination) const;
        // One inventory for copying and diffing persisted components. Attachment links are
        // handled separately because duplication remaps their entity IDs.
        template<class Visitor>
        static void VisitComponentTypes(Visitor visit)
        {
            visit(static_cast<NameComponent*>(nullptr));
            visit(static_cast<TransformComponent*>(nullptr));
            visit(static_cast<VisibilityComponent*>(nullptr));
            visit(static_cast<StaticMeshComponent*>(nullptr));
            visit(static_cast<SkeletalMeshComponent*>(nullptr));
            visit(static_cast<ParticleEmitterComponent*>(nullptr));
            visit(static_cast<AudioSourceComponent*>(nullptr));
            visit(static_cast<WorldEnvironmentComponent*>(nullptr));
            visit(static_cast<PostProcessVolumeComponent*>(nullptr));
            visit(static_cast<CameraComponent*>(nullptr));
            visit(static_cast<DirectionalLightComponent*>(nullptr));
            visit(static_cast<PointLightComponent*>(nullptr));
            visit(static_cast<SpotLightComponent*>(nullptr));
            visit(static_cast<FolderComponent*>(nullptr));
        }
        bool HasSameEntities(const EntityRegistry& other) const;
        bool IsValid(SceneEntity entity) const { return registry.valid(entity); }
        const std::vector<SceneEntity>& GetEntities() const { return entities; }
        const WorldSettings& GetWorldSettings() const { return persistentLevel.settings; }
        SceneEntity GetActiveEnvironment() const;
        const WorldEnvironmentSettings& GetRenderSettings() const;

        template<class T> T* TryGet(SceneEntity entity)
        {
            return IsValid(entity) ? registry.try_get<T>(entity) : nullptr;
        }
        template<class T> const T* TryGet(SceneEntity entity) const
        {
            return IsValid(entity) ? registry.try_get<T>(entity) : nullptr;
        }
        template<class T, class... Args> T& Add(SceneEntity entity, Args&&... args)
        {
            MIKU_CORE_ASSERT(IsValid(entity), "Add requires a live scene entity");
            if constexpr (std::is_same_v<T, StaticMeshComponent> || std::is_same_v<T, SkeletalMeshComponent>)
            {
                if constexpr (sizeof...(Args) == 0)
                {
                    SetMeshType(entity, std::is_same_v<T, SkeletalMeshComponent>);
                    return registry.get<T>(entity);
                }
                using Other = std::conditional_t<std::is_same_v<T, StaticMeshComponent>, SkeletalMeshComponent, StaticMeshComponent>;
                T& component = registry.get_or_emplace<T>(entity, std::forward<Args>(args)...);
                registry.remove<Other>(entity);
                return component;
            }
            return registry.get_or_emplace<T>(entity, std::forward<Args>(args)...);
        }
        // Use when the handle may have expired, for example after an editor selection changes.
        template<class T, class... Args> T* TryAdd(SceneEntity entity, Args&&... args)
        {
            if (!IsValid(entity))
            {
                MIKU_CORE_ERROR("Cannot add a component to an expired entity");
                return nullptr;
            }
            return &Add<T>(entity, std::forward<Args>(args)...);
        }
        template<class T> bool Remove(SceneEntity entity)
        {
            if constexpr (std::is_same_v<T, NameComponent> || std::is_same_v<T, TransformComponent> ||
                          std::is_same_v<T, VisibilityComponent>)
            {
                return false;
            }
            if (!IsValid(entity) || !registry.remove<T>(entity)) { return false; }
            if constexpr (std::is_same_v<T, StaticMeshComponent> || std::is_same_v<T, SkeletalMeshComponent>)
            {
                registry.remove<ParticleEmitterComponent>(entity);
            }
            if constexpr (std::is_same_v<T, CameraComponent>)
            {
                ClearCamera(entity);
            }
            return true;
        }

        SceneEntity GetActiveCamera() const { return persistentLevel.settings.activeCamera; }
        bool SetActiveCamera(SceneEntity entity);
        bool TryGetCameraPose(SceneEntity entity, SceneCameraPose& pose) const;
        bool TryGetActiveCamera(SceneCameraPose& pose) const;

    private:
        template<class T> void CopyComponent(SceneEntity source, EntityRegistry& destination, SceneEntity target) const
        {
            if (const T* component = TryGet<T>(source))
            {
                T value(*component);
                destination.registry.emplace_or_replace<T>(target, std::move(value));
            }
        }
        void CopyComponents(SceneEntity source, EntityRegistry& destination, SceneEntity target) const;
        entt::registry registry;
        entt::entt_traits<SceneEntity>::version_type initialVersion = 0;
        void ReleaseEntity(SceneEntity entity);
        // Registration and display order remain stable when EnTT recycles an entity index.
        std::vector<SceneEntity> entities;
        friend class World;
        struct Membership { LevelId level; };
        bool liveWorld = false;
        void ClearCamera(SceneEntity entity);
        void UnloadLevel(LevelStreaming& entry);
        LevelStreaming* StreamingLevel(LevelId id);
        Level* LoadedLevel(LevelId id);
        void RebuildEntityOrder();
        std::optional<glm::vec3> previewViewpoint;
        Level persistentLevel;
        std::vector<LevelStreaming> streamingLevels;
        LevelId currentLevel = PersistentLevelId, nextLevel = 1;
    };
}
