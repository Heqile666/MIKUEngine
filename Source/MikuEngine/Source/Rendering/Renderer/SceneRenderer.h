#pragma once

namespace MIKU
{
    class RenderGraph;
    class SceneView;
    class ShaderCollection;

    class SceneRenderer
    {
    public:
        explicit SceneRenderer(ShaderCollection& shaders) : shaders(shaders) {}
        bool Render(RenderGraph& graph, const SceneView& view) const;
    private:
        ShaderCollection& shaders;
    };
}
