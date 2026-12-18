#include "mikupch.h"
#include "MeshDrawCommand.h"
#include "Rendering/Renderer/Resources/ShaderArguments.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"

namespace MIKU
{
    void SubmitMeshDrawCommands(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry,
                                const std::vector<MeshDrawCommand>& draws, const ShaderArguments& arguments,
                                RenderBackendShaderHandle vertexShader, RenderGraphBufferHandle indirect,
                                size_t first, size_t end)
    {
        for (size_t i = first; i < end && i < draws.size(); ++i)
        {
            const MeshDrawCommand& draw = draws[i];
            if (draw.pipeline.depthStencilState.stencilTestEnable) { commands.SetStencilReference(draw.stencilReference); }
            const auto shader = draw.vertexOverride ? draw.vertexOverride : vertexShader;
            const auto constants = arguments.Resolve(registry, draw.drawIndex, draw.parameterOffset, draw.vertexParameterOffset);
            if (draw.argumentIndex != UINT32_MAX)
            {
                commands.DrawIndirect(shader, draw.pixelShader, draw.pipeline, constants, registry.GetRenderBackendBufferHandle(indirect),
                                      draw.argumentIndex * sizeof(RenderBackendDrawIndirectArguments), 1, RenderBackendPrimitiveTopology::TriangleList);
                continue;
            }
            commands.Draw(shader, draw.pixelShader, draw.pipeline, constants, draw.vertexCount, draw.instanceCount,
                          0, 0, RenderBackendPrimitiveTopology::TriangleList);
        }
    }
}
