#include "mikupch.h"
#include "SceneRenderer.h"
#include "SceneRendering.h"
#include "SceneViewState.h"

namespace MIKU
{
    void SceneRenderer::OnFrameSubmitted(const SceneView& view, bool submitted) const
    {
        if (SceneViewState* state = view.GetViewState()) { state->CommitFrame(submitted); }
    }

    bool SceneRenderer::Render(RenderGraph& graph, const SceneView& view) const
    {
        SceneRenderContext context(graph, view, shaders);
        if (!InitViews(context)) { return false; }

        RenderShadowDepths(context);
        RenderPrePass(context);
        RenderScreenSpaceLighting(context);
        RenderScreenSpaceShadows(context);
        RenderBasePass(context);
        RenderEditorPrimitives(context);
        RenderTranslucency(context);
        RenderPostProcessing(context);
        ResolveSceneColor(context);

        return context.valid && graph.IsValid();
    }
}
