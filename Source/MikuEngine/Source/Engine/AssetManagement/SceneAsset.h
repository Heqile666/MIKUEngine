#pragma once
#include "MeshSlot.h"
#include "Rendering/Renderer/Mesh/SceneVertex.h"
#include "Rendering/Shader/ShaderParameters.h"
#include "Rendering/SurfaceState.h"
#include <filesystem>
#include <glm/glm.hpp>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    struct SkeletonAsset;

    // One tightly packed value per expanded corner of this section.
    struct MeshAttribute
    {
        std::uint32_t components = 0;
        std::vector<float> values;
    };

    // Keep the source point for every emitted corner. An outline may use a different
    // triangle order while sharing the node, POSITION accessor and skin.
    struct SkinCornerMap
    {
        std::uint32_t node, position;
        std::vector<std::uint32_t> indices;
    };

    struct SceneMeshSection
    {
        unsigned int firstVertex;
        unsigned int vertexCount;
        unsigned int slotIndex;
        std::string name;
        std::map<std::string, MeshAttribute> attributes;
        std::shared_ptr<const SkinCornerMap> sourceCorners;
    };

    struct MeshBone
    {
        std::string name;
        std::int32_t parent = -1;
        glm::mat4 localBind{1.f};
        glm::mat4 inverseBind{1.f};
    };

    struct SingleLinkIK
    {
        std::uint32_t joint, effector, target;
    };

    struct MeshSkeleton
    {
        std::vector<MeshBone> bones;
        std::vector<SingleLinkIK> singleLinkIK;
    };

    struct SkinInfluences
    {
        glm::uvec4 joints{0};
        glm::vec4 weights{0.f};
        std::uint32_t sphericalDeform = UINT32_MAX;
    };

    // MMD spherical deformation uses two joint weights and three mesh-space pivot points.
    struct SphericalDeform
    {
        glm::vec3 center, anchor0, anchor1;
    };

    // Bind-space offsets indexed by the final triangle corners, before skinning.
    struct MorphDelta
    {
        std::uint32_t vertex;
        glm::vec3 position;
    };

    struct MorphTarget
    {
        std::string name;
        std::vector<MorphDelta> deltas;
    };

    // CPU geometry and materials shared by the manifest and glTF importers.
    struct SceneAsset
    {
        std::vector<SceneVertex> vertices;
        std::vector<SceneMeshSection> sections;
        std::vector<MeshSlot> slots;
        glm::vec3 boundsMin;
        glm::vec3 boundsMax;

        std::string name;
        std::filesystem::path contentRoot;
        std::optional<MeshSkeleton> skeleton;
        std::string skeletonAsset;
        std::shared_ptr<const SkeletonAsset> sharedSkeleton;
        std::vector<SkinInfluences> skinWeights;
        std::vector<SphericalDeform> sphericalDeforms;
        std::vector<MorphTarget> morphTargets;

        static std::optional<SceneAsset> Load(const std::filesystem::path& manifestPath, std::string* error = nullptr);
        // Geometry-only access for source asset previews; material and attachment overrides belong to the manifest.
        static std::optional<SceneAsset> LoadFbxGeometry(const std::filesystem::path& file, std::string* error = nullptr);
    };

    // Read the source bind pose and glTF skin index before editing a shared skeleton reference.
    bool LoadGltfReferenceSkeleton(const std::filesystem::path& path, MeshSkeleton& mesh,
                                   std::size_t& skinIndex, std::string* error);
} // namespace MIKU
