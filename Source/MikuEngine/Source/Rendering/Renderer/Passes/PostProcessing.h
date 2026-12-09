#pragma once
#include "Rendering/RenderGraph/RenderGraphModule.h"

namespace MIKU
{
    struct SceneRenderContext;
    RenderGraphTextureHandle AddFarDepthOfFieldPasses(SceneRenderContext& context, RenderGraphTextureHandle color);
    RenderGraphTextureHandle AddOutlinePass(SceneRenderContext& context, RenderGraphTextureHandle color);
    RenderGraphTextureHandle AddBloomPasses(SceneRenderContext& context, RenderGraphTextureHandle color);
    RenderGraphTextureHandle AddTonemapPass(SceneRenderContext& context, RenderGraphTextureHandle color, RenderGraphTextureHandle bloom);
    RenderGraphTextureHandle AddAntiAliasingPass(SceneRenderContext& context, RenderGraphTextureHandle color);
    RenderGraphTextureHandle AddTemporalAntiAliasingPass(SceneRenderContext& context, RenderGraphTextureHandle color);
}
