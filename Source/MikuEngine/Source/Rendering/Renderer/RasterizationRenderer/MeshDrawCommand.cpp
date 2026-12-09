#include "mikupch.h"
#include "MeshDrawCommand.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/SceneView.h"
#include "Rendering/Renderer/ShaderCollection.h"
#include "Rendering/Renderer/SceneTextures.h"
#include "SceneDrawData.h"
#include <algorithm>
#include <cstring>

namespace MIKU
{
    MeshDrawList::MeshDrawList(RenderGraph& graph, const SceneView& view, const ShaderCollection& shaders,
                              const SceneShadowData* shadows, bool depthPrimed, const glm::mat4* worldToClipOverride,
                              const SceneTextures* sceneTextures)
        : viewMode(view.GetViewMode()), vertexShader(shaders.GetShader(ShaderID::SceneVS)),
          pixelShader(shaders.GetShader(viewMode == SceneViewMode::Lit ? ShaderID::ScenePS : ShaderID::UnlitPS)),
          depthShader(shaders.GetShader(ShaderID::DepthOnlyPS)), depthNormalsShader(shaders.GetShader(ShaderID::DepthNormalsPS)),
          depthPrimed(depthPrimed)
    {
        if (sceneTextures)
        {
            sceneDepth = depthPrimed ? sceneTextures->depth : RenderGraphTextureHandle{};
            sceneNormals = sceneTextures->normals;
            sceneShadingMask = sceneTextures->shadingMask;
            sceneLighting = sceneTextures->lighting;
        }
        std::vector<SceneShader::DrawTransform> matrices;
        std::vector<uint32> parameterWords;
        for (const PrimitiveSceneProxy* primitive : view.GetRenderScene()->GetPrimitives())
        {
            if (!primitive->visible || primitive->meshBatches.empty()) { continue; }
            if (worldToClipOverride && (!primitive->castsShadow || primitive->isSky)) { continue; }
            const glm::mat4& world = primitive->localToWorld;
            const float determinant = glm::determinant(world);
            const glm::mat4 normal = determinant != 0.0f ? glm::transpose(glm::inverse(world)) : glm::mat4(1.0f);
            const uint32 transformIndex = static_cast<uint32>(matrices.size());
            const glm::mat4 localToClip = (worldToClipOverride ? *worldToClipOverride : view.GetWorldToClipMatrix()) * world;
            matrices.push_back({localToClip, normal, world, glm::mat4(view.GetWorldToViewRotation()) * normal});
            for (const MeshBatch& batch : primitive->meshBatches)
            {
                if (!batch.vertexBuffer || !batch.baseColorTexture) { valid = Log::Error("Mesh batch resources are missing"); return; }
                const float depth = (localToClip * glm::vec4(batch.localCenter, 1.0f)).w;
                std::vector<MeshDrawCommand>& passDraws = primitive->isSky ? sky
                    : batch.alphaMode == MaterialAlphaMode::Blend ? translucent : opaque;
                passDraws.push_back({graph.ImportExternalBuffer(batch.vertexBuffer, "SceneVertices"),
                    graph.ImportExternalTexture(batch.baseColorTexture, "BaseColor"), batch.firstVertex, batch.vertexCount,
                    transformIndex, batch.baseColorFactor * primitive->materialTint, batch.alphaMode, batch.alphaCutoff, batch.doubleSided, determinant < 0.0f, depth,
                    viewMode == SceneViewMode::Lit && batch.pixelShader ? batch.pixelShader : pixelShader,
                    viewMode == SceneViewMode::Lit && batch.rampTexture
                        ? graph.ImportExternalTexture(batch.rampTexture, "ToonRamp") : RenderGraphTextureHandle{},
                    viewMode == SceneViewMode::Lit && batch.sphereTexture
                        ? graph.ImportExternalTexture(batch.sphereTexture, "SphereMap") : RenderGraphTextureHandle{},
                    batch.sphereMode});
                passDraws.back().isSky = primitive->isSky;
                passDraws.back().renderState = batch.renderState;
                passDraws.back().depthNormalsProgram = batch.depthNormalsShader;
                if (batch.customVertexAttributes)
                {
                    passDraws.back().customVertexAttributes = graph.ImportExternalBuffer(batch.customVertexAttributes, "MeshAttributes");
                    passDraws.back().customVertexStride = batch.customVertexStride;
                }
                if (viewMode == SceneViewMode::Lit && !batch.surfaceParameters.words.empty())
                {
                    if (!AppendShaderParameters(graph, batch.surfaceParameters, parameterWords, surfaceTextures, surfaceBuffers,
                        passDraws.back().surfaceParametersOffset)) { valid = false; return; }
                }
            }
        }
        // Equal-depth batches retain their registration order, including alpha-masked geometry in the opaque pass.
        std::stable_sort(translucent.begin(), translucent.end(),
            [](const MeshDrawCommand& a, const MeshDrawCommand& b) {
                if (a.renderState.translucencySortPriority != b.renderState.translucencySortPriority)
                { return a.renderState.translucencySortPriority < b.renderState.translucencySortPriority; }
                return a.viewDepth > b.viewDepth;
            });
        if (!matrices.empty() && (!vertexShader || !pixelShader)) { valid = Log::Error("Scene shaders are missing"); return; }
        const SceneRenderSettings& settings = view.GetRenderScene()->GetRenderSettings();
        SceneShader::ViewUniforms viewData{};
        viewData.cameraPosition = glm::vec4(view.GetCameraPosition(), 1.0f);
        viewData.viewportSize = {view.displayWidth, view.displayHeight, 1.0f / view.displayWidth, 1.0f / view.displayHeight};
        viewData.linearOutput = settings.UsesHdr();
        viewData.worldToView = view.GetViewMatrix();
        viewData.viewToWorld = glm::inverse(viewData.worldToView);
        viewData.viewToClip = view.GetProjectionMatrix();
        viewData.clipToView = glm::inverse(viewData.viewToClip);
        viewData.worldToClip = view.GetWorldToClipMatrix();
        viewData.clipToWorld = glm::inverse(viewData.worldToClip);
        viewData.unjitteredWorldToClip = view.GetUnjitteredWorldToClipMatrix();
        viewData.unjitteredClipToWorld = glm::inverse(viewData.unjitteredWorldToClip);
        const glm::mat4& projection = view.GetProjectionMatrix();
        const glm::mat4& unjittered = view.GetUnjitteredProjectionMatrix();
        viewData.depthReconstruction = {1.f / projection[3][2], projection[2][2] / projection[3][2],
            projection[3][2] / (1.f + projection[2][2]), projection[3][2] / projection[2][2]};
        const glm::vec2 jitter = glm::vec2(projection[2] - unjittered[2]) * glm::vec2(view.displayWidth, view.displayHeight) * .5f;
        viewData.temporalJitter = {jitter.x, jitter.y, jitter.x / view.displayWidth, jitter.y / view.displayHeight};
        if (shadows && shadows->depth)
        {
            shadowDepth = shadows->depth;
            viewData.worldToShadow = shadows->worldToShadow;
            viewData.shadowParameters = {settings.shadowBias, settings.shadowStrength, 0, 0};
            viewData.hasShadows = 1;
            viewData.shadowLightIndex = shadows->lightIndex;
            const glm::vec2 atlas = shadows->atlasExtent;
            const glm::uvec4& viewport = shadows->viewport;
            viewData.shadowAtlasTransform = {viewport.x / atlas.x, 1.f - (viewport.y + viewport.w) / atlas.y,
                viewport.z / atlas.x, viewport.w / atlas.y};
        }
        const RenderBackendBufferDescription viewDescription = RenderBackendBufferDescription::Create(
            sizeof(SceneShader::ViewUniforms), 1, RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
        viewUniforms = graph.CreateBuffer(viewDescription, "ViewUniforms");
        for (const RenderLight& light : view.GetRenderScene()->GetLights())
        { if (light.type == RenderLightType::Directional) { ++viewData.directionalLightCount; } }
        graph.UploadBufferDeferred(viewUniforms, &viewData, sizeof(viewData), RenderGraphSourceDataLifetimeHint::OnlyValidNow);
        if (!parameterWords.empty())
        {
            const RenderBackendBufferDescription parametersDesc = RenderBackendBufferDescription::Create(
                sizeof(uint32), static_cast<uint32>(parameterWords.size()), RenderBackendBufferCreateFlags::ShaderResource);
            surfaceParameters = graph.CreateBuffer(parametersDesc, "SurfaceParameters");
            graph.UploadBufferDeferred(surfaceParameters, parameterWords.data(), parametersDesc.size,
                                       RenderGraphSourceDataLifetimeHint::OnlyValidNow);
        }
        std::vector<SceneShader::SceneLight> sceneLights;
        for (const RenderLight& entry : view.GetRenderScene()->GetLights())
        {
            SceneShader::SceneLight light{};
            light.position = entry.position;
            light.type = static_cast<uint32>(entry.type);
            light.direction = entry.direction;
            light.coneCosine = entry.coneCosine;
            light.color = entry.color;
            light.intensity = entry.intensity;
            light.range = entry.range;
            light.sourceRadius = entry.sourceRadius;
            light.sourceLength = entry.sourceLength;
            light.falloffExponent = entry.falloffExponent;
            light.innerConeCosine = entry.innerConeCosine;
            light.inverseSquaredFalloff = entry.inverseSquaredFalloff;
            light.diffuseScale = entry.shading.diffuseScale;
            light.specularScale = entry.shading.specularScale;
            light.shadingModel = static_cast<uint32>(entry.shading.model);
            light.toonThreshold = entry.shading.threshold;
            light.albedoBlend = entry.shading.albedoBlend;
            light.materialMask = entry.shading.materialMask;
            light.normalInfluence = entry.shading.normalInfluence;
            const LightShadowBias bias = entry.shadowBias.value_or(LightShadowBias{settings.shadowBias, settings.shadowBias, settings.shadowBias});
            light.shadowBias = {bias.slope, bias.normal, bias.depth};
            sceneLights.push_back(light);
        }
        if (!sceneLights.empty())
        {
            lightCount = static_cast<uint32>(sceneLights.size());
            const RenderBackendBufferDescription lightDesc = RenderBackendBufferDescription::Create(sizeof(SceneShader::SceneLight), lightCount,
                RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
            lights = graph.CreateBuffer(lightDesc, "ViewLights");
            graph.UploadBufferDeferred(lights, sceneLights.data(), lightDesc.size, RenderGraphSourceDataLifetimeHint::OnlyValidNow);
        }
        if (matrices.empty()) { return; }
        const RenderBackendBufferDescription desc = RenderBackendBufferDescription::Create(sizeof(SceneShader::DrawTransform), static_cast<uint32>(matrices.size()),
            RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
        transforms = graph.CreateBuffer(desc, "DrawTransforms");
        graph.UploadBufferDeferred(transforms, matrices.data(), desc.size, RenderGraphSourceDataLifetimeHint::OnlyValidNow);
    }

    void MeshDrawList::DeclareReads(RenderGraphBuilder& builder) const
    {
        DeclareResources(builder, true);
    }

    void MeshDrawList::DeclareDepthReads(RenderGraphBuilder& builder) const
    {
        DeclareResources(builder, false);
    }

    void MeshDrawList::DeclareResources(RenderGraphBuilder& builder, bool surfacePass) const
    {
        if (surfacePass)
        {
            if (sceneDepth) { builder.ReadTexture(sceneDepth, RenderBackendResourceState::DepthStencilReadOnly); }
            if (sceneNormals) { builder.ReadTexture(sceneNormals, RenderBackendResourceState::ShaderResource); }
            if (sceneShadingMask) { builder.ReadTexture(sceneShadingMask, RenderBackendResourceState::ShaderResource); }
            if (sceneLighting) { builder.ReadTexture(sceneLighting, RenderBackendResourceState::ShaderResource); }
        }
        if (viewUniforms) { builder.ReadBuffer(viewUniforms, RenderBackendResourceState::ShaderResource); }
        if (shadowDepth) { builder.ReadTexture(shadowDepth, RenderBackendResourceState::ShaderResource); }
        if (lights) { builder.ReadBuffer(lights, RenderBackendResourceState::ShaderResource); }
        if (transforms) { builder.ReadBuffer(transforms, RenderBackendResourceState::ShaderResource); }
        if (surfaceParameters) { builder.ReadBuffer(surfaceParameters, RenderBackendResourceState::ShaderResource); }
        for (RenderGraphTextureHandle texture : surfaceTextures)
        { builder.ReadTexture(texture, RenderBackendResourceState::ShaderResource); }
        for (RenderGraphBufferHandle buffer : surfaceBuffers)
        { builder.ReadBuffer(buffer, RenderBackendResourceState::ShaderResource); }
        auto declare = [&](const std::vector<MeshDrawCommand>& draws)
        {
            for (const MeshDrawCommand& draw : draws)
            {
                builder.ReadBuffer(draw.vertices, RenderBackendResourceState::ShaderResource);
                if (draw.customVertexAttributes) { builder.ReadBuffer(draw.customVertexAttributes, RenderBackendResourceState::ShaderResource); }
                if (draw.sphereTexture) { builder.ReadTexture(draw.sphereTexture, RenderBackendResourceState::ShaderResource); }
                if (draw.rampTexture) { builder.ReadTexture(draw.rampTexture, RenderBackendResourceState::ShaderResource); }
                builder.ReadTexture(draw.albedo, RenderBackendResourceState::ShaderResource);
            }
        };
        declare(opaque);
        declare(sky);
        declare(translucent);
    }

    void MeshDrawList::DrawOpaque(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        Record(opaque, commands, registry);
    }

    void MeshDrawList::DrawTranslucent(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        Record(translucent, commands, registry);
    }

    void MeshDrawList::DrawSky(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        Record(sky, commands, registry);
    }

    void MeshDrawList::DrawDepth(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        Record(opaque, commands, registry, MeshPass::Depth);
    }

    void MeshDrawList::DrawDepthNormals(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const
    {
        Record(opaque, commands, registry, MeshPass::DepthNormals);
        Record(translucent, commands, registry, MeshPass::DepthNormals);
    }

    void MeshDrawList::Record(const std::vector<MeshDrawCommand>& draws, RenderBackendCommandList& commands,
                              const RenderGraphResourceRegistry& registry, MeshPass pass) const
    {
        if (draws.empty()) { return; }
        const bool blendAlpha = draws.front().alphaMode == MaterialAlphaMode::Blend;
        RenderBackendGraphicsPipelineStateDescription pipeline{};
        pipeline.depthStencilState.depthTestEnable = true;
        pipeline.depthStencilState.depthWriteEnable = pass != MeshPass::Base || (!blendAlpha && !depthPrimed);
        pipeline.depthStencilState.depthCompareFunction = pass == MeshPass::Base && depthPrimed
            ? SceneView::DepthTestOrEqual : SceneView::DepthTest;
        RenderBackendColorBlendAttachmentState& blend = pipeline.colorBlendState.targetBlends[0];
        blend.blendEnable = pass == MeshPass::Base && blendAlpha;
        blend.srcColorBlendFactor = RenderBackendBlendFactor::SrcAlpha;
        blend.dstColorBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;
        blend.dstAlphaBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;
        const RenderBackendColorBlendAttachmentState defaultBlend = blend;

        SceneShader::DrawConstants data{};
        pipeline.rasterizationState.fillMode = viewMode == SceneViewMode::Wireframe
            ? RenderBackendRasterizationFillMode::Wireframe : RenderBackendRasterizationFillMode::Solid;
        data.viewMode = static_cast<uint32>(viewMode);
        data.viewBufferIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(viewUniforms);
        data.sceneDepthTextureIndex = sceneDepth ? registry.GetTextureSRVBindlessResourceDescriptorIndex(sceneDepth) : UINT32_MAX;
        data.sceneNormalTextureIndex = sceneNormals ? registry.GetTextureSRVBindlessResourceDescriptorIndex(sceneNormals) : UINT32_MAX;
        data.sceneShadingMaskTextureIndex = sceneShadingMask ? registry.GetTextureSRVBindlessResourceDescriptorIndex(sceneShadingMask) : UINT32_MAX;
        data.sceneLightingTextureIndex = sceneLighting ? registry.GetTextureSRVBindlessResourceDescriptorIndex(sceneLighting) : UINT32_MAX;
        data.sceneColorTextureIndex = UINT32_MAX;
        data.sceneBloomTextureIndex = UINT32_MAX;
        if (shadowDepth) { data.shadowTextureIndex = registry.GetTextureSRVBindlessResourceDescriptorIndex(shadowDepth); }
        data.lightCount = lightCount;
        if (lights) { data.lightsBufferIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(lights); }
        data.transformsBufferIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(transforms);
        if (surfaceParameters) { data.surfaceParametersIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(surfaceParameters); }
        data.blendAlpha = blendAlpha;
        for (const MeshDrawCommand& draw : draws)
        {
            if (pass != MeshPass::Base && !draw.renderState.depthPrepass.value_or(!blendAlpha)) { continue; }
            blend = pass == MeshPass::Base && draw.renderState.colorBlend ? *draw.renderState.colorBlend : defaultBlend;
            if (pass == MeshPass::DepthNormals && !draw.renderState.prepassNormalWrite)
            { blend.writeMask = RenderBackendColorComponentFlags::None; }
            data.isSky = draw.isSky;
            pipeline.depthStencilState = {};
            pipeline.depthStencilState.depthTestEnable = true;
            pipeline.depthStencilState.depthWriteEnable = !draw.isSky && (pass != MeshPass::Base || (!blendAlpha && !depthPrimed));
            pipeline.depthStencilState.depthCompareFunction = draw.isSky ? SceneView::DepthTestOrEqual
                : pass == MeshPass::Base && depthPrimed ? SceneView::DepthTestOrEqual : SceneView::DepthTest;
            if (pass == MeshPass::Base && draw.renderState.depthStencil)
            { pipeline.depthStencilState = *draw.renderState.depthStencil; }
            if (pass == MeshPass::DepthNormals && draw.renderState.prepassDepthStencil)
            { pipeline.depthStencilState = *draw.renderState.prepassDepthStencil; }
            if (pass == MeshPass::DepthNormals && draw.renderState.prepassStencilReference)
            {
                if (!draw.renderState.prepassDepthStencil)
                {
                    pipeline.depthStencilState.stencilTestEnable = true;
                    pipeline.depthStencilState.frontFaceStencilPassOp = RenderBackendStencilOp::Replace;
                    pipeline.depthStencilState.backFaceStencilPassOp = RenderBackendStencilOp::Replace;
                }
                commands.SetStencilReference(*draw.renderState.prepassStencilReference);
            }
            else if (pipeline.depthStencilState.stencilTestEnable) { commands.SetStencilReference(draw.renderState.stencilReference); }
            const int32 baseColorIndex = registry.GetTextureSRVBindlessResourceDescriptorIndex(draw.albedo);
            const int32 sphereIndex = draw.sphereTexture ? registry.GetTextureSRVBindlessResourceDescriptorIndex(draw.sphereTexture) : 0;
            const int32 rampIndex = draw.rampTexture ? registry.GetTextureSRVBindlessResourceDescriptorIndex(draw.rampTexture) : 0;
            if (baseColorIndex < 0 || sphereIndex < 0 || rampIndex < 0) { continue; }
            pipeline.rasterizationState.frontFaceCounterClockwise = !draw.mirrored;
            pipeline.rasterizationState.cullMode = draw.doubleSided ? RenderBackendRasterizationCullMode::None : RenderBackendRasterizationCullMode::Back;
            data.transformIndex = draw.transformIndex;
            data.baseColorFactor = draw.baseColorFactor;
            data.alphaThreshold = draw.alphaMode == MaterialAlphaMode::Mask ? draw.alphaCutoff : 0.0f;
            data.vertexBufferIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(draw.vertices);
            data.customVertexStride = draw.customVertexStride;
            data.customVertexBufferIndex = draw.customVertexAttributes
                ? registry.GetBufferSRVBindlessResourceDescriptorIndex(draw.customVertexAttributes) : 0;
            data.baseColorIndex = static_cast<uint32>(baseColorIndex);
            data.firstVertex = draw.firstVertex;
            data.surfaceParametersOffset = draw.surfaceParametersOffset;
            data.sphereMode = draw.sphereTexture ? static_cast<uint32>(draw.sphereMode) : 0;
            data.sphereTextureIndex = static_cast<uint32>(sphereIndex);
            data.hasRampTexture = bool(draw.rampTexture);
            data.rampTextureIndex = static_cast<uint32>(rampIndex);
            RenderBackendPushConstantValues constants{};
            static_assert(sizeof(data) <= sizeof(constants.data));
            std::memcpy(constants.data, &data, sizeof(data));
            const RenderBackendShaderHandle selectedShader = pass == MeshPass::Depth ? depthShader
                : pass == MeshPass::DepthNormals ? (draw.depthNormalsProgram ? draw.depthNormalsProgram : depthNormalsShader) : draw.pixelShader;
            commands.Draw(vertexShader, selectedShader, pipeline, constants, draw.vertexCount, 1, 0, 0,
                          RenderBackendPrimitiveTopology::TriangleList);
        }
    }
}
