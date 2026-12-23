#include "mikupch.h"
#include <algorithm>
#include "SceneRenderer.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include "Rendering/Renderer/View/SceneViewState.h"

namespace MIKU
{
    bool SceneRenderer::InitView(RenderGraph& graph)
    {
        if (!view.IsValid() || !textures.Initialize(graph, view)) { return false; }
        depthPrepass = view.UsesHdr() || textures.separateDepth;
        const bool selection = view.selectedSection || !view.selectedPrimitives.empty();
        if (depthPrepass || textures.customDepth || view.GetScene()->HasShadowLights() || selection)
        {
            if (!shaders.GetOrLoadShader(ShaderID::GBufferPS) || !shaders.GetOrLoadShader(ShaderID::DepthOnlyPS) || !shaders.GetOrLoadShader(ShaderID::DepthNormalsPS)) { return false; }
        }
        if (view.GetScene()->HasShadowLights() && !shaders.GetOrLoadShader(ShaderID::OpaqueShadowPS)) { return false; }
        if (selection && !shaders.GetOrLoadShader(ShaderID::TranslucentSelectionPS)) { return false; }
        if (!PrepareShadowDepths(graph)) { return false; }
        if (!BuildMeshDrawLists(graph)) { return false; }
        if (view.environment != SceneViewEnvironment::None)
        {
            viewportEnvironment.emplace(view, shaders);
            const bool requiresGrid = view.environment == SceneViewEnvironment::StudioWithGrid;
            if (!viewportEnvironment->IsValid(requiresGrid)) { return false; }
        }
        return graph.IsValid();
    }

    void SceneRenderer::OnFrameSubmitted(bool submitted) const
    {
        if (SceneViewState* state = view.GetViewState()) { state->CommitFrame(submitted); }
    }

    bool SceneRenderer::Render(RenderGraph& graph)
    {
        if (!InitView(graph)) { return false; }

        const bool deferred = !meshDraws->gBuffer.empty();
        hasBackground = viewportEnvironment.has_value() || !meshDraws->sky.empty();

        RenderPrePass(graph);
        RenderVelocity(graph);
        if (depthPrepass && !meshDraws->receivers.empty())
        {
            RenderTranslucencyDepth(graph);
        }
        RenderBasePass(graph);
        RenderScreenSpaceLighting(graph);
        RenderShadowDepths(graph);
        RenderCustomDepth(graph);
        RenderDeferredLighting(graph);

        // Prepass-matched outlines precede the cartoon layer. Unprimed foreground
        // geometry must cover the entire result, including its environment reflections.
        RenderForwardOpaque(graph, ForwardPass::EqualDepth);
        if (!deferred) { RenderForwardOpaque(graph, ForwardPass::Opaque); }
        RenderCartoonBasePass(graph);
        if (deferred)
        {
            RenderDeferredReflectionsAndSkyLighting(graph);
            RenderForwardOpaque(graph, ForwardPass::Opaque);
        }
        RenderEditorPrimitives(graph);
        if (!meshDraws->receivers.empty())
        {
            if (!textures.surfaceField)
            {
                RenderTranslucencyDepth(graph);
            }
            RenderScreenSpaceReflections(graph);
            RenderSurfaceContact(graph);
        }
        if (!meshDraws->earlyTranslucency.empty())
        {
            RenderTranslucency(graph, TranslucencyPass::Early);
            // Update the sampled depth only after all readers of the opaque snapshot finish.
            ResolveSceneDepth(graph);
        }
        const auto* tonemapper = view.GetReplacingTonemapper();
        if (tonemapper && tonemapper->bindings.shader->screenFog &&
            !RenderFog(graph, "Fog", textures.color, *tonemapper)) { return false; }
        RenderTranslucency(graph, TranslucencyPass::Standard);
        // Foreground effects can be drawn ahead of heat distortion, but must
        // composite over the finished background. Readers of that background wait.
        const auto& foreground = meshDraws->afterDOF;
        const bool earlyForeground = view.GetScene()->GetEnvironment().separateTranslucency &&
            std::all_of(foreground.begin(), foreground.end(), [](const MeshDrawCommand& draw) {
                const auto& state = draw.pipeline.depthStencilState;
                return draw.independentTranslucency && !state.depthWriteEnable &&
                    (!state.stencilTestEnable || state.stencilWriteMask == 0);
            });
        if (earlyForeground) { RenderTranslucency(graph, TranslucencyPass::AfterDOF); }
        RenderDistortion(graph);
        if (view.UsesHdr()) { textures.color = AddFarDepthOfFieldPasses(graph, textures.color); }
        if (textures.surfaceMask && tonemapper && tonemapper->bindings.shader->lightWrapSetup)
        { AddLightWrapPasses(graph, *tonemapper); }
        if (!earlyForeground) { RenderTranslucency(graph, TranslucencyPass::AfterDOF); }
        ComposeSeparateTranslucency(graph);
        RenderPostProcessing(graph);
        ResolveSceneColor(graph);

        return valid && graph.IsValid();
    }
}
