#pragma once
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/Animation/AnimationClip.h"
#include "Rendering/Renderer/Mesh/MeshVertexRange.h"
#include <map>

namespace MIKU
{
    // Immutable object-space geometry and hierarchy shared by instances of the same rig.
    struct MeshSkinning
    {
        struct Bounds { glm::vec3 minimum, maximum; };
        using VertexBlock = MeshVertexRange;
        struct JointTransform
        {
            float position[3][4], normal[3][3];
            glm::quat rotation{1.f, 0.f, 0.f, 0.f};
        };
        static constexpr std::uint32_t VerticesPerBlock = 256;
        MeshSkeleton skeleton;
        std::vector<std::uint32_t> evaluationOrder;
        std::vector<SceneVertex> bindVertices;
        std::vector<SkinInfluences> influences;
        std::vector<std::shared_ptr<const SkinCornerMap>> sourceCorners;
        std::vector<SphericalDeform> sphericalDeforms;
        std::vector<VertexBlock> blocks;
        std::vector<std::vector<std::uint32_t>> blocksByJoint;
        struct BlockMorph
        {
            std::size_t target;
            std::vector<MorphDelta> deltas;
        };
        std::vector<std::string> morphNames;
        std::vector<std::vector<BlockMorph>> morphsByBlock;
        std::vector<glm::mat4> referenceGlobals;
        std::vector<JointTransform> referenceTransforms;
        std::vector<SceneVertex> referenceVertices;
        std::vector<Bounds> referenceBounds;

        bool Initialize(const SceneAsset& asset, std::string* error);
        bool MorphOffsets(std::size_t index, const std::vector<float>& weights,
                          glm::vec3 (&offsets)[VerticesPerBlock]) const;
        void Deform(const std::map<std::string, glm::vec3>& rotations, std::vector<SceneVertex>& output) const;
        // Output and bounds correspond to previous; a fresh instance starts on the shared reference pose.
        void UpdatePose(const std::map<std::string, glm::vec3>& previous, const std::map<std::string, glm::vec3>& next,
                        std::vector<SceneVertex>& output, std::vector<Bounds>& bounds,
                        std::vector<std::uint32_t>& changedBlocks) const;
        std::vector<BonePose> ComposePose(const std::vector<BonePose>& sampled,
                                          const std::map<std::string, glm::vec3>& adjustments,
                                          bool constraintsBaked = false) const;
        // Forward kinematics only. Simulation substeps do not touch vertex data.
        void ComputeGlobals(const std::vector<BonePose>& local, std::vector<glm::mat4>& globals) const;
        void UpdateLocalPose(const std::vector<BonePose>& previous, const std::vector<BonePose>& next,
                             std::vector<SceneVertex>& output, std::vector<Bounds>& bounds,
                             std::vector<std::uint32_t>& changedBlocks, std::vector<glm::mat4>* modelTransforms = nullptr,
                             const std::vector<float>& previousMorphs = {}, const std::vector<float>& nextMorphs = {},
                             const std::vector<std::uint32_t>* restoreBlocks = nullptr) const;
        struct SectionRange
        {
            std::uint32_t first, count;
            float physicsWeight = 0.f;
        };
        // Re-skin only these disjoint sections and mix their final render corners with the solved pose.
        // Returns the dirty blocks; the caller commits bounds and upload state after all overrides.
        std::vector<std::uint32_t> OverwriteVertices(const std::vector<BonePose>& local, const std::vector<float>& morphs,
                                                     std::vector<SectionRange> ranges, std::vector<SceneVertex>& vertices,
                                                     std::vector<glm::mat4>& globals) const;
        Bounds GetBounds(std::uint32_t first, std::uint32_t count, const std::vector<SceneVertex>& vertices,
                         const std::vector<Bounds>& blockBounds) const;
    };
}
