#pragma once

#include "Rendering/Renderer/Scene/SceneTextures.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Renderer/Raster/MeshDrawList.h"
#include "Rendering/Renderer/View/ViewUniforms.h"
#include "Rendering/Renderer/View/ViewportEnvironment.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include <array>
#include <memory>
#include <optional>

namespace MIKU
{
    struct ScreenPassInputs;
    namespace SceneShader { struct ScreenPassConstants; }

    // One renderer per view. Deferred graph commands retain their own inputs.
    class SceneRenderer
    {
    public:
        SceneRenderer(const SceneView& view, ShaderLibrary& shaders)
            : view(view), shaders(shaders), postProcess(view.GetPostProcessSettings()) {}
        SceneRenderer(const SceneRenderer&) = delete;
        SceneRenderer& operator=(const SceneRenderer&) = delete;
        bool Render(RenderGraph& graph);
        void OnFrameSubmitted(bool submitted) const;

    private:
        bool InitView(RenderGraph& graph);
        bool PrepareShadowDepths(RenderGraph& graph);
        bool BuildMeshDrawLists(RenderGraph& graph);
        void RenderShadowDepths(RenderGraph& graph);
        void RenderPrePass(RenderGraph& graph);
        void RenderScreenSpaceShadows(RenderGraph& graph);
        void RenderScreenSpaceLighting(RenderGraph& graph);
        void RenderBasePass(RenderGraph& graph);
        void RenderEditorPrimitives(RenderGraph& graph);
        void RenderTranslucency(RenderGraph& graph);
        void RenderPostProcessing(RenderGraph& graph);
        void ResolveSceneColor(RenderGraph& graph);

        RenderGraphTextureHandle AddFarDepthOfFieldPasses(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddOutlinePass(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddBloomPasses(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddTonemapPass(RenderGraph& graph, RenderGraphTextureHandle color, RenderGraphTextureHandle bloom);
        RenderGraphTextureHandle AddAntiAliasingPass(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddTemporalAntiAliasingPass(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddBloomPyramid(RenderGraph& graph, RenderGraphTextureHandle color);

        // Shared fullscreen draw helpers for the view.
        enum class ScreenPassEntry { Main, ColorGrading };
        bool AddScreenPass(RenderGraph& graph, const char* name, const ShaderBindings& bindings,
            const ScenePassInputs& inputs, RenderGraphTextureHandle output, ScreenPassEntry entry = ScreenPassEntry::Main);

        RenderGraphTextureHandle CreateScreenPassTarget(RenderGraph& graph, const char* name,
            uint32 width, uint32 height, RenderBackendTextureFormat format);
        void AddScreenPass(RenderGraph& graph, const char* name, ShaderID pixelShader,
            const ScreenPassInputs& inputs, RenderGraphTextureHandle output,
            uint32 width, uint32 height, SceneShader::ScreenPassConstants constants);
        void AddScreenPassMrt(RenderGraph& graph, const char* name, ShaderID pixelShader,
            const ScreenPassInputs& inputs, const std::array<RenderGraphTextureHandle, 2>& outputs,
            uint32 width, uint32 height, SceneShader::ScreenPassConstants constants);

        const SceneView& view;
        ShaderLibrary& shaders;
        SceneTextures textures;
        const PostProcessValues& postProcess;
        SceneShadowData shadows;
        bool depthPrepass = false;
        bool valid = true;
        std::shared_ptr<const MeshDrawList> meshDraws;
        struct ShadowDraw
        {
            glm::uvec4 viewport;
            glm::mat4 worldToClip;
            const SceneShadowProjection* projection;
            std::shared_ptr<MeshDrawList> meshes;
        };
        std::vector<ShadowDraw> shadowDraws;
        std::optional<ViewportEnvironment> viewportEnvironment;
    };

    inline void SetSceneViewport(RenderBackendCommandList& commands, uint32 width, uint32 height)
    {
        const RenderBackendViewport viewport{static_cast<float>(width), static_cast<float>(height)};
        const RenderBackendScissor scissor(width, height);
        commands.SetViewports(&viewport, 1);
        commands.SetScissors(&scissor, 1);
    }
}
