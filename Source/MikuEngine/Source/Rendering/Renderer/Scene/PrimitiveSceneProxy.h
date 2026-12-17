#pragma once
#include "Rendering/Renderer/Scene/OcclusionCapsule.h"
#include "ParticleEmitterProxy.h"
#include <optional>

#include "Rendering/Renderer/Mesh/MeshBatch.h"

namespace MIKU
{
    // Numeric, fixed-layout changes preserve the resource bindings and draw order of a registered primitive.
    struct InstanceFrame
    {
        std::vector<glm::mat4> transforms;
        std::string vectorName;
        std::vector<glm::vec4> values;
    };

    // Batches share the component transform and optional instance transforms.
    struct PrimitiveSceneProxy
    {
        glm::mat4 localToWorld{1.0f};
        bool visible = true;
        std::vector<MeshBatch> meshBatches;
        glm::vec4 meshTint{1.0f};
        bool castsShadow = true;
        bool shadowOnly = false;
        std::vector<OcclusionCapsule> occlusionCapsules;
        bool isSky = false;
        bool cameraFacing = false;
        bool preserveParticleOrder = false;
        // GPU emitters keep just their source instances. The graph expands these independently per view.
        std::optional<ParticleEmitterProxy> gpuEmitter;
        std::vector<glm::mat4> instances;

        // Assigned on registration. Replacing a proxy invalidates only its own motion history.
        uint64 registration = 0, poseRevision = 0;

        size_t InstanceCount() const { return instances.empty() ? 1 : instances.size(); }
        size_t DrawInstanceCapacity() const
        { return InstanceCount() * (gpuEmitter ? gpuEmitter->motion.particlesPerSource : 1u); }
        bool SupportsGpuParticles() const;
        glm::mat4 InstanceToWorld(size_t index) const
        { return instances.empty() ? localToWorld : localToWorld * instances[index]; }
        glm::mat4 InstanceForView(size_t index, const glm::mat3& viewToWorld) const
        {
            if (!cameraFacing || instances.empty()) { return InstanceToWorld(index); }
            // Keep the attachment and source positions in world space. Apply sprite roll and scale in the view plane.
            const auto& local = instances[index];
            glm::mat4 result(viewToWorld * glm::mat3(local));
            for (int axis = 0; axis < 3; ++axis) { result[axis] *= glm::length(glm::vec3(localToWorld[axis])); }
            result[3] = localToWorld * local[3];
            return result;
        }
        void ApplyInstanceFrame(InstanceFrame&& frame)
        {
            if (frame.transforms.size() != InstanceCount() || frame.values.size() != frame.transforms.size()) { return; }
            instances = std::move(frame.transforms);
            for (auto& batch : meshBatches) { batch.UpdateInstanceVectors(frame.vectorName, frame.values); }
        }
    };
}
