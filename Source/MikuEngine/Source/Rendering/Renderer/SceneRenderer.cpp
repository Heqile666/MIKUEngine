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
        if (depthPrepass || view.GetScene()->HasShadowLights())
        {
            if (!shaders.GetOrLoadShader(ShaderID::DepthOnlyPS) || !shaders.GetOrLoadShader(ShaderID::DepthNormalsPS)) { return false; }
        }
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
        RenderScreenSpaceLighting(graph);
        RenderScreenSpaceShadows(graph);
        RenderBasePass(graph);
        RenderEditorPrimitives(graph);
        RenderTranslucency(graph);
        RenderPostProcessing(graph);
        ResolveSceneColor(graph);

        return valid && graph.IsValid();
    }
}
