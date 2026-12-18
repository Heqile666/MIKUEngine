#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/View/SceneViewState.h"
#include <glm/gtc/round.hpp>

namespace MIKU
{
    void SceneRenderer::RenderTranslucencyDepth(RenderGraph& graph)
    {
        const char* pass = meshDraws->HasWaterDepthPrepass() ? "SingleLayerWaterDepthPrepass" : "Translucency::DepthPrepass";
        textures.surfaceField = RenderMeshPassToTexture(graph, pass, "TranslucencyDepthNormals",
                                                        meshDraws->receivers, meshDraws->depthArguments);
    }

    // These fields use the same geometry, view and instance streams as the surface,
    // but must never change the opaque depth or feed back from the active color target.
    RenderGraphTextureHandle SceneRenderer::RenderMeshPassToTexture(RenderGraph& graph, const char* name, const char* textureName,
        const std::vector<MeshDrawCommand>& draws, const ShaderArguments& arguments, RenderBackendTextureFormat format)
    {
        const uint32 width = view.renderWidth, height = view.renderHeight;
        const auto field = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(width, height, 1,
            format, RenderBackendTextureClearValue(0.f, 0.f, 0.f, 0.f)), textureName);
        const auto meshes = meshDraws;
        graph.AddPass(name, RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            arguments.Declare(builder);
            meshes->DeclareInstances(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, field, RenderBackendRenderPassLoadOperation::Clear,
                                            RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(textures.depthStencil,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store,
                textures.hasStencil ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::None,
                textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthReadOnly_StencilReadOnly :
                                      RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess);
            // Retain the owner of the draw array until graph execution.
            return [meshes, &draws, arguments, width, height](RenderBackendCommandList& commands,
                                                             const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                SubmitMeshDrawCommands(commands, registry, draws, arguments, meshes->vertexShader, meshes->indirect);
            };
        });
        return field;
    }

    void SceneRenderer::RenderScreenSpaceReflections(RenderGraph& graph)
    {
        if (!meshDraws->needsReflections) { return; }
        ScreenPassInputs inputs{};
        inputs.normal = textures.surfaceField;
        inputs.color = meshDraws->reflectTranslucency ? RenderReflectionSceneColor(graph) : textures.color;
        if (!inputs.color) { valid = false; return; }
        inputs.depth = textures.depth;
        inputs.view = meshDraws->GetViewUniforms();
        SceneShader::ScreenPassConstants trace{};
        if (meshDraws->needsReflectionPyramid)
        {
            // Reduce the opaque snapshot before any depth-writing translucent draws.
            // Level zero is needed to handle odd edges and half precision exactly.
            uint32 width = glm::ceilPowerOfTwo(view.renderWidth);
            uint32 height = glm::ceilPowerOfTwo(view.renderHeight);
            // Sky vertices are pinned to reverse Z zero in the main pass.
            // Preserve their actual range for rays without writing scene depth.
            RenderGraphTextureHandle skyDepth;
            if (!meshDraws->reflectionSky.empty())
            {
                skyDepth = RenderMeshPassToTexture(graph, "ScreenSpaceReflections::SkyDepth", "ReflectionSkyDepth", meshDraws->reflectionSky,
                    meshDraws->surfaceArguments, RenderBackendTextureFormat::R32Float);
            }
            auto source = textures.depth;
            const char* events[] = {"ScreenSpaceReflections::HZB[0]", "ScreenSpaceReflections::HZB[1]", "ScreenSpaceReflections::HZB[2]"};
            const char* levels[] = {"ReflectionHalfDepth", "ReflectionQuarterDepth", "ReflectionEighthDepth"};
            for (uint32 level = 0; level < 3; ++level)
            {
                width = (width + 1u) / 2u;
                height = (height + 1u) / 2u;
                auto target = CreateScreenPassTarget(graph, levels[level], width, height, RenderBackendTextureFormat::R16Float);
                ScreenPassInputs reduction{};
                reduction.depth = source;
                if (level == 0) { reduction.color = skyDepth; }
                reduction.view = inputs.view;
                SceneShader::ScreenPassConstants settings{};
                settings.parameters.x = level == 0 ? 1.f : 0.f;
                AddScreenPass(graph, events[level], ShaderID::ReflectionDepthPS, reduction, target, width, height, settings);
                source = target;
                if (level == 0)
                {
                    trace.parameters.x = float(view.renderWidth) / (2.f * width);
                    trace.parameters.y = float(view.renderHeight) / (2.f * height);
                }
                if (level == 1) { inputs.quarterDepth = target; }
                if (level == 2) { inputs.eighthDepth = target; }
            }
            trace.parameters.z = view.GetViewState() ? float(view.GetViewState()->GetFrameIndex() & 7u) : 0.f;
        }
        textures.reflections = CreateScreenPassTarget(graph, "SceneReflections", view.renderWidth, view.renderHeight,
                                                       RenderBackendTextureFormat::R16G16B16A16Float);
        AddScreenPass(graph, meshDraws->HasWaterDepthPrepass() ? "SingleLayerWater::ScreenSpaceReflections" : "ScreenSpaceReflections", ShaderID::ScreenSpaceReflectionsPS, inputs, textures.reflections,
                      view.renderWidth, view.renderHeight, trace);
    }

    void SceneRenderer::RenderSurfaceContact(RenderGraph& graph)
    {
        if (!meshDraws->needsSurfaceContact) { return; }
        const uint32 width = (view.renderWidth + 1) / 2, height = (view.renderHeight + 1) / 2;
        ScreenPassInputs inputs{};
        inputs.normal = textures.surfaceField;
        inputs.depth = textures.depth;
        inputs.view = meshDraws->GetViewUniforms();
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.f / width, 1.f / height};
        textures.surfaceContact = CreateScreenPassTarget(graph, "SurfaceContactDistance", width, height,
                                                        RenderBackendTextureFormat::R16Float);
        AddScreenPass(graph, "Translucency::ContactDistance", ShaderID::SurfaceContactPS, inputs, textures.surfaceContact, width, height, settings);
    }

    void SceneRenderer::RenderDistortion(RenderGraph& graph)
    {
        if (meshDraws->distortion.empty()) { return; }
        ScreenPassInputs inputs{};
        inputs.normal = RenderMeshPassToTexture(graph, "Distortion::Accumulate", "DistortionVectors", meshDraws->distortion, meshDraws->surfaceArguments);
        inputs.color = textures.color;
        inputs.depth = textures.depth;
        inputs.view = meshDraws->GetViewUniforms();
        textures.color = graph.CreateTexture(graph.GetTextureDesc(inputs.color), "DistortedSceneColor");
        AddScreenPass(graph, "Distortion::Apply", ShaderID::DistortionApplyPS, inputs, textures.color,
                      view.renderWidth, view.renderHeight, SceneShader::ScreenPassConstants{});
    }
}
