#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/Resources/RenderResources.h"

namespace MIKU
{
    template<size_t OutputCount>
    static void SubmitScreenPass(RenderGraph& graph, const char* name, const ShaderArguments& arguments,
        RenderBackendShaderHandle vertex, RenderBackendShaderHandle pixel,
        const std::array<RenderGraphTextureHandle, OutputCount>& outputs, uint32 width, uint32 height)
    {
        graph.AddPass(name, RenderGraphPassFlags::Graphics, [=](RenderGraphBuilder& builder) {
            arguments.Declare(builder);
            builder.SetRenderArea(0, 0, width, height);
            for (uint32 index = 0; index < OutputCount; ++index)
            { builder.SetRenderTargetBinding(index, outputs[index], RenderBackendRenderPassLoadOperation::Discard, RenderBackendRenderPassStoreOperation::Store); }
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                commands.Draw(vertex, pixel, {}, arguments.Resolve(registry), 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
            };
        });
    }

    bool SceneRenderer::AddScreenPass(RenderGraph& graph, const char* name, const ShaderBindings& bindings,
        const ScenePassInputs& inputs, RenderGraphTextureHandle output, ScreenPassEntry passEntry)
    {
        if (!bindings.shader || !output) { return Log::Error("Missing screen-pass shader or output"); }
        const auto& entry = passEntry == ScreenPassEntry::Main ? bindings.shader->primary : bindings.shader->colorGrading;
        const auto vertexShader = shaders.GetOrLoadShader(ShaderID::ScreenSurfaceVS);
        if (!entry || !entry->GetHandle() || !vertexShader) { return Log::Error("Missing screen-pass entry"); }

        ShaderArguments args;
        RenderGraphParameters block;
        uint32 offset = 0;
        if (!AppendShaderParameters(graph, bindings, block, offset, &entry->GetUsage())) { return false; }
        if (!block.words.empty()) { args.parameters = graph.CreateParameterBuffer(std::move(block), "ScreenParameters"); }
        args.view = meshDraws->GetViewUniforms();
        ScenePassInputs scene = inputs;
        scene.lightParameters = meshDraws->GetLightParameters();
        scene.lights = meshDraws->GetLightBuffer();
        scene.lightCount = meshDraws->GetLightCount();
        args.pass = scene.Build(graph);
        const auto& desc = graph.GetTextureDesc(output);
        SubmitScreenPass<1>(graph, name, args, vertexShader, entry->GetHandle(), {output}, desc.width, desc.height);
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
        input(offsetof(Data, realIndex), inputs.real);
        input(offsetof(Data, imaginaryIndex), inputs.imaginary);
        input(offsetof(Data, blurredIndex), inputs.blurred);
        ShaderArguments args;
        args.pass = graph.CreateParameterBuffer(std::move(block), name, sizeof(Data));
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
