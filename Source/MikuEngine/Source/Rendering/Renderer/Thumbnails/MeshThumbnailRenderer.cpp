#include "mikupch.h"
#include "Rendering/Renderer/View/SceneDepth.h"
#include "MeshThumbnailRenderer.h"
#include "Foundation/Log/Log.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/round.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace MIKU
{
    namespace
    {
        // Layout of cbuffer Preview in MeshThumbnail.hlsl. Vertices stay in import coordinates.
        struct PreviewConstants
        {
            glm::mat4 normalizedToClip;
            glm::vec3 boundsCenter;
            float inverseExtent;
            glm::vec3 cameraPosition;
            uint32 vertexIndex;
        };
        static_assert(sizeof(PreviewConstants) == 96);
        static_assert(sizeof(PreviewConstants) <= sizeof(RenderBackendPushConstantValues::data));

        bool FrameMesh(const MeshThumbnailGeometry& geometry, PreviewConstants& view)
        {
            const glm::dvec3 minimum(geometry.boundsMin), maximum(geometry.boundsMax);
            const glm::dvec3 half = (maximum - minimum) * .5;
            const double extent = std::max({half.x, half.y, half.z});
            if (!(extent > 0.0) || !std::isfinite(extent) || !std::isfinite(static_cast<float>(1.0 / extent)))
            { return Log::Error("Mesh thumbnail has invalid bounds"); }

            view.boundsCenter = glm::vec3(minimum + half);
            view.inverseExtent = static_cast<float>(1.0 / extent);
            const glm::vec3 eyeAxis = glm::normalize(glm::vec3(.24f, .12f, 1.f));
            const glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0, 1, 0), eyeAxis));
            const glm::vec3 up = glm::cross(eyeAxis, right);
            const glm::vec3 halfSize(half / extent);
            const float fov = glm::radians(32.f);
            constexpr float frameCoverage = .91f;
            const float fieldSlope = frameCoverage * std::tan(fov * .5f);
            float distance = 0.f;
            // Fit all eight corners, including the perspective enlargement of the near side.
            for (int corner = 0; corner < 8; ++corner)
            {
                const glm::vec3 position = halfSize * glm::vec3(corner & 1 ? 1.f : -1.f, corner & 2 ? 1.f : -1.f, corner & 4 ? 1.f : -1.f);
                const float projected = std::max(std::abs(glm::dot(right, position)), std::abs(glm::dot(up, position)));
                distance = std::max(distance, glm::dot(eyeAxis, position) + projected / fieldSlope);
            }
            const float depthExtent = glm::dot(glm::abs(eyeAxis), halfSize);
            distance = std::max(distance, depthExtent + .02f);
            view.cameraPosition = eyeAxis * distance;
            const glm::mat4 basis = glm::lookAtRH(view.cameraPosition, glm::vec3(0.f), up);
            const float nearPlane = std::max(.001f, distance - depthExtent - .01f);
            const float farPlane = distance + depthExtent + .01f;
            view.normalizedToClip = glm::perspectiveRH_ZO(fov, 1.f, farPlane, nearPlane) * basis;
            return true;
        }
    }

    bool AddMeshThumbnailPass(RenderGraph& graph, ShaderLibrary& shaders, const MeshThumbnailGeometry& geometry,
                              uint32 size, RenderGraphPersistentTexture*& output)
    {
        if (!size || geometry.vertices.empty() || geometry.vertices.size() % 3 ||
            geometry.vertices.size() > UINT32_MAX / sizeof(SceneVertex)) { return false; }
        PreviewConstants view{};
        if (!FrameMesh(geometry, view)) { return false; }
        const RenderBackendShaderHandle vertexShader = shaders.GetOrLoadShader(ShaderID::MeshThumbnailVS);
        const RenderBackendShaderHandle pixelShader = shaders.GetOrLoadShader(ShaderID::MeshThumbnailPS);
        if (!vertexShader || !pixelShader) { return false; }

        const uint32 count = static_cast<uint32>(geometry.vertices.size());
        // Assets of nearby sizes share a transient GPU buffer once their draw has been recorded.
        constexpr uint32 maxVertices = UINT32_MAX / sizeof(SceneVertex);
        const uint32 capacity = (std::min)(glm::ceilPowerOfTwo(count), maxVertices);
        const RenderBackendBufferDescription vertexDesc(sizeof(SceneVertex), capacity,
            RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
        const RenderGraphBufferHandle vertices = graph.CreateBuffer(vertexDesc, "Mesh thumbnail vertices");
        graph.UploadBufferDeferred(vertices, geometry.vertices.data(), uint64(count) * sizeof(SceneVertex),
                                   RenderGraphSourceDataLifetimeHint::ValidUntilExecution);

        const RenderBackendTextureDesc colorDesc = RenderBackendTextureDesc::CreateTexture2D(size, size, 1,
            RenderBackendTextureFormat::R8G8B8A8Unorm, RenderBackendTextureClearValue(.105f, .122f, .147f, 1.f),
            RenderBackendResourceState::ShaderResource);
        RenderBackendTextureDesc depthDesc = RenderBackendTextureDesc::CreateTexture2D(size, size, 1,
            RenderBackendTextureFormat::D32Float, RenderBackendTextureClearValue::CreateDepthValue(SceneDepth::Far),
            RenderBackendResourceState::ShaderResource);
        depthDesc.flags = RenderBackendTextureCreateFlags::DepthStencil | RenderBackendTextureCreateFlags::ShaderResource;
        const RenderGraphTextureHandle color = graph.CreateTexture(colorDesc, "Mesh thumbnail");
        const RenderGraphTextureHandle depth = graph.CreateTexture(depthDesc, "Mesh thumbnail depth");
        if (!graph.IsValid()) { return false; }

        graph.AddPass("Mesh thumbnail", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            builder.ReadBuffer(vertices, RenderBackendResourceState::ShaderResource);
            builder.SetRenderArea(0, 0, size, size);
            builder.SetRenderTargetBinding(0, color, RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(depth, RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Discard,
                RenderBackendRenderPassLoadOperation::None, RenderBackendRenderPassStoreOperation::None, RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [view, vertices, size, count, vertexShader, pixelShader](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) mutable {
                const int32 index = registry.GetBufferSRVBindlessResourceDescriptorIndex(vertices);
                if (index < 0) { commands.Invalidate("Mesh thumbnail vertices have no SRV"); return; }
                view.vertexIndex = static_cast<uint32>(index);
                const RenderBackendViewport viewport(static_cast<float>(size), static_cast<float>(size));
                const RenderBackendScissor scissor(size, size);
                commands.SetViewports(&viewport, 1);
                commands.SetScissors(&scissor, 1);
                RenderBackendGraphicsPipelineStateDescription pipeline{};
                pipeline.depthStencilState.depthTestEnable = true;
                pipeline.depthStencilState.depthWriteEnable = true;
                pipeline.depthStencilState.depthCompareFunction = SceneDepth::Test;
                RenderBackendPushConstantValues constants{};
                std::memcpy(constants.data, &view, sizeof(view));
                commands.Draw(vertexShader, pixelShader, pipeline, constants, count, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
            };
        });
        graph.ExportTextureDeferred(color, &output);
        return graph.IsValid();
    }
}
