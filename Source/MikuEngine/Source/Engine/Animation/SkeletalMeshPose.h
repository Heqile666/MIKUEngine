#pragma once
#include "Engine/AssetManagement/MeshAsset.h"
#include "Rendering/Renderer/Mesh/MeshVertexRange.h"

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
        std::shared_ptr<const CompiledAnimation> sampledClip;
        AnimationSampler sampler;
        float sampleTime = 0.f;
        std::vector<SceneVertex> vertices;
        std::vector<MeshSkinning::Bounds> blockBounds;
        std::vector<std::pair<glm::vec3, glm::vec3>> sectionBounds;
        GeometryRef geometry;
        PendingVertexUpdates pendingUpload;
        std::uint64_t revision = 0;

        // Resolve joint names only when a component changes its bindings.
        std::map<std::string, std::string> boneRotationInputs;
        std::map<std::string, std::string> bonePositionInputs;
        struct JointInput { std::size_t joint; bool position; };
        std::vector<JointInput> inputJoints;
        std::vector<std::pair<std::string, glm::vec4>> primitiveVectors;
        std::uint64_t inputLayout = 0;
        bool UpdateBoneInputs(const SkeletalMeshComponent& owner, bool poseChanged);
    };
}
