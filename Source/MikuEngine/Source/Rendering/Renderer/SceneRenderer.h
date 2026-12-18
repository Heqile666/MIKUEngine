#pragma once

#include "Rendering/Renderer/View/SceneTextures.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Renderer/Mesh/MeshDrawList.h"
#include "Rendering/Renderer/View/ViewUniforms.h"
#include "Rendering/Renderer/Passes/ViewportEnvironment.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include <array>
#include <memory>
#include <optional>
#include <string>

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
        bool BuildVelocity(RenderGraph& graph, const MeshViewData& shared, MeshDrawList& meshes);
        void RenderVelocity(RenderGraph& graph);
        bool AddTemporalAAMotionPasses(RenderGraph& graph, ScreenPassInputs& inputs,
            SceneShader::ScreenPassConstants& constants, RenderGraphTextureHandle& dilatedVelocity);
        void RenderCustomDepth(RenderGraph& graph);
        void RenderShadowProjection(RenderGraph& graph);
        void RenderScreenSpaceLighting(RenderGraph& graph);
        void RenderBasePass(RenderGraph& graph);
        void RenderSkyPass(RenderGraph& graph);
        void RenderDeferredLighting(RenderGraph& graph);
        void RenderDeferredReflectionsAndSkyLighting(RenderGraph& graph);
        void AddDeferredLightingPass(RenderGraph& graph, const char* name, ShaderID pixelShader,
            const ScenePassInputs& inputs, bool additive);
        enum class ForwardPass { EqualDepth, Opaque };
        void RenderForwardOpaque(RenderGraph& graph, ForwardPass pass);
        void RenderCartoonBasePass(RenderGraph& graph);
        void RenderEditorPrimitives(RenderGraph& graph);
        RenderGraphTextureHandle RenderReflectionSceneColor(RenderGraph& graph);
        void RenderScreenSpaceReflections(RenderGraph& graph);
        void RenderSurfaceContact(RenderGraph& graph);
        void RenderDistortion(RenderGraph& graph);
        void RenderTranslucencyDepth(RenderGraph& graph);
        RenderGraphTextureHandle RenderMeshPassToTexture(RenderGraph& graph, const char* name, const char* textureName,
            const std::vector<MeshDrawCommand>& draws, const ShaderArguments& arguments,
            RenderBackendTextureFormat format = RenderBackendTextureFormat::R16G16B16A16Float);
        enum class TranslucencyPass { Early, Standard, AfterDOF };
        void RenderTranslucency(RenderGraph& graph, TranslucencyPass stage);
        void ComposeSeparateTranslucency(RenderGraph& graph);
        void ResolveSceneDepth(RenderGraph& graph);
        void RenderPostProcessing(RenderGraph& graph);
        RenderGraphTextureHandle RenderSelectionDepth(RenderGraph& graph);
        void ResolveSceneColor(RenderGraph& graph);

        RenderGraphTextureHandle AddFarDepthOfFieldPasses(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddScreenSpaceOutlinePass(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddBloomPasses(RenderGraph& graph, RenderGraphTextureHandle color);
        bool RenderFog(RenderGraph& graph, const char* name, RenderGraphTextureHandle& color,
            const PostProcessMaterialPass& pass);
        void AddLightWrapPasses(RenderGraph& graph, const PostProcessMaterialPass& pass);
        void AddLocalExposurePasses(RenderGraph& graph, ScenePassInputs& inputs, const ShaderBindings& bindings);
        static std::string IndexedPostProcessEvent(const char* name, size_t index);
        RenderGraphTextureHandle AddPostProcessMaterialPass(RenderGraph& graph, const char* eventName,
            const PostProcessMaterialPass& pass, RenderGraphTextureHandle color, RenderGraphTextureHandle bloom);
        RenderGraphTextureHandle BlendPostProcessMaterial(RenderGraph& graph, RenderGraphTextureHandle base,
            RenderGraphTextureHandle result, float weight, const char* eventName = "PostProcessMaterial");
        RenderGraphTextureHandle AddConvolutionBloomPasses(RenderGraph& graph, RenderGraphTextureHandle color, const ShaderBindings& bindings);
        RenderGraphTextureHandle AddTonemapPass(RenderGraph& graph, RenderGraphTextureHandle color, RenderGraphTextureHandle bloom);
        RenderGraphTextureHandle AddFXAAPass(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddTemporalAAPasses(RenderGraph& graph, RenderGraphTextureHandle color);
        RenderGraphTextureHandle AddBloomPyramidPasses(RenderGraph& graph, RenderGraphTextureHandle color);

        // Shared fullscreen draw helpers for the view.
        enum class ScreenPassEntry { Main, AmbientOcclusion, ColorGrading, LocalExposure, ScreenFog, LightWrapSetup, LightWrapComposite };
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
        const FinalPostProcessSettings& postProcess;
        SceneShadowData shadows;
        bool depthPrepass = false;
        bool hasBackground = false;
        ScenePassInputs deferredInputs;
        bool valid = true;
        std::shared_ptr<const MeshDrawList> meshDraws;
        struct ShadowDraw
        {
            glm::uvec4 viewport;
            glm::mat4 worldToClip;
            const SceneShadowProjection* projection;
            bool directional;
            uint32 layerMask;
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
