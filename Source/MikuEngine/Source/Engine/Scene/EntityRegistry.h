#pragma once
#include "LightComponents.h"
#include "Rendering/Renderer/ShaderParameters.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cstdint>
#include "Foundation/Log/Log.h"
#include <string>
#include <map>
#include <type_traits>
#include <utility>
#include <vector>

namespace MIKU
{
    using SceneEntity = entt::entity;
    inline constexpr SceneEntity NullSceneEntity = entt::null;

    struct NameComponent { std::string name; };
    struct TransformComponent
    {
        glm::vec3 position{0.0f};
        glm::vec3 rotationDegrees{0.0f};
        glm::vec3 scale{1.0f};
        glm::mat4 LocalToWorld() const;
        glm::vec3 RotateDirection(const glm::vec3& direction) const;
    };
    struct HierarchyComponent { SceneEntity parent = NullSceneEntity; };
    // Keep tag addresses available through the registry's pointer-based component API.
    struct FolderComponent { static constexpr std::size_t page_size = ENTT_PACKED_PAGE; };
    struct VisibilityComponent { bool visible = true; };
    enum class MeshTextureChannel { BaseColor, ToonRamp, SphereMap };

    struct MeshMaterialOverride
    {
        std::string shaderAsset;
        glm::vec4 tint{1.f};
        bool visible = true;
        ShaderParameterValues shaderParameters;
        // Missing channels inherit the model. An empty asset key explicitly clears that channel.
        std::map<MeshTextureChannel, std::string> textures;
        bool IsDefault() const
        { return shaderAsset.empty() && tint == glm::vec4(1.f) && visible && shaderParameters.empty() && textures.empty(); }
    };

    struct MeshComponent
    {
        static constexpr std::uint32_t AllSections = UINT32_MAX;
        // Older scene documents may explicitly draw a single section.
        std::uint32_t sectionIndex = AllSections;
        // An empty key selects the startup mesh. Project asset keys use forward slashes relative to Content.
        std::string asset;
        glm::vec4 materialTint{1.0f};
        // A slot override wins over the whole-instance shader and the imported material, in that order.
        std::string shaderAsset;
        std::map<std::string, MeshMaterialOverride> materialOverrides;
        ShaderParameterValues shaderParameters;

        void SetModel(const std::string& key)
        {
            if (key != asset) { materialOverrides.clear(); }
            asset = key;
            sectionIndex = AllSections;
        }
    };
    struct StaticMeshComponent : MeshComponent {};
    struct SkeletalMeshComponent : MeshComponent
    {
        // Sparse local Euler offsets in degrees, relative to the imported reference pose.
        std::map<std::string, glm::vec3> boneRotations;
        std::string animationClip;
        bool animationLoop = true;
        bool animationAutoPlay = false;
    };
    using MeshRendererComponent = StaticMeshComponent;  // Previous public name.

    bool IsValidMeshAssetKey(const std::string& key);
    bool IsValidShaderAssetKey(const std::string& key);
    bool IsValidAnimationAssetKey(const std::string& key);
    struct CameraComponent
    {
        float verticalFovDegrees = 35.0f;
        float nearClip = 0.01f;
        float farClip = 100.0f;
        bool HasValidProjection() const;
    };
    struct DirectionalLightComponent
    {
        glm::vec3 direction{-0.4f, 0.8f, 0.6f};
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        // Shading stores the direction toward the sun. Its rays travel the other way.
        glm::vec3 LocalRay() const { return -direction; }
    };
    struct SceneCameraPose
    {
        glm::vec3 position, forward, up;
        float verticalFovDegrees, nearClip, farClip;
    };

    class EntityRegistry
    {
    public:
        SceneEntity CreateEntity(std::string name = "Entity");
        bool DestroyEntity(SceneEntity entity);
        MeshComponent* GetMesh(SceneEntity entity);
        const MeshComponent* GetMesh(SceneEntity entity) const;
        void SetMeshType(SceneEntity entity, bool skeletal);
        SceneEntity GetParent(SceneEntity entity) const;
        bool SetParent(SceneEntity child, SceneEntity parent);
        glm::mat4 GetWorldTransform(SceneEntity entity) const;
        glm::quat GetWorldRotation(SceneEntity entity) const;
        bool AimWorldDirection(SceneEntity entity, glm::vec3 localAxis, glm::vec3 worldDirection);
        bool TryGetLightAimRotation(SceneEntity entity, glm::quat& orientation) const;
        SceneEntity DuplicateEntity(SceneEntity source);
        std::vector<SceneEntity> CopyEntitiesTo(const std::vector<SceneEntity>& source, EntityRegistry& destination,
                                                bool appendCopySuffix = false) const;
        bool CloneTo(EntityRegistry& destination) const;
        bool IsValid(SceneEntity entity) const { return registry.valid(entity); }
        const std::vector<SceneEntity>& GetEntities() const { return entities; }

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
            if constexpr (std::is_same_v<T, CameraComponent>)
            {
                if (activeCamera == entity) { activeCamera = NullSceneEntity; }
            }
            return true;
        }

        SceneEntity GetActiveCamera() const { return activeCamera; }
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
        // Registration and display order remain stable when EnTT recycles an entity index.
        std::vector<SceneEntity> entities;
        SceneEntity activeCamera = NullSceneEntity;
    };
}
