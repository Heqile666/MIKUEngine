#pragma once
#include "Rendering/Material/MaterialAlphaMode.h"
#include "Rendering/Material/SphereMapMode.h"
#include "Rendering/Renderer/SceneVertex.h"
#include "Rendering/Material/ShaderParameters.h"
#include "Rendering/Material/SurfaceRenderState.h"
#include <filesystem>
#include <glm/glm.hpp>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    struct SkeletonAsset;

    struct SceneMaterial
    {
        std::string name;
        std::filesystem::path baseColor;
        bool outlineOnly = false;
        glm::vec4 baseColorFactor{1.0f};
        std::shared_ptr<const std::vector<std::uint8_t>> embeddedBaseColor;
        MaterialAlphaMode alphaMode = MaterialAlphaMode::Opaque;
        float alphaCutoff = 0.5f;
        bool doubleSided = true;
        // Imported material default, normalized to the owning project's Content.
        std::string defaultShader;
        std::filesystem::path rampTexture;
        std::filesystem::path sphereTexture;
        SphereMapMode sphereMode = SphereMapMode::None;
        ShaderParameterValues shaderParameters;
        SurfaceRenderState renderState;
    };

    struct SceneMeshSection
    {
        unsigned int firstVertex;
        unsigned int vertexCount;
        unsigned int material;
        std::string name;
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

    // CPU geometry and materials shared by the manifest and glTF importers.
    struct SceneAsset
    {
        std::vector<SceneVertex> vertices;
        // Optional float4 attributes, interleaved by vertex. No storage for meshes without them.
        std::uint32_t customAttributeCount = 0;
        std::vector<glm::vec4> customVertexAttributes;
        std::vector<SceneMeshSection> sections;
        std::vector<SceneMaterial> materials;
        glm::vec3 boundsMin;
        glm::vec3 boundsMax;

        std::string name;
        std::filesystem::path contentRoot;
        std::optional<MeshSkeleton> skeleton;
        std::string skeletonAsset;
        std::shared_ptr<const SkeletonAsset> sharedSkeleton;
        std::vector<SkinInfluences> skinWeights;
        std::vector<SphericalDeform> sphericalDeforms;

        static std::optional<SceneAsset> Load(const std::filesystem::path& manifestPath, std::string* error = nullptr);
        // Geometry-only access for source asset previews; material and attachment overrides belong to the manifest.
        static std::optional<SceneAsset> LoadFbxGeometry(const std::filesystem::path& file, std::string* error = nullptr);
    };

    // Read the source bind pose and glTF skin index before editing a shared skeleton reference.
    bool LoadGltfReferenceSkeleton(const std::filesystem::path& path, MeshSkeleton& mesh,
                                   std::size_t& skinIndex, std::string* error);
} // namespace MIKU
