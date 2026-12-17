#pragma once
#include "Rendering/RenderBackend/RenderBackendTypes.h"
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <vector>

namespace MIKU
{
    class RenderBackendCommandList;
    class RenderGraphResourceRegistry;
    struct ShaderArguments;

    // Pipeline selection and stage filtering finish before graph execution.
    struct MeshDrawCommand
    {
        RenderBackendGraphicsPipelineStateDescription pipeline{};
        RenderBackendShaderHandle pixelShader;
        RenderBackendShaderHandle vertexOverride{};
        uint32 instanceCount = 1;
        uint32 vertexCount = 0, drawIndex = 0, parameterOffset = 0;
        uint32 stencilReference = 0;
        int32 sortPriority = 0;
        float viewDepth = 0;
    };

    void SubmitMeshDrawCommands(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry,
                                const std::vector<MeshDrawCommand>& draws, const ShaderArguments& arguments,
                                RenderBackendShaderHandle vertexShader);
}
