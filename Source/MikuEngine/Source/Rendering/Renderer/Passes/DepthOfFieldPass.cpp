#include "mikupch.h"
#include "PostProcessing.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/SceneViewState.h"
#include <cmath>

namespace MIKU
{
    RenderGraphTextureHandle AddFarDepthOfFieldPasses(SceneRenderContext& context, RenderGraphTextureHandle color)
    {
        if (!context.settings.farDepthOfField || context.settings.farDepthOfField->maxBlurRadius == 0) { return color; }
        const FarDepthOfFieldSettings& focus = *context.settings.farDepthOfField;
        if (!std::isfinite(focus.startDistance) || !std::isfinite(focus.endDistance) || !std::isfinite(focus.maxBlurRadius) ||
            !std::isfinite(focus.temporalWeight) || focus.temporalWeight < 0 || focus.temporalWeight > 0.99f ||
            focus.startDistance < 0 || focus.endDistance <= focus.startDistance || focus.maxBlurRadius < 0 || focus.maxBlurRadius > 128)
        { context.valid = Log::Error("Invalid far depth-of-field settings"); return color; }

        const uint32 width = context.view.displayWidth, height = context.view.displayHeight;
        const uint32 halfWidth = (width + 1) / 2, halfHeight = (height + 1) / 2;
        const RenderBackendTextureFormat hdrFormat = context.settings.highPrecisionColor
            ? RenderBackendTextureFormat::R16G16B16A16Float : RenderBackendTextureFormat::R11G11B10Float;
        const RenderGraphTextureHandle coc = CreateScreenPassTarget(context, "DofCircleOfConfusion", width, height, RenderBackendTextureFormat::R16Float);
        const RenderGraphTextureHandle halfCoc = CreateScreenPassTarget(context, "DofHalfCircleOfConfusion", halfWidth, halfHeight, RenderBackendTextureFormat::R16Float);
        const RenderGraphTextureHandle halfColor = CreateScreenPassTarget(context, "DofHalfColor", halfWidth, halfHeight, hdrFormat);
        const RenderGraphTextureHandle real = CreateScreenPassTarget(context, "DofComplexReal", halfWidth, halfHeight, RenderBackendTextureFormat::R16G16B16A16Float);
        const RenderGraphTextureHandle imaginary = CreateScreenPassTarget(context, "DofComplexImaginary", halfWidth, halfHeight, RenderBackendTextureFormat::R16G16B16A16Float);
        const RenderGraphTextureHandle blurred = CreateScreenPassTarget(context, "DofFarColor", halfWidth, halfHeight, hdrFormat);
        const RenderGraphTextureHandle output = CreateScreenPassTarget(context, "DofSceneColor", width, height, hdrFormat);

        SceneShader::ScreenPassConstants constants{};
        constants.parameters = {focus.startDistance, focus.endDistance, 0, focus.maxBlurRadius};
        DepthOfFieldHistory* history = context.view.GetViewState() && focus.temporalWeight > 0
            ? &context.view.GetViewState()->PrepareDepthOfField(context.view, context.settings) : nullptr;
        const RenderGraphTextureHandle historyColor = history && history->valid
            ? context.graph.ImportExternalTexture(history->color, "DofHistoryColor") : RenderGraphTextureHandle{};
        const RenderGraphTextureHandle historyCoc = history && history->valid
            ? context.graph.ImportExternalTexture(history->circleOfConfusion, "DofHistoryCoC") : RenderGraphTextureHandle{};
        constants.tint = {history && history->valid ? 1.0f : 0.0f, focus.temporalWeight, 0, 0};
        const glm::mat4& projection = context.view.GetProjectionMatrix();
        if (projection[2][3] == 0)
        {
            constants.direction = {-1.0f / projection[2][2], projection[3][2] / projection[2][2]};
            constants.parameters.z = 1;
        }
        else { constants.direction = {1.0f / projection[3][2], projection[2][2] / projection[3][2]}; }
        constants.inverseSize = {1.0f / width, 1.0f / height};
        AddScreenPass(context, "DepthOfFieldCoC", ShaderID::DofCircleOfConfusionPS,
            {RenderGraphTextureHandle{}, context.textures.depthStencil, {}, {}}, coc, width, height, constants);
        AddScreenPassMrt(context, "DepthOfFieldPrefilter", ShaderID::DofPrefilterPS,
            {color, coc, historyColor, historyCoc}, {halfCoc, halfColor}, halfWidth, halfHeight, constants);
        if (history)
        {
            context.graph.ExportTextureDeferred(halfColor, &history->color);
            context.graph.ExportTextureDeferred(halfCoc, &history->circleOfConfusion);
        }
        constants.inverseSize = {1.0f / halfWidth, 1.0f / halfHeight};
        AddScreenPassMrt(context, "DepthOfFieldFarHorizontal", ShaderID::DofFarHorizontalPS,
            {halfColor, halfCoc, {}, {}}, {real, imaginary}, halfWidth, halfHeight, constants);
        AddScreenPass(context, "DepthOfFieldFarVertical", ShaderID::DofFarVerticalPS,
            {halfCoc, real, imaginary, {}}, blurred, halfWidth, halfHeight, constants);
        constants.inverseSize = {1.0f / width, 1.0f / height};
        AddScreenPass(context, "DepthOfFieldComposite", ShaderID::DofCompositePS,
            {color, coc, blurred, {}}, output, width, height, constants);
        return output;
    }
}
