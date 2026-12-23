#include "mikupch.h"
#include "MeshDrawList.h"
#include "MeshViewData.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include "DeferredMaterial.h"
#include "MeshPassProcessor.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/View/ViewFrustum.h"
#include <algorithm>
#include <unordered_set>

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
        if (!main->Collect(graph, shared, nullptr, nullptr, false, UINT32_MAX, {})) { return false; }
        if (main->needsReflectionPyramid && !main->reflectionSky.empty())
        {
            const auto shader = shaders.GetOrLoadShader(ShaderID::ReflectionSkyDepthPS);
            if (!shader) { return false; }
            for (auto& draw : main->reflectionSky)
            {
                draw.pixelShader = shader;
                draw.pipeline.colorBlendState = {};
                auto& state = draw.pipeline.depthStencilState;
                state = {};
                state.depthTestEnable = true;
                state.depthCompareFunction = RenderBackendCompareOp::Equal;
                state.depthWriteEnable = false;
            }
        }
        for (auto& face : shadowDraws)
        {
            auto list = std::make_shared<MeshDrawList>();
            if (!list->Collect(graph, shared, &face.worldToClip, face.projection, face.directional, face.layerMask, face.viewport)) { return false; }
            if (list->depth.empty()) { continue; }
            face.meshes = std::move(list);
        }
        auto& draws = shadowDraws;
        draws.erase(std::remove_if(draws.begin(), draws.end(), [](const auto& draw) { return !draw.meshes; }), draws.end());
        RenderGraphBufferHandle data;
        if (!shared.Upload(graph, shaders, main->surfaceArguments.view, data, main->indirect, main->sourceInputs)) { return false; }
        main->skyArguments.draw = main->gBufferArguments.draw = main->surfaceArguments.draw = main->depthArguments.draw = main->customDepthArguments.draw = main->selectionArguments.draw = data;
        if (depthPrepass && postProcess.antiAliasing && postProcess.temporalAA && view.GetViewState() &&
            view.GetUnjitteredProjectionMatrix()[3][3] == 0.f &&
            (view.renderWidth != view.displayWidth || view.renderHeight != view.displayHeight) &&
            !BuildVelocity(graph, shared, *main)) { return false; }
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
                               const SceneShadowProjection* shadowProjection, bool directionalShadow, uint32 layerMask,
                               glm::uvec4 rasterViewport)
    {
        const auto& view = shared.view;
        const auto& shaders = shared.shaders;
        const auto* shadows = worldToClipOverride ? nullptr : &shared.shadows;
        const auto* sceneTextures = worldToClipOverride ? nullptr : &shared.textures;
        const bool depthPrimed = !worldToClipOverride && shared.depthPrepass;
        vertexShader = shaders.GetShader(ShaderID::SceneVS);
        const auto viewMode = view.GetViewMode();
        const MeshPassProcessor processor{shaders, viewMode, depthPrimed, shadowProjection,
                                          view.GetScene()->GetEnvironment().separateTranslucency, directionalShadow};
        const auto& clip = worldToClipOverride ? *worldToClipOverride : view.GetWorldToClipMatrix();
        const ViewFrustum frustum(clip);
        MeshPassBindings surfaceBindings, gBufferBindings, depthBindings, customBindings, selectionBindings;
        RenderGraphParameters materialRecords;
        auto& casterBindings = worldToClipOverride ? shared.shadowBindings : depthBindings;
        std::vector<MeshDrawCommand> translucentDepth;
        std::unordered_set<uint64> sortedGroups;
        std::unordered_set<const PrimitiveSceneProxy*> selected;
        const auto& selectedSection = view.selectedSection;
        const PrimitiveSceneProxy* sectionOwner = nullptr;
        if (!worldToClipOverride)
        {
            if (selectedSection) { sectionOwner = view.GetScene()->FindPrimitive(selectedSection->primitive); }
            else for (const PrimitiveId id : view.selectedPrimitives)
            {
                if (const auto* primitive = view.GetScene()->FindPrimitive(id)) { selected.insert(primitive); }
            }
            for (const auto& section : shared.sections)
            {
                if (section.primitive->shadowOnly) { continue; }
                const auto& state = section.batch->surface->renderState;
                if (state.alphaMode == SurfaceBlendMode::Blend && !state.IsOrderIndependentAdditive())
                { sortedGroups.insert(state.TranslucencySortGroup(section.primitive->isSky)); }
            }
        }
        for (auto& section : shared.sections)
        {
            const auto* primitive = section.primitive;
            if (!worldToClipOverride && primitive->shadowOnly) { continue; }
            if (worldToClipOverride && (!primitive->castsShadow || primitive->isSky)) { continue; }
            const auto& batch = *section.batch;
            const auto count = primitive->InstanceCount();
            const auto& state = batch.surface->renderState;
            if (worldToClipOverride && !(directionalShadow ? state.castsDirectionalShadow : state.castsLocalShadow)) { continue; }
            if (directionalShadow && !(layerMask & (1u << state.directionalShadowLayer))) { continue; }
            const bool outline = !primitive->isSky && (selectedSection
                ? primitive == sectionOwner && batch.sectionIndex == selectedSection->sectionIndex
                : !selected.empty() && selected.count(primitive));
            const bool blend = state.alphaMode == SurfaceBlendMode::Blend;
            // An ordered emitter is one sortable layer. The GPU prefix scan retains
            // source order and stable sorting keeps mirrored runs together.
            const bool ordered = blend && !worldToClipOverride && primitive->preserveParticleOrder;
            const bool canInstance = !blend || ordered || (!worldToClipOverride &&
                sortedGroups.count(state.TranslucencySortGroup(primitive->isSky)) == 0);
            auto visible = [&](uint32 index) {
                if (primitive->gpuEmitter) { return true; } // The compute pass culls the moving instances.
                const auto& bounds = shared.bounds[section.boundsBase + index];
                return primitive->isSky || bounds.extent == glm::vec3(0.f) || frustum.Intersects(bounds.center, bounds.extent);
            };
            for (uint32 first = 0; first < count;)
            {
                if (!visible(first)) { ++first; continue; }
                const bool mirrored = shared.instances[section.instanceBase + first].mirrored;
                uint32 end = first + 1;
                while (canInstance && end < count &&
                       mirrored == shared.instances[section.instanceBase + end].mirrored && visible(end)) { ++end; }
                const auto center = ordered ? glm::vec3(primitive->localToWorld[3]) : shared.bounds[section.boundsBase + first].center;
                const float viewDepth = (clip * glm::vec4(center, 1.f)).w;
                uint32 index = 0;
                if (!shared.GetRecord(graph, section, first, end, index)) { return false; }
                const auto argumentIndex = shared.bounds[section.boundsBase + first].argumentIndex;
                if (!worldToClipOverride)
                {
                    if (outline)
                    {
                        auto* mask = processor.Add(selectionDepth, MeshPass::SelectionDepth, batch, false, mirrored, viewDepth, index);
                        if (!selectionBindings.Bind(graph, *batch.surface, mask, end - first)) { return false; }
                        mask->argumentIndex = argumentIndex;
                    }
                    if (state.customDepth && !primitive->isSky)
                    {
                        auto* mask = processor.Add(customDepth, MeshPass::CustomDepth, batch, false, mirrored, viewDepth, index);
                        if (!customBindings.Bind(graph, *batch.surface, mask, end - first)) { return false; }
                        if (mask) { mask->argumentIndex = argumentIndex; }
                    }
                    const bool refract = blend && !primitive->isSky && state.distortion;
                    auto& transparent = state.beforeFog ? earlyTranslucency : state.afterDepthOfField ? afterDOF : translucent;
                    const bool isolated = state.isolatedLayer && !primitive->isSky && viewMode == SceneViewMode::Lit;
                    auto* layer = isolated ? &cartoonLayers[state.layerStencilMask] : nullptr;
                    const auto& program = batch.surface->parameters.shader;
                    const bool defaultLit = !program || !program->primary;
                    // Layered surfaces export their nearest sample and still draw their independent color.
                    // Transmission, sky and custom forward blend/depth states keep the authored forward pass.
                    const bool deferred = depthPrimed && viewMode == SceneViewMode::Lit && !primitive->isSky &&
                        state.depthPrepass.value_or(!blend) &&
                        (layer ? program && program->gBuffer && program->layout.gBufferRequiresLayer :
                            !blend && !state.depthStencil && !state.colorBlend &&
                            (defaultLit || (program->gBuffer && !program->layout.gBufferRequiresLayer)));
                    if (deferred)
                    {
                        hasCustomGBuffer |= !defaultLit;
                        auto* geometry = processor.Add(gBuffer, MeshPass::BasePass, batch, false, mirrored, viewDepth, index);
                        geometry->pixelShader = defaultLit ? shaders.GetShader(ShaderID::GBufferPS) : program->gBuffer->GetHandle();
                        geometry->pipeline.colorBlendState = {};
                        auto& depthState = geometry->pipeline.depthStencilState;
                        depthState = {};
                        depthState.depthTestEnable = true;
                        depthState.depthCompareFunction = RenderBackendCompareOp::Equal;
                        geometry->sortPriority = state.prepassPriority;
                        geometry->argumentIndex = argumentIndex;
                        if (!gBufferBindings.Bind(graph, *batch.surface, geometry, end - first)) { return false; }
                        if (!BindDeferredMaterial(graph, batch.surface->parameters, batch.meshInputs, index, materialRecords))
                        { return false; }
                    }
                    if (!deferred || layer)
                    {
                        auto& target = layer ? *layer : primitive->isSky ? sky : refract ? distortion : blend ? transparent : opaque;
                        auto* draw = processor.Add(target, refract ? MeshPass::Distortion : blend ? MeshPass::Translucency : MeshPass::BasePass,
                            batch, primitive->isSky, mirrored, viewDepth, index);
                        if (!surfaceBindings.Bind(graph, *batch.surface, draw, end - first)) { return false; }
                        if (draw) { draw->argumentIndex = argumentIndex; }
                        if (draw && primitive->isSky && state.alphaMode == SurfaceBlendMode::Opaque)
                        {
                            reflectionSky.push_back(*draw);
                        }
                        if (layer && draw)
                        {
                            draw->sortPriority = state.layerPriority;
                            if (!state.depthStencil) { draw->pipeline.depthStencilState.depthWriteEnable = !blend; }
                        }
                    }
                    if (blend && !primitive->isSky && (state.screenSpaceReflections || state.surfaceContact))
                    {
                        auto* receiver = processor.Add(receivers, MeshPass::TranslucencyDepth, batch, false, mirrored, viewDepth, index);
                        if (!depthBindings.Bind(graph, *batch.surface, receiver, end - first)) { return false; }
                        if (receiver)
                        {
                            receiver->argumentIndex = argumentIndex;
                            needsReflections |= state.screenSpaceReflections;
                            reflectTranslucency |= state.screenSpaceReflections && state.reflectTranslucency;
                            needsReflectionPyramid |= state.screenSpaceReflections && state.hierarchicalReflections;
                            needsSurfaceContact |= state.surfaceContact;
                        }
                    }
                }
                if ((worldToClipOverride || depthPrimed) && !primitive->isSky)
                {
                    auto* draw = processor.Add(blend ? translucentDepth : depth, worldToClipOverride ? MeshPass::ShadowDepth : MeshPass::PrePass,
                        batch, false, mirrored, viewDepth, index);
                    if (draw && !worldToClipOverride) { draw->prepassPriority = state.prepassPriority; }
                    if (!casterBindings.Bind(graph, *batch.surface, draw, end - first)) { return false; }
                    if (draw) { draw->argumentIndex = argumentIndex; }
                }
                first = end;
            }
        }
        if (worldToClipOverride && depth.empty() && translucentDepth.empty()) { return true; }
        const auto byPriority = [](const auto& a, const auto& b) { return a.sortPriority < b.sortPriority; };
        std::stable_sort(customDepth.begin(), customDepth.end(), byPriority);
        for (auto& item : cartoonLayers) { std::stable_sort(item.second.begin(), item.second.end(), byPriority); }
        std::stable_sort(gBuffer.begin(), gBuffer.end(), byPriority);
        if (!gBuffer.empty() && !cartoonLayers.empty())
        {
            // Only surfaces constrained to the prepass depth can be drawn before
            // the isolated color layer without hiding nearer deferred geometry.
            const auto split = std::stable_partition(opaque.begin(), opaque.end(), [](const MeshDrawCommand& draw) {
                const auto& state = draw.pipeline.depthStencilState;
                return !state.depthTestEnable || state.depthWriteEnable ||
                    state.depthCompareFunction != RenderBackendCompareOp::Equal ||
                    draw.pipeline.colorBlendState.targetBlends[0].blendEnable;
            });
            equalDepthOpaque.assign(split, opaque.end());
            opaque.erase(split, opaque.end());
        }
        SortTranslucent(earlyTranslucency);
        SortTranslucent(translucent);
        SortTranslucent(afterDOF);
        if (reflectTranslucency)
        {
            // Preserve the main view's order. Never include receivers, active color readers,
            // or draws that can mutate the opaque depth/stencil snapshot.
            for (const auto* stage : {&translucent, &afterDOF})
            {
                for (const auto& draw : *stage)
                {
                    const auto& state = draw.pipeline.depthStencilState;
                    if (!draw.independentTranslucency || state.depthWriteEnable ||
                        (state.stencilTestEnable && state.stencilWriteMask != 0)) { continue; }
                    reflectionLayers.push_back(draw);
                }
            }
        }
        SortTranslucent(receivers);
        SortTranslucent(translucentDepth);
        depth.insert(depth.end(), translucentDepth.begin(), translucentDepth.end());
        const auto byPrepass = [](const auto& a, const auto& b) { return a.prepassPriority < b.prepassPriority; };
        if (!worldToClipOverride && !std::is_sorted(depth.begin(), depth.end(), byPrepass))
        { std::stable_sort(depth.begin(), depth.end(), byPrepass); }
        if (!shared.records.words.empty() && !vertexShader) { return Log::Error("Missing scene vertex shader"); }

        const auto pass = directionalShadow && !shadowProjection ?
            ViewUniformPass::FittedDirectionalDepth : ViewUniformPass::Scene;
        surfaceArguments.view = BuildViewUniforms(graph, view, shadows, worldToClipOverride, pass, rasterViewport);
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
        else if (depthPrimed || !receivers.empty() || !customDepth.empty() || !selectionDepth.empty())
        {
            // Geometry and depth runs precede the shadow atlas. Keep view lights
            // for vertex deformation, without declaring the future atlas as an SRV.
            auto depthInputs = inputs;
            depthInputs.shadowDepth = {};
            depthInputs.shadowRegions = {};
            depthArguments.pass = depthInputs.Build(graph);
        }
        if (!selectionDepth.empty())
        {
            selectionArguments.view = BuildViewUniforms(graph, view, shadows, nullptr, ViewUniformPass::Selection);
            selectionArguments.selectionDepthPass = true;
            selectionArguments.pass = depthArguments.pass;
            if (!selectionBindings.block.words.empty())
            { selectionArguments.parameters = graph.CreateParameterBuffer(std::move(selectionBindings.block), "SelectionParameters"); }
        }
        customDepthArguments = depthArguments;
        if (!customDepth.empty())
        {
            customDepthArguments.view = BuildViewUniforms(graph, view, shadows, nullptr, ViewUniformPass::CustomDepth);
        }
        if (!customBindings.block.words.empty())
        { customDepthArguments.parameters = graph.CreateParameterBuffer(std::move(customBindings.block), "CustomDepthParameters"); }
        else { customDepthArguments.parameters = {}; }
        if (!worldToClipOverride)
        {
            if (sceneTextures)
            {
                if (depthPrimed) { inputs.depth = sceneTextures->depth; }
                inputs.readOnlyDepthAttachment = !sceneTextures->separateDepth;
                inputs.customDepth = sceneTextures->customDepth;
                inputs.normals = sceneTextures->normals;
                inputs.shadingMask = sceneTextures->shadingMask;
                inputs.lighting = sceneTextures->lighting;
            }
            surfaceInputs = inputs;
            surfaceArguments.pass = inputs.Build(graph);
            if (!gBuffer.empty() || !sky.empty())
            {
                ScenePassInputs geometry{};
                geometry.lights = inputs.lights;
                geometry.lightParameters = inputs.lightParameters;
                geometry.lightCount = inputs.lightCount;
                geometry.depth = inputs.depth;
                geometry.readOnlyDepthAttachment = inputs.readOnlyDepthAttachment;
                geometry.normals = inputs.normals;
                const auto geometryPass = geometry.Build(graph);
                skyArguments = surfaceArguments;
                skyArguments.pass = geometryPass;
                gBufferArguments.pass = geometryPass;
            }
            if (!gBuffer.empty())
            {
                gBufferArguments.view = surfaceArguments.view;
                if (!gBufferBindings.block.words.empty())
                { gBufferArguments.parameters = graph.CreateParameterBuffer(std::move(gBufferBindings.block), "GBufferParameters"); }
                deferredMaterials = graph.CreateParameterBuffer(std::move(materialRecords), "DeferredMaterials", sizeof(SceneShader::DeferredMaterial));
            }
        }
        return graph.IsValid();
    }

    bool MeshDrawList::HasWaterDepthPrepass() const
    {
        // A mixed receiver buffer serves all reflective surfaces, not just water.
        return !receivers.empty() && std::all_of(receivers.begin(), receivers.end(),
            [](const auto& draw) { return draw.surfacePass == SurfacePass::SingleLayerWater; });
    }

    void MeshDrawList::DeclareInstances(RenderGraphBuilder& builder) const
    {
        if (indirect) { builder.ReadBuffer(indirect, RenderBackendResourceState::IndirectArgument); }
        if (sourceInputs) { builder.ReadBuffer(sourceInputs, RenderBackendResourceState::ShaderResource); }
    }
    void MeshDrawList::DeclareReads(RenderGraphBuilder& builder) const { surfaceArguments.Declare(builder); DeclareInstances(builder); }
    void MeshDrawList::DeclareDepthReads(RenderGraphBuilder& builder) const { depthArguments.Declare(builder); DeclareInstances(builder); }

    void MeshDrawList::DrawDepth(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        SubmitMeshDrawCommands(commands, registry, depth, depthArguments, vertexShader, indirect);
    }
}
