#pragma once

namespace MIKU
{
    class RenderGraph;
    class SceneView;
    class ShaderCollection;
    struct SceneRenderContext;

    class SceneRenderer
    {
    public:
        explicit SceneRenderer(ShaderCollection& shaders) : shaders(shaders) {}
        bool Render(RenderGraph& graph, const SceneView& view) const;
        void OnFrameSubmitted(const SceneView& view, bool submitted) const;
    private:
        bool InitViews(SceneRenderContext& context) const;
        bool PrepareShadowDepths(SceneRenderContext& context) const;
        void RenderShadowDepths(SceneRenderContext& context) const;
        void RenderPrePass(SceneRenderContext& context) const;
        void RenderScreenSpaceShadows(SceneRenderContext& context) const;
        void RenderScreenSpaceLighting(SceneRenderContext& context) const;
        void RenderBasePass(SceneRenderContext& context) const;
        void RenderEditorPrimitives(SceneRenderContext& context) const;
        void RenderTranslucency(SceneRenderContext& context) const;
        void RenderPostProcessing(SceneRenderContext& context) const;
        void ResolveSceneColor(SceneRenderContext& context) const;
        ShaderCollection& shaders;
    };
}
