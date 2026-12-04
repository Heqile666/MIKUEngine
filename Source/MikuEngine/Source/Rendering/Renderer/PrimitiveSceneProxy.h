#pragma once

#include "Rendering/Material/MaterialAlphaMode.h"
#include "Rendering/Material/SphereMapMode.h"
#include "Foundation/FundamentalTypes.h"
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <glm/glm.hpp>
#include <vector>

namespace MIKU
{
    class RenderGraphPersistentBuffer;
    class RenderGraphPersistentTexture;

    struct MeshBatch
    {
        RenderGraphPersistentBuffer* vertexBuffer = nullptr;
        RenderGraphPersistentTexture* baseColorTexture = nullptr;
        uint32 firstVertex = 0;
        uint32 vertexCount = 0;
        glm::vec4 baseColorFactor{1.0f};
        MaterialAlphaMode alphaMode = MaterialAlphaMode::Opaque;
        float alphaCutoff = 0.5f;
        bool doubleSided = true;
        glm::vec3 localCenter{0.0f};
        RenderBackendShaderHandle pixelShader;
        RenderGraphPersistentTexture* rampTexture = nullptr;
        RenderGraphPersistentTexture* sphereTexture = nullptr;
        SphereMapMode sphereMode = SphereMapMode::None;
        // Texture words are stable SRV indices; keep the views so the graph declares their reads.
        std::vector<uint32> surfaceParameterWords;
        std::vector<RenderGraphPersistentTexture*> surfaceParameterTextures;
    };

    // One registered entity can submit multiple mesh batches sharing a single world transform.
    struct PrimitiveSceneProxy
    {
        glm::mat4 localToWorld{1.0f};
        bool visible = true;
        std::vector<MeshBatch> meshBatches;
        glm::vec4 materialTint{1.0f};
    };
}
