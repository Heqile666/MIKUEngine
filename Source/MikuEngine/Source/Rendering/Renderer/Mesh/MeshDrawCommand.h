#pragma once
#include "Rendering/RenderBackend/RenderBackendTypes.h"
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include "Rendering/SurfaceState.h"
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
        uint32 argumentIndex = UINT32_MAX;
        uint32 vertexCount = 0, drawIndex = 0;
        uint32 parameterOffset = UINT32_MAX, vertexParameterOffset = 0;
        uint32 stencilReference = 0;
        int32 sortPriority = 0, prepassPriority = 0;
        float viewDepth = 0;
        SurfacePass surfacePass = SurfacePass::Default;
        bool sampleSceneColor = false;
        bool independentTranslucency = false;
    };

    void SubmitMeshDrawCommands(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry,
                                const std::vector<MeshDrawCommand>& draws, const ShaderArguments& arguments,
                                RenderBackendShaderHandle vertexShader, RenderGraphBufferHandle indirect,
                                size_t first = 0, size_t end = SIZE_MAX);
}
