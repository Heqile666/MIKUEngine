#include "mikupch.h"
#include "MeshDrawList.h"
#include "MeshViewData.h"
#include "MeshPassProcessor.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Scene/SceneVisibility.h"
#include <algorithm>

namespace MIKU
{
    static void SortTranslucent(std::vector<MeshDrawCommand>& list)
    {
        std::stable_sort(list.begin(), list.end(), [](const auto& a, const auto& b) {
            return a.sortPriority == b.sortPriority ? a.viewDepth > b.viewDepth : a.sortPriority < b.sortPriority;
        });
    }

    bool SceneRenderer::BuildMeshDrawLists(RenderGraph& graph)
    {
        MeshViewData shared{view, shaders, textures, shadows, depthPrepass};
        if (!shared.Gather()) { return false; }
        auto main = std::make_shared<MeshDrawList>();
        if (!main->Collect(graph, shared, nullptr, nullptr)) { return false; }
        for (auto& face : shadowDraws)
        {
            auto list = std::make_shared<MeshDrawList>();
            if (!list->Collect(graph, shared, &face.worldToClip, face.projection)) { return false; }
            if (list->depth.empty()) { continue; }
            face.meshes = std::move(list);
        }
        auto& draws = shadowDraws;
        draws.erase(std::remove_if(draws.begin(), draws.end(), [](const auto& draw) { return !draw.meshes; }), draws.end());
        const auto data = shared.Upload(graph);
        main->surfaceArguments.draw = main->depthArguments.draw = data;
        RenderGraphBufferHandle shadowParameters;
        if (!shared.shadowBindings.block.words.empty())
        { shadowParameters = graph.CreateParameterBuffer(std::move(shared.shadowBindings.block), "ShadowParameters"); }
        for (const auto& face : draws)
        {
            face.meshes->depthArguments.draw = data;
            face.meshes->depthArguments.parameters = shadowParameters;
        }
        meshDraws = std::move(main);
        return graph.IsValid();
    }

    bool MeshDrawList::Collect(RenderGraph& graph, MeshViewData& shared, const glm::mat4* worldToClipOverride,
                               const SceneShadowProjection* shadowProjection)
    {
        const auto& view = shared.view;
        const auto& shaders = shared.shaders;
        const auto* shadows = worldToClipOverride ? nullptr : &shared.shadows;
        const auto* sceneTextures = worldToClipOverride ? nullptr : &shared.textures;
        const bool depthPrimed = !worldToClipOverride && shared.depthPrepass;
        vertexShader = shaders.GetShader(ShaderID::SceneVS);
        const auto viewMode = view.GetViewMode();
        const MeshPassProcessor processor{shaders, viewMode, depthPrimed, shadowProjection};
        const auto& clip = worldToClipOverride ? *worldToClipOverride : view.GetWorldToClipMatrix();
        const ViewFrustum frustum(clip);
        MeshPassBindings surfaceBindings, depthBindings;
        auto& casterBindings = worldToClipOverride ? shared.shadowBindings : depthBindings;
        std::vector<MeshDrawCommand> translucentDepth;
        for (auto& section : shared.sections)
        {
            const auto* primitive = section.primitive;
            if (worldToClipOverride && (!primitive->castsShadow || primitive->isSky)) { continue; }
            const auto& batch = *section.batch;
            const auto count = primitive->InstanceCount();
            const bool blend = batch.surface->renderState.alphaMode == SurfaceBlendMode::Blend;
            auto visible = [&](uint32 index) {
                const auto& bounds = shared.bounds[section.boundsBase + index];
                return primitive->isSky || bounds.extent == glm::vec3(0.f) || frustum.Intersects(bounds.center, bounds.extent);
            };
            for (uint32 first = 0; first < count;)
            {
                if (!visible(first)) { ++first; continue; }
                const bool mirrored = shared.instances[section.instanceBase + first].mirrored;
                uint32 end = first + 1;
                while (!blend && end < count && mirrored == shared.instances[section.instanceBase + end].mirrored && visible(end)) { ++end; }
                const float viewDepth = (clip * glm::vec4(shared.bounds[section.boundsBase + first].center, 1.f)).w;
                uint32 index = 0;
                if (!shared.GetRecord(graph, section, first, index)) { return false; }
                if (!worldToClipOverride)
                {
                    auto* draw = processor.Add(primitive->isSky ? sky : blend ? translucent : opaque, blend ? MeshPass::Translucent : MeshPass::Base,
                        batch, primitive->isSky, mirrored, viewDepth, index);
                    if (!surfaceBindings.Bind(graph, *batch.surface, draw, end - first)) { return false; }
                }
                if ((worldToClipOverride || depthPrimed) && !primitive->isSky)
                {
                    auto* draw = processor.Add(blend ? translucentDepth : depth, worldToClipOverride ? MeshPass::ShadowDepth : MeshPass::DepthNormals,
                        batch, false, mirrored, viewDepth, index);
                    if (!casterBindings.Bind(graph, *batch.surface, draw, end - first)) { return false; }
                }
                first = end;
            }
        }
        if (worldToClipOverride && depth.empty() && translucentDepth.empty()) { return true; }
        SortTranslucent(translucent);
        SortTranslucent(translucentDepth);
        depth.insert(depth.end(), translucentDepth.begin(), translucentDepth.end());
        if (!shared.records.words.empty() && !vertexShader) { return Log::Error("Missing scene vertex shader"); }

        surfaceArguments.view = BuildViewUniforms(graph, view, shadows, worldToClipOverride);
        if (worldToClipOverride && shared.shadowPass)
        {
            depthArguments.view = surfaceArguments.view;
            depthArguments.pass = shared.shadowPass;
            return graph.IsValid();
        }
        ScenePassInputs inputs{};
        if (!BuildViewLights(graph, view, shadows, inputs)) { return false; }
        lightParameters = inputs.lightParameters;
        lights = inputs.lights;
        lightCount = inputs.lightCount;
        depthArguments = surfaceArguments;
        if (!surfaceBindings.block.words.empty())
        { surfaceArguments.parameters = graph.CreateParameterBuffer(std::move(surfaceBindings.block), "SurfaceParameters"); }
        if (!depthBindings.block.words.empty())
        { depthArguments.parameters = graph.CreateParameterBuffer(std::move(depthBindings.block), "DepthParameters"); }
        if (worldToClipOverride) { shared.shadowPass = depthArguments.pass = inputs.Build(graph); }
        else if (depthPrimed) { depthArguments.pass = inputs.Build(graph); }
        if (!worldToClipOverride)
        {
            if (sceneTextures)
            {
                if (depthPrimed) { inputs.depth = sceneTextures->depth; }
                inputs.readOnlyDepthAttachment = !sceneTextures->separateDepth;
                inputs.normals = sceneTextures->normals;
                inputs.shadingMask = sceneTextures->shadingMask;
                inputs.lighting = sceneTextures->lighting;
            }
            surfaceArguments.pass = inputs.Build(graph);
        }
        return graph.IsValid();
    }

    void MeshDrawList::DeclareReads(RenderGraphBuilder& builder) const { surfaceArguments.Declare(builder); }
    void MeshDrawList::DeclareDepthReads(RenderGraphBuilder& builder) const { depthArguments.Declare(builder); }

    void MeshDrawList::DrawOpaque(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        SubmitMeshDrawCommands(commands, registry, opaque, surfaceArguments, vertexShader);
    }

    void MeshDrawList::DrawTranslucent(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        SubmitMeshDrawCommands(commands, registry, translucent, surfaceArguments, vertexShader);
    }

    void MeshDrawList::DrawSky(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        SubmitMeshDrawCommands(commands, registry, sky, surfaceArguments, vertexShader);
    }

    void MeshDrawList::DrawDepth(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        SubmitMeshDrawCommands(commands, registry, depth, depthArguments, vertexShader);
    }
}
