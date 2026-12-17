#pragma once
#include "Rendering/RenderGraph/RenderGraphHandles.h"

namespace MIKU
{
    class RenderGraph;
    class SceneView;

    // Per-view render targets. RenderGraph owns their lifetime and state transitions.
    struct SceneTextures
    {
        bool Initialize(RenderGraph& graph, const SceneView& view);
        RenderGraphTextureHandle color;
        RenderGraphTextureHandle depth;
        RenderGraphTextureHandle depthStencil;
        RenderGraphTextureHandle normals;
        RenderGraphTextureHandle shadingMask;
        RenderGraphTextureHandle lighting;
        RenderGraphTextureHandle display;
        bool hasStencil = false;
        bool separateDepth = false;
    };
}
