#pragma once
#include "Engine/AssetManagement/MeshAsset.h"
#include "Rendering/Renderer/Mesh/MeshVertexRange.h"

namespace MIKU
{
    struct SkeletalMeshPose
    {
        const MeshAsset* asset = nullptr;
        std::map<std::string, glm::vec3> rotations;
        std::vector<BonePose> localPose;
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
    };
}
