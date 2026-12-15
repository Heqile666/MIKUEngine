#include "mikupch.h"
#include "MeshDrawCommand.h"
#include "Rendering/Renderer/Resources/ShaderArguments.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"

namespace MIKU
{
    void SubmitMeshDrawCommands(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry,
                                const std::vector<MeshDrawCommand>& draws, const ShaderArguments& arguments,
                                RenderBackendShaderHandle vertexShader)
    {
        for (const auto& draw : draws)
        {
            if (draw.pipeline.depthStencilState.stencilTestEnable) { commands.SetStencilReference(draw.stencilReference); }
            const auto shader = draw.vertexOverride ? draw.vertexOverride : vertexShader;
            const auto constants = arguments.Resolve(registry, draw.drawIndex, draw.parameterOffset);
            commands.Draw(shader, draw.pixelShader, draw.pipeline, constants, draw.vertexCount, draw.instanceCount,
                          0, 0, RenderBackendPrimitiveTopology::TriangleList);
        }
    }
}
