#include "mikupch.h"
#include "ScreenPass.h"
#include <algorithm>

namespace MIKU
{
    static void SnapshotSceneColor(RenderGraph& graph, RenderGraphTextureHandle source, RenderGraphTextureHandle target,
                                   uint32 width, uint32 height, const char* name = "CopySceneColor")
    {
        graph.AddPass(name, RenderGraphPassFlags::Copy, [=](RenderGraphBuilder& builder) {
            builder.ReadTexture(source, RenderBackendResourceState::CopySrc);
            builder.WriteTexture(target, RenderBackendResourceState::CopyDst);
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                commands.CopyTexture2D(registry.GetRenderBackendTextureHandle(source), {0, 0}, 0,
                    registry.GetRenderBackendTextureHandle(target), {0, 0}, 0, {width, height});
            };
        });
    }

    bool SceneRenderer::RenderFog(RenderGraph& graph, const char* name, RenderGraphTextureHandle& color,
                                     const PostProcessMaterialPass& pass)
    {
        // The fog entry composites into a loaded target. Preserve the original for partial influence.
        auto target = color;
        if (pass.weight < 1.f)
        {
            target = graph.CreateTexture(graph.GetTextureDesc(color), "FoggedColor");
            SnapshotSceneColor(graph, color, target, view.renderWidth, view.renderHeight);
        }
        ScenePassInputs inputs{};
        inputs.depth = textures.depth;
        if (!AddScreenPass(graph, name, pass.bindings, inputs, target, ScreenPassEntry::ScreenFog)) { return false; }
        color = BlendPostProcessMaterial(graph, color, target, pass.weight, name);
        return valid;
    }

    RenderGraphTextureHandle SceneRenderer::RenderReflectionSceneColor(RenderGraph& graph)
    {
        const auto* tonemapper = view.GetReplacingTonemapper();
        const bool fog = tonemapper && tonemapper->bindings.shader->screenFog;
        const auto meshes = meshDraws;
        if (!fog && meshes->reflectionLayers.empty()) { return textures.color; }

        // Leave the unmodified color available for transmission and regular shading.
        const uint32 width = view.renderWidth, height = view.renderHeight;
        auto source = graph.CreateTexture(graph.GetTextureDesc(textures.color), "ReflectionColor");
        SnapshotSceneColor(graph, textures.color, source, width, height, "ScreenSpaceReflections::CopySceneColor");
        if (fog && !RenderFog(graph, "ScreenSpaceReflections::Fog", source, *tonemapper)) { return {}; }
        if (meshes->reflectionLayers.empty()) { return source; }

        using Load = RenderBackendRenderPassLoadOperation;
        using Store = RenderBackendRenderPassStoreOperation;
        using Access = RenderBackendDepthStencilAccessType;
        graph.AddPass("ScreenSpaceReflections::Translucency", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->surfaceArguments.Declare(builder);
            meshes->DeclareInstances(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, source, Load::Load, Store::Store);
            builder.SetDepthStencilBinding(textures.depthStencil, Load::Load, Store::Store,
                textures.hasStencil ? Load::Load : Load::None, textures.hasStencil ? Store::Store : Store::None,
                textures.hasStencil ? Access::DepthReadOnly_StencilReadOnly : Access::DepthReadOnly_StencilNoAccess);
            return [width, height, meshes](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                SubmitMeshDrawCommands(commands, registry, meshes->reflectionLayers, meshes->surfaceArguments,
                                       meshes->vertexShader, meshes->indirect);
            };
        });
        return source;
    }

    static RenderGraphTextureHandle CompositeTranslucency(RenderGraph& graph, RenderBackendShaderHandle shader,
        RenderGraphTextureHandle background, RenderGraphTextureHandle layer, RenderBackendTextureFormat format,
        uint32 width, uint32 height)
    {
        using Data = SceneShader::ScreenPassConstants;
        auto desc = RenderBackendTextureDesc::CreateTexture2D(width, height, 1, format);
        desc.flags = RenderBackendTextureCreateFlags::UnorderedAccess | RenderBackendTextureCreateFlags::ShaderResource;
        const auto output = graph.CreateTexture(desc, "TranslucencyResult");
        Data settings{};
        settings.inverseSize = {1.f / width, 1.f / height};
        settings.parameters = {width, height, 0, 0};
        RenderGraphParameters block;
        block.Append(settings);
        block.Bind(offsetof(Data, colorIndex), background);
        if (layer) { block.Bind(offsetof(Data, normalIndex), layer); }
        else { block.words[offsetof(Data, normalIndex) / 4] = UINT32_MAX; }
        block.Bind(offsetof(Data, outputIndex), output, RenderGraphParameters::Access::UAV, 0);
        ShaderArguments args;
        args.pass = graph.CreateParameterBuffer(std::move(block), "TranslucencyCompositeParameters", sizeof(Data));
        graph.AddPass("ComposeSeparateTranslucency", RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
            args.Declare(builder);
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                commands.Dispatch(shader, args.Resolve(registry), (width + 7) / 8, (height + 7) / 8, 1);
            };
        });
        return output;
    }

    void SceneRenderer::RenderTranslucency(RenderGraph& graph, TranslucencyPass stage)
    {
        const uint32 width = view.renderWidth;
        const uint32 height = view.renderHeight;
        const std::shared_ptr<const MeshDrawList> meshes = meshDraws;
        const bool earlyTranslucency = stage == TranslucencyPass::Early;
        const bool afterDOF = stage == TranslucencyPass::AfterDOF;
        const auto& draws = earlyTranslucency ? meshes->earlyTranslucency : afterDOF ? meshes->afterDOF : meshes->translucent;
        const auto& environment = view.GetScene()->GetEnvironment();
        const bool separate = afterDOF && environment.separateTranslucency;
        if (draws.empty()) { return; }
        RenderGraphTextureHandle target = textures.color;
        RenderBackendShaderHandle composite{};
        if (separate)
        {
            composite = shaders.GetOrLoadShader(ShaderID::TranslucencyCompositeCS);
            if (!composite) { valid = false; return; }
            target = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(width, height, 1,
                RenderBackendTextureFormat::R16G16B16A16Float, RenderBackendTextureClearValue(0.f, 0.f, 0.f, 1.f)),
                "SeparateTranslucency");
        }
        RenderGraphTextureHandle snapshot;
        RenderGraphBufferHandle snapshotPass;
        ScenePassInputs inputs = meshes->surfaceInputs;
        inputs.reflections = textures.reflections;
        inputs.surfaceContact = textures.surfaceContact;
        const auto regularPass = inputs.reflections || inputs.surfaceContact ? inputs.Build(graph) : meshes->surfaceArguments.pass;
        auto render = [&](size_t first, size_t end, bool sampleSceneColor) {
            if (first == end) { return; }
            const bool water = earlyTranslucency && std::all_of(draws.begin() + first, draws.begin() + end,
                [](const auto& draw) { return draw.surfacePass == SurfacePass::SingleLayerWater; });
            ShaderArguments arguments = meshes->surfaceArguments;
            arguments.pass = regularPass;
            if (sampleSceneColor && separate)
            {
                // Each priority sees the scene plus only earlier priorities. Never sample
                // the layer while it is bound for writing, or composite it twice.
                inputs.color = first == 0 ? textures.color : CompositeTranslucency(graph, composite,
                    textures.color, target, graph.GetTextureDesc(textures.color).format, width, height);
                arguments.pass = inputs.Build(graph);
            }
            else if (sampleSceneColor)
            {
                if (!snapshot)
                {
                    snapshot = graph.CreateTexture(graph.GetTextureDesc(textures.color), "TranslucencyBackground");
                    inputs.color = snapshot;
                    snapshotPass = inputs.Build(graph);
                }
                SnapshotSceneColor(graph, textures.color, snapshot, width, height,
                    water ? "SingleLayerWater::CopySceneColor" : "CopySceneColor");
                arguments.pass = snapshotPass;
            }
            const char* name = water ? "SingleLayerWater::Composite" :
                earlyTranslucency ? "Translucency(Early)" : separate ? "SeparateTranslucency" :
                afterDOF ? "Translucency(AfterDOF)" : "Translucency(Standard)";
            graph.AddPass(name, RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
                arguments.Declare(builder);
                meshes->DeclareInstances(builder);
                builder.SetRenderArea(0, 0, width, height);
                builder.SetRenderTargetBinding(0, target,
                    separate && first == 0 ? RenderBackendRenderPassLoadOperation::Clear : RenderBackendRenderPassLoadOperation::Load,
                    RenderBackendRenderPassStoreOperation::Store);
                builder.SetDepthStencilBinding(textures.depthStencil,
                    RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store,
                    textures.hasStencil ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::None,
                    textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                    textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthWrite_StencilReadOnly :
                    textures.separateDepth ? RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess : RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess);
                return [width, height, meshes, arguments, first, end, &draws](RenderBackendCommandList& commands,
                                                                     const RenderGraphResourceRegistry& registry) {
                    SetSceneViewport(commands, width, height);
                    SubmitMeshDrawCommands(commands, registry, draws, arguments, meshes->vertexShader,
                                           meshes->indirect, first, end);
                };
            });
        };
        // Do not split by mesh or instance. Equal priorities see one immutable background.
        // Consecutive ordinary layers stay in one pass and never bind a stale snapshot.
        size_t first = 0;
        for (size_t i = 0; i < draws.size();)
        {
            const size_t begin = i;
            bool reads = false;
            do { reads |= draws[i++].sampleSceneColor; }
            while (i < draws.size() && draws[i].sortPriority == draws[begin].sortPriority);
            if (!reads) { continue; }
            render(first, begin, false);
            render(begin, i, true);
            first = i;
        }
        render(first, draws.size(), false);
        if (separate) { textures.separateTranslucency = target; }
    }

    void SceneRenderer::ComposeSeparateTranslucency(RenderGraph& graph)
    {
        const auto& environment = view.GetScene()->GetEnvironment();
        if (!environment.separateTranslucency) { return; }
        // Keep the requested output format even when the last emitter is culled.
        const bool pack = environment.sceneColor == SceneColorFormat::R11G11B10Float;
        if (!textures.separateTranslucency && !pack) { return; }
        const auto shader = shaders.GetOrLoadShader(ShaderID::TranslucencyCompositeCS);
        if (!shader) { valid = false; return; }
        const auto format = pack ? RenderBackendTextureFormat::R11G11B10Float : graph.GetTextureDesc(textures.color).format;
        textures.color = CompositeTranslucency(graph, shader, textures.color, textures.separateTranslucency,
                                               format, view.renderWidth, view.renderHeight);
    }
}
