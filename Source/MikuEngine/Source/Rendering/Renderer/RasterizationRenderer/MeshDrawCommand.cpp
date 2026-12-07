#include "mikupch.h"
#include "MeshDrawCommand.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/SceneView.h"
#include "Rendering/Renderer/ShaderCollection.h"
#include "SceneDrawData.h"
#include <algorithm>
#include <cstring>

namespace MIKU
{
    MeshDrawList::MeshDrawList(RenderGraph& graph, const SceneView& view, const ShaderCollection& shaders)
        : viewMode(view.GetViewMode()), vertexShader(shaders.GetShader(ShaderID::SceneVS)),
          pixelShader(shaders.GetShader(viewMode == SceneViewMode::Lit ? ShaderID::ScenePS : ShaderID::UnlitPS))
    {
        std::vector<SceneShader::DrawTransform> matrices;
        std::vector<uint32> parameterWords;
        for (const PrimitiveSceneProxy* primitive : view.GetRenderScene()->GetPrimitives())
        {
            if (!primitive->visible || primitive->meshBatches.empty()) { continue; }
            const glm::mat4& world = primitive->localToWorld;
            const float determinant = glm::determinant(world);
            const glm::mat4 normal = determinant != 0.0f ? glm::transpose(glm::inverse(world)) : glm::mat4(1.0f);
            const uint32 transformIndex = static_cast<uint32>(matrices.size());
            const glm::mat4 localToClip = view.GetWorldToClipMatrix() * world;
            matrices.push_back({localToClip, normal, world, glm::mat4(view.GetWorldToViewRotation()) * normal});
            for (const MeshBatch& batch : primitive->meshBatches)
            {
                if (!batch.vertexBuffer || !batch.baseColorTexture) { valid = Log::Error("Mesh batch resources are missing"); return; }
                const float depth = (localToClip * glm::vec4(batch.localCenter, 1.0f)).w;
                std::vector<MeshDrawCommand>& passDraws = batch.alphaMode == MaterialAlphaMode::Blend ? translucent : opaque;
                passDraws.push_back({graph.ImportExternalBuffer(batch.vertexBuffer, "SceneVertices"),
                    graph.ImportExternalTexture(batch.baseColorTexture, "BaseColor"), batch.firstVertex, batch.vertexCount,
                    transformIndex, batch.baseColorFactor * primitive->materialTint, batch.alphaMode, batch.alphaCutoff, batch.doubleSided, determinant < 0.0f, depth,
                    viewMode == SceneViewMode::Lit && batch.pixelShader ? batch.pixelShader : pixelShader,
                    viewMode == SceneViewMode::Lit && batch.rampTexture
                        ? graph.ImportExternalTexture(batch.rampTexture, "ToonRamp") : RenderGraphTextureHandle{},
                    viewMode == SceneViewMode::Lit && batch.sphereTexture
                        ? graph.ImportExternalTexture(batch.sphereTexture, "SphereMap") : RenderGraphTextureHandle{},
                    batch.sphereMode});
                if (viewMode == SceneViewMode::Lit && !batch.surfaceParameterWords.empty())
                {
                    if (parameterWords.size() + batch.surfaceParameterWords.size() > UINT32_MAX / sizeof(uint32))
                    { valid = Log::Error("Surface parameters exceed the addressable buffer size"); return; }
                    const size_t firstWord = parameterWords.size();
                    passDraws.back().surfaceParametersOffset = static_cast<uint32>(firstWord * sizeof(uint32));
                    parameterWords.insert(parameterWords.end(), batch.surfaceParameterWords.begin(), batch.surfaceParameterWords.end());
                    for (const SurfaceTextureBinding& binding : batch.surfaceParameterTextures)
                    {
                        const uint32 word = binding.byteOffset / sizeof(uint32);
                        const int32 index = binding.texture ? binding.texture->GetShaderResourceIndex() : -1;
                        if (index < 0 || binding.byteOffset % sizeof(uint32) || word >= batch.surfaceParameterWords.size())
                        { valid = Log::Error("Invalid surface texture parameter binding"); return; }
                        parameterWords[firstWord + word] = static_cast<uint32>(index);
                        const RenderGraphTextureHandle handle = graph.ImportExternalTexture(binding.texture, "SurfaceTexture");
                        if (std::find(surfaceTextures.begin(), surfaceTextures.end(), handle) == surfaceTextures.end())
                        { surfaceTextures.push_back(handle); }
                    }
                }
            }
        }
        // Equal-depth batches retain their registration order, including alpha-masked geometry in the opaque pass.
        std::stable_sort(translucent.begin(), translucent.end(),
            [](const MeshDrawCommand& a, const MeshDrawCommand& b) { return a.viewDepth > b.viewDepth; });
        if (matrices.empty()) { return; }
        if (!vertexShader || !pixelShader) { valid = Log::Error("Scene shaders are missing"); return; }
        if (!parameterWords.empty())
        {
            const RenderBackendBufferDescription parametersDesc = RenderBackendBufferDescription::Create(
                sizeof(uint32), static_cast<uint32>(parameterWords.size()), RenderBackendBufferCreateFlags::ShaderResource);
            surfaceParameters = graph.CreateBuffer(parametersDesc, "SurfaceParameters");
            graph.UploadBufferDeferred(surfaceParameters, parameterWords.data(), parametersDesc.size,
                                       RenderGraphSourceDataLifetimeHint::OnlyValidNow);
        }
        const RenderBackendBufferDescription desc = RenderBackendBufferDescription::Create(sizeof(SceneShader::DrawTransform), static_cast<uint32>(matrices.size()),
            RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
        std::vector<SceneShader::SceneLight> sceneLights;
        for (const RenderLight& entry : view.GetRenderScene()->GetLights())
        {
            sceneLights.push_back({entry.position, static_cast<uint32>(entry.type), entry.direction, entry.coneCosine,
                                   entry.color, entry.intensity, entry.range, {}});
        }
        if (!sceneLights.empty())
        {
            lightCount = static_cast<uint32>(sceneLights.size());
            const RenderBackendBufferDescription lightDesc = RenderBackendBufferDescription::Create(sizeof(SceneShader::SceneLight), lightCount,
                RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
            lights = graph.CreateBuffer(lightDesc, "ViewLights");
            graph.UploadBufferDeferred(lights, sceneLights.data(), lightDesc.size, RenderGraphSourceDataLifetimeHint::OnlyValidNow);
        }
        transforms = graph.CreateBuffer(desc, "DrawTransforms");
        graph.UploadBufferDeferred(transforms, matrices.data(), desc.size, RenderGraphSourceDataLifetimeHint::OnlyValidNow);
    }

    void MeshDrawList::DeclareReads(RenderGraphBuilder& builder) const
    {
        if (lights) { builder.ReadBuffer(lights, RenderBackendResourceState::ShaderResource); }
        if (transforms) { builder.ReadBuffer(transforms, RenderBackendResourceState::ShaderResource); }
        if (surfaceParameters) { builder.ReadBuffer(surfaceParameters, RenderBackendResourceState::ShaderResource); }
        for (RenderGraphTextureHandle texture : surfaceTextures)
        { builder.ReadTexture(texture, RenderBackendResourceState::ShaderResource); }
        auto declare = [&](const std::vector<MeshDrawCommand>& draws)
        {
            for (const MeshDrawCommand& draw : draws)
            {
                builder.ReadBuffer(draw.vertices, RenderBackendResourceState::ShaderResource);
                if (draw.sphereTexture) { builder.ReadTexture(draw.sphereTexture, RenderBackendResourceState::ShaderResource); }
                if (draw.rampTexture) { builder.ReadTexture(draw.rampTexture, RenderBackendResourceState::ShaderResource); }
                builder.ReadTexture(draw.albedo, RenderBackendResourceState::ShaderResource);
            }
        };
        declare(opaque);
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

    void MeshDrawList::Record(const std::vector<MeshDrawCommand>& draws, RenderBackendCommandList& commands,
                              const RenderGraphResourceRegistry& registry) const
    {
        if (draws.empty()) { return; }
        const bool blendAlpha = draws.front().alphaMode == MaterialAlphaMode::Blend;
        RenderBackendGraphicsPipelineStateDescription pipeline{};
        pipeline.depthStencilState.depthTestEnable = true;
        pipeline.depthStencilState.depthWriteEnable = !blendAlpha;
        pipeline.depthStencilState.depthCompareFunction = SceneView::DepthTest;
        RenderBackendColorBlendAttachmentState& blend = pipeline.colorBlendState.targetBlends[0];
        blend.blendEnable = blendAlpha;
        blend.srcColorBlendFactor = RenderBackendBlendFactor::SrcAlpha;
        blend.dstColorBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;
        blend.dstAlphaBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;

        SceneShader::DrawConstants data{};
        pipeline.rasterizationState.fillMode = viewMode == SceneViewMode::Wireframe
            ? RenderBackendRasterizationFillMode::Wireframe : RenderBackendRasterizationFillMode::Solid;
        data.viewMode = static_cast<uint32>(viewMode);
        data.lightCount = lightCount;
        if (lights) { data.lightsBufferIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(lights); }
        data.transformsBufferIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(transforms);
        if (surfaceParameters) { data.surfaceParametersIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(surfaceParameters); }
        data.blendAlpha = blendAlpha;
        for (const MeshDrawCommand& draw : draws)
        {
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
            commands.Draw(vertexShader, draw.pixelShader, pipeline, constants, draw.vertexCount, 1, 0, 0,
                          RenderBackendPrimitiveTopology::TriangleList);
        }
    }
}
