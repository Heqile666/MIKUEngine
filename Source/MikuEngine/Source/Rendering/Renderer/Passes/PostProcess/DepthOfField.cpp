#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"
#include "Rendering/Renderer/View/SceneViewState.h"
#include <cmath>

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::AddFarDepthOfFieldPasses(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (!postProcess.farDepthOfField || postProcess.farDepthOfField->maxBlurRadius == 0) { return color; }
        const FarDepthOfFieldSettings& focus = *postProcess.farDepthOfField;
        if (!std::isfinite(focus.startDistance) || !std::isfinite(focus.endDistance) || !std::isfinite(focus.maxBlurRadius) ||
            !std::isfinite(focus.temporalWeight) || focus.temporalWeight < 0 || focus.temporalWeight > 0.99f ||
            focus.startDistance < 0 || focus.endDistance <= focus.startDistance || focus.maxBlurRadius < 0 || focus.maxBlurRadius > 128)
        { valid = Log::Error("Invalid far depth-of-field settings"); return color; }

        const uint32 width = view.renderWidth, height = view.renderHeight;
        const uint32 halfWidth = (width + 1) / 2, halfHeight = (height + 1) / 2;
        const bool highPrecision = view.GetScene()->GetEnvironment().HighPrecisionColor();
        const RenderBackendTextureFormat hdrFormat = highPrecision
            ? RenderBackendTextureFormat::R16G16B16A16Float : RenderBackendTextureFormat::R11G11B10Float;
        const RenderGraphTextureHandle coc = CreateScreenPassTarget(graph, "DofCircleOfConfusion", width, height, RenderBackendTextureFormat::R16Float);
        const RenderGraphTextureHandle halfCoc = CreateScreenPassTarget(graph, "DofHalfCircleOfConfusion", halfWidth, halfHeight, RenderBackendTextureFormat::R16Float);
        const RenderGraphTextureHandle halfColor = CreateScreenPassTarget(graph, "DofHalfColor", halfWidth, halfHeight, hdrFormat);
        const RenderGraphTextureHandle real = CreateScreenPassTarget(graph, "DofComplexReal", halfWidth, halfHeight, RenderBackendTextureFormat::R16G16B16A16Float);
        const RenderGraphTextureHandle imaginary = CreateScreenPassTarget(graph, "DofComplexImaginary", halfWidth, halfHeight, RenderBackendTextureFormat::R16G16B16A16Float);
        const RenderGraphTextureHandle blurred = CreateScreenPassTarget(graph, "DofFarColor", halfWidth, halfHeight, hdrFormat);
        const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "DofSceneColor", width, height, hdrFormat);

        SceneShader::ScreenPassConstants constants{};
        constants.parameters = {focus.startDistance, focus.endDistance, 0, focus.maxBlurRadius};
        DepthOfFieldHistory* history = view.GetViewState() && focus.temporalWeight > 0
            ? &view.GetViewState()->PrepareDepthOfField(view, postProcess) : nullptr;
        const RenderGraphTextureHandle historyColor = history && history->valid
            ? graph.ImportExternalTexture(history->color, "DofHistoryColor") : RenderGraphTextureHandle{};
        const RenderGraphTextureHandle historyCoc = history && history->valid
            ? graph.ImportExternalTexture(history->circleOfConfusion, "DofHistoryCoC") : RenderGraphTextureHandle{};
        const bool seedPackedHistory = history && !history->valid && focus.stabilizePackedHistory && !highPrecision;
        constants.tint = {history && history->valid ? 1.0f : 0.0f, focus.temporalWeight, seedPackedHistory ? 1.0f : 0.0f, 0};
        const glm::mat4& projection = view.GetProjectionMatrix();
        if (projection[2][3] == 0)
        {
            constants.direction = {-1.0f / projection[2][2], projection[3][2] / projection[2][2]};
            constants.parameters.z = 1;
        }
        else { constants.direction = {1.0f / projection[3][2], projection[2][2] / projection[3][2]}; }
        constants.inverseSize = {1.0f / width, 1.0f / height};
        AddScreenPass(graph, "DepthOfField::CircleOfConfusion", ShaderID::DofCircleOfConfusionPS,
            ScreenPassInputs{}.Depth(textures.depthStencil), coc, width, height, constants);
        AddScreenPassMrt(graph, "DepthOfField::Prefilter", ShaderID::DofPrefilterPS,
            ScreenPassInputs{}.Color(color).Coc(coc).HistoryColor(historyColor).HistoryCoc(historyCoc), {halfCoc, halfColor}, halfWidth, halfHeight, constants);
        if (history)
        {
            graph.ExportTextureDeferred(halfColor, &history->color);
            graph.ExportTextureDeferred(halfCoc, &history->circleOfConfusion);
        }
        constants.inverseSize = {1.0f / halfWidth, 1.0f / halfHeight};
        AddScreenPassMrt(graph, "DepthOfField::FarBlurHorizontal", ShaderID::DofFarHorizontalPS,
            ScreenPassInputs{}.Color(halfColor).Coc(halfCoc), {real, imaginary}, halfWidth, halfHeight, constants);
        AddScreenPass(graph, "DepthOfField::FarBlurVertical", ShaderID::DofFarVerticalPS,
            ScreenPassInputs{}.Coc(halfCoc).Real(real).Imaginary(imaginary), blurred, halfWidth, halfHeight, constants);
        constants.inverseSize = {1.0f / width, 1.0f / height};
        AddScreenPass(graph, "DepthOfField::Recombine", ShaderID::DofCompositePS,
            ScreenPassInputs{}.Color(color).Coc(coc).Blurred(blurred), output, width, height, constants);
        return output;
    }
}
