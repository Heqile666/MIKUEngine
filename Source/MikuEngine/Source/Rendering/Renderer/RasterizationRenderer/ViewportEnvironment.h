#pragma once
#include "Rendering/RenderBackend/RenderBackendCommandList.h"

namespace MIKU
{
    class SceneView;
    class ShaderCollection;

    class ViewportEnvironment
    {
    public:
        ViewportEnvironment(const SceneView& view, ShaderCollection& shaders);
        bool IsValid(bool requiresGrid) const { return vertexShader && studioShader && (!requiresGrid || gridShader); }
        void DrawBackground(RenderBackendCommandList& commands) const;
        void DrawGrid(RenderBackendCommandList& commands) const;
    private:
        RenderBackendShaderHandle vertexShader, studioShader, gridShader;
        RenderBackendPushConstantValues constants{};
    };
}
