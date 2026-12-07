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

    struct SurfaceTextureBinding
    {
        uint32 byteOffset;
        RenderGraphPersistentTexture* texture;
    };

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
        // Numeric values are packed by layout. Renderer resolves texture references when building draws.
        std::vector<uint32> surfaceParameterWords;
        std::vector<SurfaceTextureBinding> surfaceParameterTextures;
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
