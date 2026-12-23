#pragma once
#include "Rendering/Renderer/Scene/OcclusionCapsule.h"
#include "Engine/AssetManagement/MeshSlot.h"
#include "Engine/Animation/SecondaryMotion.h"

#include "LightComponents.h"
#include "Engine/Components/WorldEnvironmentSettings.h"
#include "Engine/Components/PostProcessSettings.h"
#include "Engine/Components/ParticleEmitterComponent.h"
#include "Engine/Components/AudioSourceComponent.h"
#include "Rendering/Shader/ShaderParameters.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace MIKU
{
    using SceneEntity = entt::entity;
    inline constexpr SceneEntity NullSceneEntity = entt::null;

    struct NameComponent
    {
        std::string name;
        bool operator==(const NameComponent& other) const { return name == other.name; }
    };
    // Local to the parent entity, or world space when no parent is set.
    struct TransformComponent
    {
        glm::vec3 position{0.0f};
        glm::vec3 rotationDegrees{0.0f};
        glm::vec3 scale{1.0f};
        bool operator==(const TransformComponent& other) const
        { return position == other.position && rotationDegrees == other.rotationDegrees && scale == other.scale; }
        glm::mat4 GetRelativeTransform() const;
        glm::vec3 RotateDirection(const glm::vec3& direction) const;
    };
    struct HierarchyComponent
    {
        SceneEntity parent = NullSceneEntity;
        bool operator==(const HierarchyComponent& other) const { return parent == other.parent; }
    };
    // Keep tag addresses available through the registry's pointer-based component API.
    struct FolderComponent
    {
        static constexpr std::size_t page_size = ENTT_PACKED_PAGE;
        bool operator==(const FolderComponent&) const { return true; }
    };
    struct VisibilityComponent
    {
        bool visible = true;
        bool operator==(const VisibilityComponent& other) const { return visible == other.visible; }
    };
    struct MeshInstance
    {
        TransformComponent transform;
        ShaderParameterValues customData;

        bool operator==(const MeshInstance& other) const
        {
            return transform.position == other.transform.position && transform.rotationDegrees == other.transform.rotationDegrees &&
                transform.scale == other.transform.scale && customData == other.customData;
        }
    };

    struct MeshAssetInfo;
    struct MeshAsset;

    struct MeshComponent
    {
        static constexpr std::uint32_t AllSections = UINT32_MAX;
        // Older scene documents may explicitly draw a single section.
        std::uint32_t sectionIndex = AllSections;
        // Meshes in a map always have a Content-relative key.
        std::string asset;
        glm::vec4 meshTint{1.0f};
        std::map<std::string, MeshSlotOverrides> slotOverrides;
        bool castsShadow = true;
        std::vector<OcclusionCapsule> occlusionCapsules;
        bool isSky = false;
        bool includeInSceneBounds = true;
        bool shadowOnly = false;
        ShaderParameterValues primitiveData;
        // Empty draws one implicit identity instance. Explicit instances share the mesh, shader bindings and pose.
        std::vector<MeshInstance> instances;
        size_t InstanceCount() const { return instances.empty() ? 1 : instances.size(); }

        bool UsesSlot(const MeshAssetInfo& info, size_t index) const;
        const MeshSlotOverrides* FindSectionOverride(const MeshAsset& model, size_t section) const;
        bool IsVisibleSection(const MeshAsset& model, size_t section, const MeshSlotOverrides* override) const;
        const MeshSlotOverrides* FindSlotOverride(const std::string& slot) const
        {
            const auto it = slotOverrides.find(slot);
            return it == slotOverrides.end() ? nullptr : &it->second;
        }

        bool SetSlotMaterial(const std::string& slot, const std::string& asset);
        // Parameter names belong to the selected program. Keep only the independent color edits.
        bool SetSlotShader(const std::string& slot, const std::string& key)
        {
            if (slot.empty()) { return false; }
            const auto it = slotOverrides.find(slot);
            if (it == slotOverrides.end() && key.empty()) { return false; }
            auto& entry = slotOverrides[slot];
            if (entry.shaderAsset == key) { return false; }
            entry.shaderAsset = key;
            entry.shaderParameters.clear();
            if (entry.IsDefault()) { slotOverrides.erase(slot); }
            return true;
        }

        bool operator==(const MeshComponent& other) const
        { return includeInSceneBounds == other.includeInSceneBounds && HasSameRenderState(other); }

        bool HasSameRenderState(const MeshComponent& other) const
        {
            return sectionIndex == other.sectionIndex && asset == other.asset && meshTint == other.meshTint &&
                slotOverrides == other.slotOverrides && primitiveData == other.primitiveData && instances == other.instances &&
                castsShadow == other.castsShadow && isSky == other.isSky && shadowOnly == other.shadowOnly &&
                occlusionCapsules == other.occlusionCapsules;
        }

        void SetModel(const std::string& key)
        {
            if (key != asset) { slotOverrides.clear(); }
            asset = key;
            sectionIndex = AllSections;
        }
    };
    struct StaticMeshComponent : MeshComponent {};

    struct SectionPhysicsSettings
    {
        SecondaryMotionSettings settings;
        std::uint32_t outline = MeshComponent::AllSections;
        bool operator==(const SectionPhysicsSettings& other) const
        { return outline == other.outline && settings == other.settings; }
    };

    struct SkeletalMeshComponent : MeshComponent
    {
        // Sparse local Euler offsets in degrees, relative to the imported reference pose.
        std::map<std::string, glm::vec3> boneRotations;
        // Float4 primitive input -> joint name. Rotations are bind-to-pose
        // quaternions. Positions are model-space points with w = 1.
        std::map<std::string, std::string> boneRotationInputs;
        std::map<std::string, std::string> bonePositionInputs;
        std::string animationClip;
        bool animationLoop = true;
        bool animationAutoPlay = false;
        // Attachments such as eye layers can share the parent rig's evaluated animation.
        bool followParentPose = false;
        // Existing maps supply shared defaults. An override owns a surface
        // and optionally its outline so both use the same solver settings.
        SecondaryMotionSettings secondaryMotion;
        std::map<std::uint32_t, SectionPhysicsSettings> sectionPhysics;
        std::uint32_t PhysicsSurface(std::uint32_t section) const
        {
            if (section != AllSections)
            {
                for (const auto& [surface, physics] : sectionPhysics)
                { if (physics.outline == section) { return surface; } }
            }
            return section;
        }
        const SecondaryMotionSettings& PhysicsSettings(std::uint32_t section) const
        {
            const auto it = sectionPhysics.find(PhysicsSurface(section));
            return it == sectionPhysics.end() ? secondaryMotion : it->second.settings;
        }

        // Mix the final deformation with authored skinning per draw section.
        // Missing weights are 1. Animation-only sections ignore but retain their weight.
        std::set<std::uint32_t> animationOnlySections;
        std::map<std::uint32_t, float> sectionMotionWeights;
        bool operator==(const SkeletalMeshComponent& other) const
        {
            return MeshComponent::operator==(other) && boneRotations == other.boneRotations &&
                   boneRotationInputs == other.boneRotationInputs && bonePositionInputs == other.bonePositionInputs &&
                   animationClip == other.animationClip && animationLoop == other.animationLoop &&
                   animationAutoPlay == other.animationAutoPlay && followParentPose == other.followParentPose &&
                   secondaryMotion == other.secondaryMotion && sectionPhysics == other.sectionPhysics &&
                   animationOnlySections == other.animationOnlySections &&
                   sectionMotionWeights == other.sectionMotionWeights;
        }
    };

    struct WorldEnvironmentComponent
    {
        WorldEnvironmentSettings settings;
        bool operator==(const WorldEnvironmentComponent& other) const { return settings == other.settings; }
    };

    struct PostProcessVolumeComponent
    {
        bool enabled = true;
        bool unbound = false;
        glm::vec3 halfExtent{5.f};
        float priority = 0.f;
        float blendRadius = 0.f;
        float blendWeight = 1.f;
        PostProcessSettings settings;
        bool operator==(const PostProcessVolumeComponent& other) const
        {
            return enabled == other.enabled && unbound == other.unbound && halfExtent == other.halfExtent &&
                   priority == other.priority && blendRadius == other.blendRadius &&
                   blendWeight == other.blendWeight && settings == other.settings;
        }
    };

    struct CameraComponent
    {
        float verticalFovDegrees = 35.0f;
        float nearClip = 0.01f;
        float farClip = 100.0f;
        glm::vec2 projectionOffset{0.0f};
        bool infiniteFarPlane = false;
        bool operator==(const CameraComponent& other) const
        {
            return verticalFovDegrees == other.verticalFovDegrees && nearClip == other.nearClip &&
                   farClip == other.farClip && projectionOffset == other.projectionOffset &&
                   infiniteFarPlane == other.infiniteFarPlane;
        }
        bool HasValidProjection() const;
    };
    struct SceneCameraPose
    {
        glm::vec3 position, forward, up;
        float verticalFovDegrees, nearClip, farClip;
        glm::vec2 projectionOffset{0.0f};
        bool infiniteFarPlane = false;
    };
}
