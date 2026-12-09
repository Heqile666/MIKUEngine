#include "mikupch.h"
#include "PostProcessing.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"

namespace MIKU
{
    void SceneRenderer::RenderPostProcessing(SceneRenderContext& context) const
    {
        if (!context.settings.UsesHdr()) { return; }
        const RenderGraphTextureHandle focused = AddFarDepthOfFieldPasses(context, context.textures.color);
        const RenderGraphTextureHandle outlined = AddOutlinePass(context, focused);
        const RenderGraphTextureHandle antialiased = AddTemporalAntiAliasingPass(context, outlined);
        const RenderGraphTextureHandle bloom = AddBloomPasses(context, antialiased);
        if (!context.settings.postProcessShader.empty())
        {
            const RenderScene& scene = *context.view.GetRenderScene();
            const RenderGraphTextureHandle output = context.graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(
                context.view.displayWidth, context.view.displayHeight, 1, RenderBackendTextureFormat::R8G8B8A8Unorm), "PostProcessColor");
            const AuthoredScreenPassInputs inputs{antialiased, bloom, context.textures.depth, context.textures.normals, context.textures.shadingMask, context.shadows.depth, context.textures.lighting};
            if (!AddScreenPass(context, "PostProcessShader", scene.GetPostProcessShader(), scene.GetPostProcessParameters(), inputs, output))
            { context.valid = false; return; }
            context.textures.color = AddAntiAliasingPass(context, output);
            return;
        }
        const RenderGraphTextureHandle tonemapped = AddTonemapPass(context, antialiased, bloom);
        context.textures.color = AddAntiAliasingPass(context, tonemapped);
    }
}
