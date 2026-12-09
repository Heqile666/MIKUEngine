#include "mikupch.h"
#include "SceneTextures.h"
#include "SceneView.h"
#include "RenderScene.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"

namespace MIKU
{
    bool SceneTextures::Initialize(RenderGraph& graph, const SceneView& view)
    {
        const RenderBackendTextureFormat format = view.displayTexture->GetDesc().format;
        if (format != RenderBackendTextureFormat::R8G8B8A8Unorm)
        { return Log::Error("Scene renderer requires an RGBA8 display texture"); }

        display = graph.ImportExternalTexture(view.displayTexture, "DisplayTexture");
        const SceneRenderSettings& settings = view.GetRenderScene()->GetRenderSettings();
        const RenderBackendTextureFormat hdrFormat = settings.highPrecisionColor
            ? RenderBackendTextureFormat::R16G16B16A16Float : RenderBackendTextureFormat::R11G11B10Float;
        const RenderBackendTextureFormat colorFormat = settings.UsesHdr() ? hdrFormat : format;
        const RenderBackendTextureDesc colorDescription = RenderBackendTextureDesc::CreateTexture2D(
            view.displayWidth, view.displayHeight, 1, colorFormat,
            RenderBackendTextureClearValue(settings.backgroundBottom.x, settings.backgroundBottom.y, settings.backgroundBottom.z, 1.0f));
        color = graph.CreateTexture(colorDescription, "SceneColor");
        for (const PrimitiveSceneProxy* primitive : view.GetRenderScene()->GetPrimitives())
        {
            if (!primitive->visible) { continue; }
            for (const MeshBatch& batch : primitive->meshBatches)
            {
                hasStencil |= batch.renderState.prepassStencilReference.has_value() ||
                    (batch.renderState.prepassDepthStencil && batch.renderState.prepassDepthStencil->stencilTestEnable) ||
                    (batch.renderState.depthStencil && batch.renderState.depthStencil->stencilTestEnable);
                separateDepth |= batch.renderState.depthStencil && batch.renderState.depthStencil->depthWriteEnable;
            }
        }
        separateDepth |= hasStencil;
        const RenderBackendTextureFormat depthFormat = hasStencil ? RenderBackendTextureFormat::D32FloatS8Uint : RenderBackendTextureFormat::D32Float;
        RenderBackendTextureDesc depthDescription = RenderBackendTextureDesc::CreateTexture2D(
            view.displayWidth, view.displayHeight, 1, depthFormat,
            RenderBackendTextureClearValue::CreateDepthValue(SceneView::FarDepth));
        depthDescription.flags = RenderBackendTextureCreateFlags::DepthStencil | RenderBackendTextureCreateFlags::ShaderResource;
        depthStencil = graph.CreateTexture(depthDescription, "SceneDepthStencil");
        depth = separateDepth ? graph.CreateTexture(depthDescription, "SceneDepth") : depthStencil;
        if (settings.UsesHdr() || separateDepth)
        {
            normals = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(view.displayWidth, view.displayHeight, 1,
                RenderBackendTextureFormat::R16G16B16A16Float, RenderBackendTextureClearValue(0.5f, 0.5f, 1.0f, 0.0f)), "SceneNormals");
        }
        if (!settings.shadingMaskShader.empty())
        {
            shadingMask = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(view.displayWidth, view.displayHeight, 1,
                RenderBackendTextureFormat::R8G8Unorm), "ScreenShadingMask");
        }
        if (!settings.lightingShader.empty())
        {
            if (!settings.lightingDownsample || settings.lightingDownsample > 8)
            { return Log::Error("Scene lighting downsample must be between 1 and 8"); }
            lighting = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(
                (std::max)(view.displayWidth / settings.lightingDownsample, 1u),
                (std::max)(view.displayHeight / settings.lightingDownsample, 1u), 1,
                RenderBackendTextureFormat::R16G16B16A16Float), "SceneLighting");
        }
        return graph.IsValid();
    }
}
