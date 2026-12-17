#include "mikupch.h"
#include "Rendering/Renderer/View/SceneDepth.h"
#include "ViewportEnvironment.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include <cstring>

namespace MIKU
{
    ViewportEnvironment::ViewportEnvironment(const SceneView& view, ShaderLibrary& shaders)
    {
        vertexShader = shaders.GetOrLoadShader(ShaderID::ViewportVS);
        studioShader = shaders.GetOrLoadShader(ShaderID::StudioPS);
        if (view.environment == SceneViewEnvironment::StudioWithGrid)
        { gridShader = shaders.GetOrLoadShader(ShaderID::GridPS); }
        const glm::mat4 matrices[]{view.GetWorldToClipMatrix(), glm::inverse(view.GetWorldToClipMatrix())};
        static_assert(sizeof(matrices) == sizeof(constants.data));
        std::memcpy(constants.data, matrices, sizeof(matrices));
    }

    void ViewportEnvironment::DrawBackground(RenderBackendCommandList& commands) const
    {
        commands.Draw(vertexShader, studioShader, {}, constants, 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
    }

    void ViewportEnvironment::DrawGrid(RenderBackendCommandList& commands) const
    {
        if (!gridShader) { return; }
        RenderBackendGraphicsPipelineStateDescription pipeline{};
        pipeline.depthStencilState.depthTestEnable = true;
        pipeline.depthStencilState.depthCompareFunction = SceneDepth::TestOrEqual;
        RenderBackendColorBlendAttachmentState& blend = pipeline.colorBlendState.targetBlends[0];
        blend.blendEnable = true;
        blend.srcColorBlendFactor = RenderBackendBlendFactor::SrcAlpha;
        blend.dstColorBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;
        blend.dstAlphaBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;
        commands.Draw(vertexShader, gridShader, pipeline, constants, 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
    }
}
