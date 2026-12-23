#pragma once
#include <array>
#include "ClothCollision.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "ChainDynamics.h"
#include "Rendering/Renderer/Mesh/MeshVertexRange.h"
#include <map>

namespace MIKU
{
    struct SkeletalMeshComponent;

    struct SkeletalMeshPose
    {
        const MeshAsset* asset = nullptr;
        std::map<std::string, glm::vec3> rotations;
        std::vector<BonePose> localPose;
        std::vector<float> morphWeights;
        std::vector<glm::mat4> modelTransforms;
        std::vector<glm::mat4> animationTransforms; // Populated only when a section overrides the solved pose.
        std::shared_ptr<const CompiledAnimation> sampledClip;
        AnimationSampler sampler;
        float sampleTime = 0.f;
        // Effective mix after applying the component's animation-only overrides.
        std::map<std::uint32_t, float> sectionMotionWeights;
        // Only explicit section overrides require a second skinning target. Reuse
        // it across all local solvers, keeping just their draw inputs and revisions.
        std::unique_ptr<SkeletalMeshPose> sectionScratch;
        std::map<std::uint32_t, std::vector<glm::mat4>> sectionTransforms;
        std::map<std::uint32_t, std::array<std::uint64_t, 3>> sectionRevisions;
        std::vector<SceneVertex> vertices;
        std::vector<MeshSkinning::Bounds> blockBounds;
        // Restore base skinning before the next cloth, tissue, or section override.
        std::vector<std::uint32_t> clothBlocks;
        std::vector<std::uint32_t> collisionDebugOwners;
        std::vector<ClothContactPoint> clothContacts;
        ChainDynamics chains;
        double chainTime = 0.;
        std::vector<std::pair<glm::vec3, glm::vec3>> sectionBounds;
        GeometryRef geometry;
        PendingVertexUpdates pendingUpload;
        std::uint64_t revision = 0;
        std::uint64_t motionRevision = 0, motionEpoch = 0;
        std::uint64_t garmentRevision = 0;
        std::uint64_t hairRevision = 0;
        std::size_t dirtyBlocks = 0, uploadBytes = 0;
        double skinMs = 0;

        // Resolve joint names only when a component changes its bindings.
        std::map<std::string, std::string> boneRotationInputs;
        std::map<std::string, std::string> bonePositionInputs;
        struct JointInput { std::size_t joint; bool position; };
        std::vector<JointInput> inputJoints;
        using PrimitiveVectors = std::vector<std::pair<std::string, glm::vec4>>;
        PrimitiveVectors primitiveVectors;
        std::map<std::uint32_t, PrimitiveVectors> sectionPrimitiveVectors;
        const auto& PrimitiveVectorsForSection(std::uint32_t section) const
        {
            const auto it = sectionPrimitiveVectors.find(section);
            return it == sectionPrimitiveVectors.end() ? primitiveVectors : it->second;
        }
        std::uint64_t inputLayout = 0;
        bool UpdateBoneInputs(const SkeletalMeshComponent& owner, bool poseChanged);
        void CommitVertexOverrides(std::vector<std::uint32_t>& changed, std::vector<std::uint32_t>& dirty);
    };
}
