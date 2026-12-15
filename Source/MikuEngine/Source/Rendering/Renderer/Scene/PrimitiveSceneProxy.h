#pragma once
#include "Rendering/Renderer/Scene/OcclusionCapsule.h"

#include "Rendering/Renderer/Mesh/MeshBatch.h"

namespace MIKU
{
    // Batches share the component transform and optional instance transforms.
    struct PrimitiveSceneProxy
    {
        glm::mat4 localToWorld{1.0f};
        bool visible = true;
        std::vector<MeshBatch> meshBatches;
        glm::vec4 meshTint{1.0f};
        bool castsShadow = true;
        std::vector<OcclusionCapsule> occlusionCapsules;
        bool isSky = false;
        std::vector<glm::mat4> instances;

        size_t InstanceCount() const { return instances.empty() ? 1 : instances.size(); }
        glm::mat4 InstanceToWorld(size_t index) const
        { return instances.empty() ? localToWorld : localToWorld * instances[index]; }
    };
}
