#include "mikupch.h"
#include "SceneRenderer.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include "Rendering/Renderer/View/SceneViewState.h"

namespace MIKU
{
    bool SceneRenderer::InitView(RenderGraph& graph)
    {
        if (!view.IsValid() || !textures.Initialize(graph, view)) { return false; }
        depthPrepass = view.UsesHdr() || textures.separateDepth;
        if (depthPrepass || textures.customDepth || view.GetScene()->HasShadowLights())
        {
            if (!shaders.GetOrLoadShader(ShaderID::DepthOnlyPS) || !shaders.GetOrLoadShader(ShaderID::DepthNormalsPS)) { return false; }
        }
        if (view.GetScene()->HasShadowLights() && !shaders.GetOrLoadShader(ShaderID::OpaqueShadowPS)) { return false; }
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

        RenderShadowDepths(graph);
        RenderPrePass(graph);
        RenderVelocity(graph);
        RenderCustomDepth(graph);
        RenderScreenSpaceLighting(graph);
        RenderScreenSpaceShadows(graph);
        RenderBasePass(graph);
        RenderSurfaceLayers(graph);
        RenderEditorPrimitives(graph);
        if (!meshDraws->receivers.empty())
        {
            textures.surfaceField = RenderSurfaceField(graph, "TranslucentSurfaceData", meshDraws->receivers, meshDraws->depthArguments);
            RenderScreenSpaceReflections(graph);
            RenderSurfaceContact(graph);
        }
        if (!meshDraws->beforeFog.empty())
        {
            RenderTranslucency(graph, TranslucencyPass::BeforeFog);
            // Update the sampled depth only after all readers of the opaque snapshot finish.
            ResolveSceneDepth(graph);
        }
        const auto& post = view.GetPostProcessBindings();
        if (post.shader && post.shader->screenFog)
        {
            ScenePassInputs inputs{};
            inputs.depth = textures.depth;
            if (!AddScreenPass(graph, "ScreenFog", post, inputs, textures.color, ScreenPassEntry::ScreenFog)) { return false; }
        }
        RenderTranslucency(graph, TranslucencyPass::Regular);
        RenderDistortion(graph);
        if (view.UsesHdr()) { textures.color = AddFarDepthOfFieldPasses(graph, textures.color); }
        if (textures.surfaceMask && post.shader && post.shader->lightWrapSetup) { AddLightWrapPasses(graph); }
        RenderTranslucency(graph, TranslucencyPass::AfterFocus);
        RenderPostProcessing(graph);
        ResolveSceneColor(graph);

        return valid && graph.IsValid();
    }
}
