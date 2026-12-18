#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"
#include "Rendering/Renderer/View/SceneViewState.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include <cmath>

namespace MIKU
{
    bool SceneRenderer::AddTemporalAAMotionPasses(RenderGraph& graph, ScreenPassInputs& inputs,
        SceneShader::ScreenPassConstants& constants, RenderGraphTextureHandle& dilatedVelocity)
    {
        using Data = SceneShader::ScreenPassConstants;
        using Format = RenderBackendTextureFormat;
        using Access = RenderGraphParameters::Access;
        const uint32 w = view.renderWidth, h = view.renderHeight;
        const auto& projection = view.GetUnjitteredProjectionMatrix();
        constants.motionSize = {float(w), float(h), 1.f / w, 1.f / h};
        constants.motionProjection = {projection[2][2], projection[3][2], constants.tint.x, 0.f};
        auto target = [&](const char* name, Format format) {
            auto desc = RenderBackendTextureDesc::CreateTexture2D(w, h, 1, format);
            desc.flags = RenderBackendTextureCreateFlags::UnorderedAccess | RenderBackendTextureCreateFlags::ShaderResource;
            return graph.CreateTexture(desc, name);
        };
        auto dispatch = [&](const char* eventName, ShaderID id, RenderGraphParameters&& parameters,
                            RenderGraphBufferHandle camera = {}) {
            const auto shader = shaders.GetOrLoadShader(id);
            if (!shader) { return false; }
            ShaderArguments args;
            args.view = camera;
            args.pass = graph.CreateParameterBuffer(std::move(parameters), "TemporalMotionConstants", sizeof(Data));
            graph.AddPass(eventName, RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
                args.Declare(builder);
                return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    commands.Dispatch(shader, args.Resolve(registry), (w + 7) / 8, (h + 7) / 8, 1);
                };
            });
            return graph.IsValid();
        };

        // Votes accumulate in the previous input grid. Keep its nearest depth
        // and coverage in separate integer textures so the grid may have any size.
        const auto votes = target("MotionVotes", Format::R32Uint);
        const auto nearest = target("MotionDepth", Format::R32Uint);
        RenderGraphParameters clear;
        clear.Append(constants);
        clear.Bind(offsetof(Data, motionVotesIndex), votes, Access::UAV, 0);
        clear.Bind(offsetof(Data, motionDepthIndex), nearest, Access::UAV, 0);
        if (!dispatch("TemporalAA::ClearMotion", ShaderID::TemporalMotionClearCS, std::move(clear))) { return false; }

        dilatedVelocity = target("DilatedVelocity", Format::R16G16Unorm);
        const auto depth = target("DilatedDepth", Format::R16Float);
        RenderGraphBufferHandle camera;
        if (const auto& transform = view.GetViewState()->GetClipToPreviousClip())
        {
            RenderGraphParameters matrix;
            matrix.Append(*transform);
            camera = graph.CreateParameterBuffer(std::move(matrix), "ClipToPreviousClip", sizeof(glm::mat4));
        }
        RenderGraphParameters dilate;
        constants.velocityIndex = UINT32_MAX;
        dilate.Append(constants);
        dilate.Bind(offsetof(Data, depthIndex), textures.depthStencil);
        if (textures.velocity) { dilate.Bind(offsetof(Data, velocityIndex), textures.velocity); }
        dilate.Bind(offsetof(Data, dilatedVelocityIndex), dilatedVelocity, Access::UAV, 0);
        dilate.Bind(offsetof(Data, dilatedDepthIndex), depth, Access::UAV, 0);
        dilate.Bind(offsetof(Data, motionVotesIndex), votes, Access::ReadWriteUAV, 0);
        dilate.Bind(offsetof(Data, motionDepthIndex), nearest, Access::ReadWriteUAV, 0);
        if (!dispatch("TemporalAA::DilateVelocity", ShaderID::TemporalMotionDilateCS, std::move(dilate), camera)) { return false; }

        inputs.motion = target("TemporalMotion", Format::R16G16B16A16Unorm);
        RenderGraphParameters resolve;
        resolve.Append(constants);
        resolve.Bind(offsetof(Data, dilatedVelocityIndex), dilatedVelocity);
        resolve.Bind(offsetof(Data, dilatedDepthIndex), depth);
        resolve.Bind(offsetof(Data, motionVotesIndex), votes);
        resolve.Bind(offsetof(Data, motionDepthIndex), nearest);
        resolve.Bind(offsetof(Data, motionIndex), inputs.motion, Access::UAV, 0);
        return dispatch("TemporalAA::ResolveMotion", ShaderID::TemporalMotionResolveCS, std::move(resolve));
    }

    RenderGraphTextureHandle SceneRenderer::AddTemporalAAPasses(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (!postProcess.antiAliasing || !postProcess.temporalAA || !view.GetViewState()) { return color; }
        const TemporalAASettings& settings = *postProcess.temporalAA;
        if (!std::isfinite(settings.historyWeight) || settings.historyWeight < 0 || settings.historyWeight > 0.99f ||
            !std::isfinite(settings.varianceGamma) || settings.varianceGamma < 0.5f || settings.varianceGamma > 4 ||
            !std::isfinite(settings.depthThreshold) || settings.depthThreshold < 0 || settings.depthThreshold > 1 ||
            settings.sampleCount < 2 || settings.sampleCount > 64)
        { valid = Log::Error("Invalid temporal anti-aliasing settings"); return color; }

        TemporalAAHistory& history = view.GetViewState()->PrepareTemporalAA();
        const RenderGraphTextureHandle previous = history.valid
            ? graph.ImportExternalTexture(history.color, "TemporalAAHistory") : RenderGraphTextureHandle{};
        const uint32 width = view.displayWidth, height = view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "TemporalSceneColor", width, height,
            RenderBackendTextureFormat::R16G16B16A16Float);
        SceneShader::ScreenPassConstants constants{};
        constants.inverseSize = {1.0f / width, 1.0f / height};
        constants.parameters = {settings.historyWeight, settings.varianceGamma, history.valid ? 1.0f : 0.0f, settings.depthThreshold};
        const bool upscale = view.renderWidth != width || view.renderHeight != height;
        constants.direction = view.sampleOffset;
        ScreenPassInputs inputs;
        inputs.Color(color).Depth(textures.depthStencil).HistoryColor(previous);
        if (upscale)
        {
            const auto& projection = view.GetUnjitteredProjectionMatrix();
            constants.tint.x = 1.f / (view.renderWidth * std::abs(projection[0][0]));
            const auto confidence = CreateScreenPassTarget(graph, "TemporalConfidence", width, height,
                RenderBackendTextureFormat::R8Unorm);
            if (history.valid && history.confidence)
            {
                inputs.historyConfidence = graph.ImportExternalTexture(history.confidence, "TemporalHistoryConfidence");
            }
            else { constants.parameters.z = 0; }
            // All rejection and edge decisions live on the shading grid. Only the
            // history resolve below needs to run at display resolution.
            using Data = SceneShader::ScreenPassConstants;
            using Format = RenderBackendTextureFormat;
            const auto reject = shaders.GetOrLoadShader(ShaderID::TemporalRejectionCS);
            if (!reject) { valid = false; return color; }
            const uint32 w = view.renderWidth, h = view.renderHeight;
            auto intermediate = [&](const char* name, Format format) {
                auto desc = RenderBackendTextureDesc::CreateTexture2D(w, h, 1, format);
                desc.flags = RenderBackendTextureCreateFlags::UnorderedAccess | RenderBackendTextureCreateFlags::ShaderResource;
                return graph.CreateTexture(desc, name);
            };
            inputs.rejection = intermediate("TemporalRejection", Format::R8G8B8A8Unorm);
            const auto guide = intermediate("TemporalGuide", Format::R10G10B10A2Unorm);
            const auto luma = intermediate("TemporalLuma", Format::R8Unorm);
            if (!history.guide) { constants.parameters.z = 0; }
            constants.tint.y = float(view.GetViewState()->GetFrameIndex());
            const float ratio = float(w) / width;
            const float contribution = (1 - settings.historyWeight) * ratio * ratio;
            constants.tint.z = contribution / (1 + contribution);
            RenderGraphTextureHandle dilatedVelocity;
            constants.motionIndex = UINT32_MAX;
            if ((textures.velocity || view.GetViewState()->GetClipToPreviousClip()) && constants.parameters.z != 0 &&
                !AddTemporalAAMotionPasses(graph, inputs, constants, dilatedVelocity))
            { valid = false; return color; }
            RenderGraphParameters block;
            block.Append(constants);
            if (inputs.motion)
            {
                block.Bind(offsetof(Data, motionIndex), inputs.motion);
                block.Bind(offsetof(Data, dilatedVelocityIndex), dilatedVelocity);
            }
            block.Bind(offsetof(Data, colorIndex), color);
            block.Bind(offsetof(Data, depthIndex), textures.depthStencil);
            if (constants.parameters.z != 0)
            {
                block.Bind(offsetof(Data, historyColorIndex), previous);
                block.Bind(offsetof(Data, guideIndex), graph.ImportExternalTexture(history.guide, "PreviousTemporalGuide"));
            }
            using Access = RenderGraphParameters::Access;
            block.Bind(offsetof(Data, outputIndex), guide, Access::UAV, 0);
            block.Bind(offsetof(Data, rejectionIndex), inputs.rejection, Access::UAV, 0);
            block.Bind(offsetof(Data, lumaIndex), luma, Access::UAV, 0);
            ShaderArguments args;
            args.pass = graph.CreateParameterBuffer(std::move(block), "TemporalRejectionConstants", sizeof(Data));
            graph.AddPass("TemporalAA::RejectShading", RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
                args.Declare(builder);
                return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    commands.Dispatch(reject, args.Resolve(registry), (w + 29) / 30, (h + 29) / 30, 1);
                };
            });
            graph.ExportTextureDeferred(guide, &history.guide);

            inputs.spatialOffset = CreateScreenPassTarget(graph, "TemporalSpatialAA", w, h, Format::R8G8Unorm);
            ScreenPassInputs edge;
            edge.Color(luma);
            edge.rejection = inputs.rejection;
            AddScreenPass(graph, "TemporalAA::SpatialAA", ShaderID::TemporalSpatialPS, edge, inputs.spatialOffset, w, h, constants);
            AddScreenPassMrt(graph, "TemporalAA::Upscale", ShaderID::TemporalUpscalePS, inputs,
                {output, confidence}, width, height, constants);
            graph.ExportTextureDeferred(confidence, &history.confidence);
        }
        else
        {
            AddScreenPass(graph, "TemporalAA", ShaderID::TemporalAntiAliasingPS,
                inputs, output, width, height, constants);
        }
        graph.ExportTextureDeferred(output, &history.color);
        return output;
    }
}
