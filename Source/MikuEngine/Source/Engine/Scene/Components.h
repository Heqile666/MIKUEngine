#pragma once

#include "LightComponents.h"
#include "Rendering/Material/ShaderParameters.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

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

        bool castsShadow = true;
        bool isSky = false;
        bool includeInSceneBounds = true;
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

    struct CameraComponent
    {
        float verticalFovDegrees = 35.0f;
        float nearClip = 0.01f;
        float farClip = 100.0f;
        glm::vec2 projectionOffset{0.0f};
        bool HasValidProjection() const;
    };
    struct SceneCameraPose
    {
        glm::vec3 position, forward, up;
        float verticalFovDegrees, nearClip, farClip;
        glm::vec2 projectionOffset{0.0f};
    };
}
