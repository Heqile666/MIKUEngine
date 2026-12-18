#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/Resources/RenderResources.h"

namespace MIKU
{
    template<size_t OutputCount>
    static void SubmitScreenPass(RenderGraph& graph, const char* name, const ShaderArguments& arguments,
        RenderBackendShaderHandle vertex, RenderBackendShaderHandle pixel,
        const std::array<RenderGraphTextureHandle, OutputCount>& outputs, uint32 width, uint32 height,
        RenderBackendGraphicsPipelineStateDescription pipeline = {},
        RenderBackendRenderPassLoadOperation load = RenderBackendRenderPassLoadOperation::Discard)
    {
        graph.AddPass(name, RenderGraphPassFlags::Graphics, [=](RenderGraphBuilder& builder) {
            arguments.Declare(builder);
            builder.SetRenderArea(0, 0, width, height);
            for (uint32 index = 0; index < OutputCount; ++index)
            { builder.SetRenderTargetBinding(index, outputs[index], load, RenderBackendRenderPassStoreOperation::Store); }
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                commands.Draw(vertex, pixel, pipeline, arguments.Resolve(registry), 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
            };
        });
    }

    bool SceneRenderer::AddScreenPass(RenderGraph& graph, const char* name, const ShaderBindings& bindings,
        const ScenePassInputs& inputs, RenderGraphTextureHandle output, ScreenPassEntry passEntry)
    {
        if (!bindings.shader || !output) { return Log::Error("Missing screen-pass shader or output"); }
        const auto& entry = passEntry == ScreenPassEntry::AmbientOcclusion ? bindings.shader->ambientOcclusion :
                            passEntry == ScreenPassEntry::ScreenFog ? bindings.shader->screenFog :
                            passEntry == ScreenPassEntry::LightWrapSetup ? bindings.shader->lightWrapSetup :
                            passEntry == ScreenPassEntry::LightWrapComposite ? bindings.shader->lightWrapComposite :
                            passEntry == ScreenPassEntry::LocalExposure ? bindings.shader->localExposure :
                            passEntry == ScreenPassEntry::ColorGrading ? bindings.shader->colorGrading : bindings.shader->primary;
        const auto vertexShader = shaders.GetOrLoadShader(ShaderID::ScreenSurfaceVS);
        if (!entry || !entry->GetHandle() || !vertexShader) { return Log::Error("Missing screen-pass entry"); }

        ShaderArguments args;
        RenderGraphParameters block;
        uint32 offset = 0;
        if (!AppendShaderParameters(graph, bindings, block, offset, &entry->GetUsage())) { return false; }
        if (!block.words.empty()) { args.parameters = graph.CreateParameterBuffer(std::move(block), "ScreenParameters"); }
        const bool displayPass = bindings.shader->target == ShaderTarget::PostProcess &&
            passEntry != ScreenPassEntry::ScreenFog && passEntry != ScreenPassEntry::LightWrapSetup && passEntry != ScreenPassEntry::LightWrapComposite &&
            (view.renderWidth != view.displayWidth || view.renderHeight != view.displayHeight);
        args.view = displayPass ? BuildViewUniforms(graph, view, &shadows, nullptr, ViewUniformPass::Display) : meshDraws->GetViewUniforms();
        ScenePassInputs scene = inputs;
        // Screen-space lighting and occlusion run before custom depth is written.
        if (passEntry != ScreenPassEntry::AmbientOcclusion && bindings.shader->target != ShaderTarget::SceneLighting)
        { scene.customDepth = textures.customDepth; }
        scene.lightParameters = meshDraws->GetLightParameters();
        if (scene.shadowDepth) { scene.shadowRegions = meshDraws->GetShadowRegions(); }
        scene.lights = meshDraws->GetLightBuffer();
        scene.lightCount = meshDraws->GetLightCount();
        args.pass = scene.Build(graph);
        const auto& desc = graph.GetTextureDesc(output);
        RenderBackendGraphicsPipelineStateDescription pipeline{};
        auto load = RenderBackendRenderPassLoadOperation::Discard;
        if (passEntry == ScreenPassEntry::Main && bindings.shader->ambientOcclusion)
        {
            // Keep the visibility already stored in G while projecting shadows into R.
            load = RenderBackendRenderPassLoadOperation::Load;
            pipeline.colorBlendState.targetBlends[0].writeMask = RenderBackendColorComponentFlags::R;
        }
        else if (passEntry == ScreenPassEntry::ScreenFog)
        {
            // In-scattering + transmittance * scene. Preserve the scene alpha.
            auto& blend = pipeline.colorBlendState.targetBlends[0];
            blend.blendEnable = true;
            blend.srcColorBlendFactor = RenderBackendBlendFactor::One;
            blend.dstColorBlendFactor = RenderBackendBlendFactor::SrcAlpha;
            blend.srcAlphaBlendFactor = RenderBackendBlendFactor::Zero;
            blend.dstAlphaBlendFactor = RenderBackendBlendFactor::One;
            load = RenderBackendRenderPassLoadOperation::Load;
        }
        SubmitScreenPass<1>(graph, name, args, vertexShader, entry->GetHandle(), {output}, desc.width, desc.height, pipeline, load);
        return graph.IsValid();
    }

    RenderGraphTextureHandle SceneRenderer::CreateScreenPassTarget(RenderGraph& graph, const char* name,
        uint32 width, uint32 height, RenderBackendTextureFormat format)
    {
        return graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(width, height, 1, format), name);
    }

    template<size_t OutputCount>
    static bool AddBuiltinScreenPass(RenderGraph& graph, ShaderLibrary& shaders, const char* name, ShaderID shader,
        const ScreenPassInputs& inputs, const std::array<RenderGraphTextureHandle, OutputCount>& outputs,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants settings)
    {
        const RenderBackendShaderHandle vertex = shaders.GetOrLoadShader(ShaderID::ScreenVS);
        const RenderBackendShaderHandle pixel = shaders.GetOrLoadShader(shader);
        if (!vertex || !pixel) { return Log::Error("Missing built-in screen-pass shader"); }
        using Data = SceneShader::ScreenPassConstants;
        RenderGraphParameters block;
        block.Append(settings);
        auto input = [&](uint32 offset, RenderGraphTextureHandle texture) {
            if (texture) { block.Bind(offset, texture); }
            else { block.words[offset / 4] = UINT32_MAX; }
        };
        input(offsetof(Data, colorIndex), inputs.color);
        input(offsetof(Data, depthIndex), inputs.depth);
        input(offsetof(Data, normalIndex), inputs.normal);
        input(offsetof(Data, bloomIndex), inputs.bloom);
        input(offsetof(Data, cocIndex), inputs.coc);
        input(offsetof(Data, historyColorIndex), inputs.historyColor);
        input(offsetof(Data, historyCocIndex), inputs.historyCoc);
        input(offsetof(Data, historyConfidenceIndex), inputs.historyConfidence);
        input(offsetof(Data, realIndex), inputs.real);
        input(offsetof(Data, imaginaryIndex), inputs.imaginary);
        input(offsetof(Data, blurredIndex), inputs.blurred);
        input(offsetof(Data, quarterDepthIndex), inputs.quarterDepth);
        input(offsetof(Data, eighthDepthIndex), inputs.eighthDepth);
        input(offsetof(Data, rejectionIndex), inputs.rejection);
        input(offsetof(Data, spatialOffsetIndex), inputs.spatialOffset);
        input(offsetof(Data, motionIndex), inputs.motion);
        input(offsetof(Data, guideIndex), inputs.guide);
        ShaderArguments args;
        args.view = inputs.view;
        args.pass = graph.CreateParameterBuffer(std::move(block), "ScreenPassConstants", sizeof(Data));
        SubmitScreenPass(graph, name, args, vertex, pixel, outputs, width, height);
        return graph.IsValid();
    }

    void SceneRenderer::AddScreenPass(RenderGraph& graph, const char* name, ShaderID shader,
        const ScreenPassInputs& inputs, RenderGraphTextureHandle output,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants settings)
    {
        if (!AddBuiltinScreenPass(graph, shaders, name, shader, inputs, std::array<RenderGraphTextureHandle, 1>{output}, width, height, settings)) { valid = false; }
    }

    void SceneRenderer::AddScreenPassMrt(RenderGraph& graph, const char* name, ShaderID shader,
        const ScreenPassInputs& inputs, const std::array<RenderGraphTextureHandle, 2>& outputs,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants settings)
    {
        if (!AddBuiltinScreenPass(graph, shaders, name, shader, inputs, outputs, width, height, settings)) { valid = false; }
    }
}
