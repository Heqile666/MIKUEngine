#include "mikupch.h"
#include "Rendering/Renderer/View/SceneDepth.h"
#include "SceneTextures.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Renderer/Scene/Scene.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"

namespace MIKU
{
    bool SceneTextures::Initialize(RenderGraph& graph, const SceneView& view)
    {
        const RenderBackendTextureFormat format = view.displayTexture->GetDesc().format;
        if (format != RenderBackendTextureFormat::R8G8B8A8Unorm)
        { return Log::Error("Scene renderer requires an RGBA8 display texture"); }

        display = graph.ImportExternalTexture(view.displayTexture, "DisplayTexture");
        const auto& settings = view.GetScene()->GetEnvironment();
        const RenderBackendTextureFormat hdrFormat = settings.HighPrecisionColor()
            ? RenderBackendTextureFormat::R16G16B16A16Float : RenderBackendTextureFormat::R11G11B10Float;
        const RenderBackendTextureFormat colorFormat = view.UsesHdr() ? hdrFormat : format;
        const RenderBackendTextureDesc colorDescription = RenderBackendTextureDesc::CreateTexture2D(
            view.renderWidth, view.renderHeight, 1, colorFormat,
            RenderBackendTextureClearValue(settings.clearColor.x, settings.clearColor.y, settings.clearColor.z, 1.0f));
        color = graph.CreateTexture(colorDescription, "SceneColor");
        bool needsCustomDepth = false;
        for (const PrimitiveSceneProxy* primitive : view.GetScene()->GetPrimitives())
        {
            if (!primitive->visible || primitive->shadowOnly) { continue; }
            for (const MeshBatch& batch : primitive->meshBatches)
            {
                needsCustomDepth |= batch.surface->renderState.customDepth.has_value() && !primitive->isSky;
                const auto& state = batch.surface->renderState;
                separateDepth |= state.isolatedLayer && !primitive->isSky;
                hasStencil |= (state.isolatedLayer && state.layerStencilMask) || state.prepassStencilReference.has_value() ||
                    (batch.surface->renderState.prepassDepthStencil && batch.surface->renderState.prepassDepthStencil->stencilTestEnable) ||
                    (batch.surface->renderState.depthStencil && batch.surface->renderState.depthStencil->stencilTestEnable);
                separateDepth |= batch.surface->renderState.depthStencil && batch.surface->renderState.depthStencil->depthWriteEnable;
            }
        }
        separateDepth |= hasStencil;
        const RenderBackendTextureFormat depthFormat = hasStencil ? RenderBackendTextureFormat::D32FloatS8Uint : RenderBackendTextureFormat::D32Float;
        RenderBackendTextureDesc depthDescription = RenderBackendTextureDesc::CreateTexture2D(
            view.renderWidth, view.renderHeight, 1, depthFormat,
            RenderBackendTextureClearValue::CreateDepthValue(SceneDepth::Far));
        depthDescription.flags = RenderBackendTextureCreateFlags::DepthStencil | RenderBackendTextureCreateFlags::ShaderResource;
        if (needsCustomDepth)
        {
            auto custom = depthDescription;
            custom.format = RenderBackendTextureFormat::D32FloatS8Uint;
            customDepth = graph.CreateTexture(custom, "CustomDepthStencil");
        }
        depthStencil = graph.CreateTexture(depthDescription, "SceneDepthStencil");
        depth = separateDepth ? graph.CreateTexture(depthDescription, "SceneDepth") : depthStencil;
        if (view.UsesHdr() || separateDepth)
        {
            normals = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(view.renderWidth, view.renderHeight, 1,
                RenderBackendTextureFormat::R16G16B16A16Float, RenderBackendTextureClearValue(0.5f, 0.5f, 1.0f, 0.0f)), "SceneNormals");
        }
        const auto* tonemapper = view.GetReplacingTonemapper();
        const bool maskForShadows = settings.shadingMask.shader && settings.shadingMask.shader->layout.readsSurfaceMask;
        if (view.UsesHdr() && (maskForShadows || (tonemapper && tonemapper->bindings.shader->lightWrapSetup)))
        {
            // Optional depth-prepass MRT. Background and unmarked surfaces start at zero.
            const auto maskFormat = maskForShadows ? RenderBackendTextureFormat::R8G8B8A8Unorm : RenderBackendTextureFormat::R8G8Unorm;
            surfaceMask = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(view.renderWidth, view.renderHeight, 1,
                maskFormat, RenderBackendTextureClearValue(0.f, 0.f, 0.f, 0.f)), "SurfaceMask");
        }
        if (settings.shadingMask.shader)
        {
            shadingMask = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(view.renderWidth, view.renderHeight, 1,
                RenderBackendTextureFormat::R8G8Unorm), "ScreenShadingMask");
        }
        if (settings.lighting.shader)
        {
            if (!settings.lightingDownsample || settings.lightingDownsample > 8)
            { return Log::Error("Scene lighting downsample must be between 1 and 8"); }
            lighting = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(
                (std::max)(view.renderWidth / settings.lightingDownsample, 1u),
                (std::max)(view.renderHeight / settings.lightingDownsample, 1u), 1,
                RenderBackendTextureFormat::R16G16B16A16Float), "SceneLighting");
        }
        return graph.IsValid();
    }
}
