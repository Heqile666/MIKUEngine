#include "mikupch.h"
#include "Shared/SceneDrawData.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/View/SceneViewState.h"

namespace MIKU
{
    void SceneRenderer::RenderPostProcessing(RenderGraph& graph)
    {
        if (!view.UsesHdr()) { return; }
        const RenderGraphTextureHandle focused = AddFarDepthOfFieldPasses(graph, textures.color);
        const RenderGraphTextureHandle outlined = AddOutlinePass(graph, focused);
        const RenderGraphTextureHandle antialiased = AddTemporalAntiAliasingPass(graph, outlined);
        const RenderGraphTextureHandle bloom = AddBloomPasses(graph, antialiased);
        if (view.GetPostProcessBindings().shader)
        {
            const auto& bindings = view.GetPostProcessBindings();
            const RenderGraphTextureHandle output = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(
                view.displayWidth, view.displayHeight, 1, RenderBackendTextureFormat::R8G8B8A8Unorm), "PostProcessColor");
            ScenePassInputs inputs{};
            inputs.color = antialiased;
            inputs.bloom = bloom;
            inputs.depth = textures.depth;
            inputs.normals = textures.normals;
            inputs.shadingMask = textures.shadingMask;
            inputs.shadowDepth = shadows.depth;
            inputs.lighting = textures.lighting;
            if (bindings.shader && bindings.shader->colorGrading)
            {
                auto* state = view.GetViewState();
                const auto& program = bindings.shader;
                auto** cache = state && program->layout.staticColorGrading
                    ? &state->PrepareColorGrading(program->id) : nullptr;
                if (cache && *cache) { inputs.colorGrading = graph.ImportExternalTexture(*cache, "ColorGradingLUT"); }
                else
                {
                    constexpr uint32 side = SceneShader::ColorGradingLUTSide;
                    inputs.colorGrading = CreateScreenPassTarget(graph, "ColorGradingLUT", side * side, side,
                        RenderBackendTextureFormat::R16G16B16A16Float);
                    if (!AddScreenPass(graph, "ColorGrading", bindings, {}, inputs.colorGrading, ScreenPassEntry::ColorGrading))
                    { valid = false; return; }
                    if (cache) { graph.ExportTextureDeferred(inputs.colorGrading, cache); }
                }
            }
            if (!AddScreenPass(graph, "PostProcessShader", bindings, inputs, output))
            { valid = false; return; }
            textures.color = AddAntiAliasingPass(graph, output);
            return;
        }
        const RenderGraphTextureHandle tonemapped = AddTonemapPass(graph, antialiased, bloom);
        textures.color = AddAntiAliasingPass(graph, tonemapped);
    }
}
