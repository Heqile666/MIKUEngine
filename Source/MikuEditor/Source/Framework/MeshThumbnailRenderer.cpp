#include "MeshThumbnailRenderer.h"
#include "Editor/MeshThumbnailGeometry.h"
#include "Rendering/RenderBackend/RenderBackendCommandList.h"
#include "Rendering/Renderer/SceneView.h"
#include "Rendering/Renderer/ShaderCollection.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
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

    MeshThumbnailRenderer::MeshThumbnailRenderer(RenderBackend& backend, ShaderCollection& shaders)
        : backend(backend), shaders(shaders) {}

    MeshThumbnailRenderer::~MeshThumbnailRenderer()
    {
        if (!pending.empty() && backend.FlushRenderDevices())
        {
            for (const Submission& submission : pending) { Destroy(submission); }
        }
    }

    void MeshThumbnailRenderer::Destroy(const Submission& submission)
    {
        if (submission.vertices) { backend.DestroyBuffer(submission.vertices); }
        if (submission.depth) { backend.DestroyTexture(submission.depth); }
        if (submission.color) { backend.DestroyTexture(submission.color); }
    }

    void MeshThumbnailRenderer::CollectCompleted()
    {
        for (std::vector<Submission>::iterator it = pending.begin(); it != pending.end();)
        {
            if (!it->completion || !backend.IsFrameComplete(it->completion)) { ++it; continue; }
            Destroy(*it);
            it = pending.erase(it);
        }
    }

    RenderBackendTextureHandle MeshThumbnailRenderer::Render(const MeshThumbnailGeometry& geometry, uint32 size)
    {
        CollectCompleted();
        if (!size || geometry.vertices.empty() || geometry.vertices.size() % 3 ||
            geometry.vertices.size() > (std::numeric_limits<uint32>::max)() / sizeof(SceneVertex)) { return {}; }
        PreviewConstants view{};
        if (!FrameMesh(geometry, view)) { return {}; }
        const RenderBackendShaderHandle vertexShader = shaders.GetOrLoadShader(ShaderID::MeshThumbnailVS);
        const RenderBackendShaderHandle pixelShader = shaders.GetOrLoadShader(ShaderID::MeshThumbnailPS);
        if (!vertexShader || !pixelShader) { return {}; }

        Submission submission;
        const uint32 count = static_cast<uint32>(geometry.vertices.size());
        const RenderBackendBufferDescription vertexDesc(sizeof(SceneVertex), count, RenderBackendBufferCreateFlags::Upload |
            RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
        submission.vertices = backend.CreateBuffer(&vertexDesc, geometry.vertices.data(), "Mesh thumbnail vertices");
        if (!submission.vertices) { return {}; }
        const int32 vertexIndex = backend.GetBufferSRVBindlessResourceDescriptorIndex(submission.vertices);
        if (vertexIndex < 0) { Destroy(submission); return {}; }
        view.vertexIndex = static_cast<uint32>(vertexIndex);

        RenderBackendTextureDesc color = RenderBackendTextureDesc::CreateTexture2D(size, size, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
        color.flags = RenderBackendTextureCreateFlags::RenderTarget | RenderBackendTextureCreateFlags::ShaderResource;
        color.initialState = RenderBackendResourceState::RenderTarget;
        color.clearValue = RenderBackendTextureClearValue::CreateColorValueFloat4(.105f, .122f, .147f, 1.f);
        submission.color = backend.CreateTexture(&color, nullptr, "Mesh thumbnail");
        RenderBackendTextureDesc depth = RenderBackendTextureDesc::CreateTexture2D(size, size, 1, RenderBackendTextureFormat::D32Float);
        depth.flags = RenderBackendTextureCreateFlags::DepthStencil;
        depth.initialState = RenderBackendResourceState::DepthStencil;
        depth.clearValue = RenderBackendTextureClearValue::CreateDepthValue(SceneView::FarDepth);
        submission.depth = backend.CreateTexture(&depth, nullptr, "Mesh thumbnail depth");
        if (!submission.color || !submission.depth || backend.GetTextureSRVBindlessResourceDescriptorIndex(submission.color) < 0)
        { Destroy(submission); return {}; }

        LinearArena arena("Mesh thumbnail commands", 16 * 1024);
        RenderBackendCommandList commands(&arena);
        RenderBackendRenderPassInfo pass{};
        pass.renderArea = {0, 0, size, size};
        pass.renderTargets[0] = {submission.color, 0, RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store};
        pass.depthStencil = {submission.depth, 0, RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Discard,
            RenderBackendRenderPassLoadOperation::None, RenderBackendRenderPassStoreOperation::None, RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess};
        const RenderBackendViewport viewport(static_cast<float>(size), static_cast<float>(size));
        const RenderBackendScissor scissor(size, size);
        commands.BeginRenderPass(pass);
        commands.SetViewports(&viewport, 1);
        commands.SetScissors(&scissor, 1);
        RenderBackendGraphicsPipelineStateDescription pipeline{};
        pipeline.depthStencilState.depthTestEnable = true;
        pipeline.depthStencilState.depthWriteEnable = true;
        pipeline.depthStencilState.depthCompareFunction = SceneView::DepthTest;
        RenderBackendPushConstantValues constants{};
        std::memcpy(constants.data, &view, sizeof(view));
        commands.Draw(vertexShader, pixelShader, pipeline, constants, count, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
        commands.EndRenderPass();
        const RenderBackendBarrier readable(submission.color, RenderBackendTextureSubresourceRange::All,
            RenderBackendResourceState::RenderTarget, RenderBackendResourceState::ShaderResource);
        commands.Barriers(&readable, 1);
        if (!commands.IsValid()) { Destroy(submission); return {}; }

        RenderBackendCommandList* list = &commands;
        const bool submitted = backend.SubmitCommandLists(&list, 1, {});
        submission.completion = backend.SignalFrameCompletion();
        if (!submitted || !submission.completion)
        {
            // A queue signal can fail after ExecuteCommandLists. Keep all resources alive until a later fence or drain.
            if (!submission.completion && backend.FlushRenderDevices()) { Destroy(submission); }
            else { pending.push_back(submission); }
            return {};
        }
        const RenderBackendTextureHandle result = submission.color;
        submission.color = {};
        pending.push_back(submission);
        return result;
    }
}
