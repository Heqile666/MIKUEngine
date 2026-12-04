#pragma once
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/Animation/AnimationClip.h"
#include "Rendering/Renderer/MeshVertexRange.h"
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
        std::vector<SphericalDeform> sphericalDeforms;
        std::vector<VertexBlock> blocks;
        std::vector<std::vector<std::uint32_t>> blocksByJoint;
        std::vector<glm::mat4> referenceGlobals;
        std::vector<JointTransform> referenceTransforms;
        std::vector<SceneVertex> referenceVertices;
        std::vector<Bounds> referenceBounds;

        bool Initialize(const SceneAsset& asset, std::string* error);
        void Deform(const std::map<std::string, glm::vec3>& rotations, std::vector<SceneVertex>& output) const;
        // Output and bounds correspond to previous; a fresh instance starts on the shared reference pose.
        void UpdatePose(const std::map<std::string, glm::vec3>& previous, const std::map<std::string, glm::vec3>& next,
                        std::vector<SceneVertex>& output, std::vector<Bounds>& bounds,
                        std::vector<std::uint32_t>& changedBlocks) const;
        std::vector<BonePose> ComposePose(const std::vector<BonePose>& sampled,
                                          const std::map<std::string, glm::vec3>& adjustments,
                                          bool constraintsBaked = false) const;
        void UpdateLocalPose(const std::vector<BonePose>& previous, const std::vector<BonePose>& next,
                             std::vector<SceneVertex>& output, std::vector<Bounds>& bounds,
                             std::vector<std::uint32_t>& changedBlocks, std::vector<glm::mat4>* modelTransforms = nullptr) const;
        Bounds GetBounds(std::uint32_t first, std::uint32_t count, const std::vector<SceneVertex>& vertices,
                         const std::vector<Bounds>& blockBounds) const;
    };

    // A pose may be evaluated several times by picking or bounds queries before it reaches the renderer.
    class PendingSkinUpload
    {
    public:
        void Include(const std::vector<std::uint32_t>& sortedBlocks);
        std::vector<MeshVertexRange> GetRanges(const std::vector<MeshVertexRange>& blocks) const;
        bool Empty() const { return pending.empty(); }
        void Clear() { pending.clear(); }

    private:
        std::vector<std::uint32_t> pending;
    };
}
