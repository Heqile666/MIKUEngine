#include "mikupch.h"
#include "ScreenPass.h"
#include "Shared/SceneDrawData.h"
#include "Rendering/Renderer/SceneRenderer.h"

namespace MIKU
{
    static void BindOcclusionCapsules(RenderGraph& graph, const Scene& scene, ScenePassInputs& inputs)
    {
        std::vector<SceneShader::SceneOcclusionCapsule> capsules;
        for (const auto* primitive : scene.GetPrimitives())
        {
            if (!primitive->visible || !primitive->castsShadow || primitive->occlusionCapsules.empty() ||
                primitive->meshBatches.empty()) { continue; }
            for (size_t i = 0; i < primitive->InstanceCount(); ++i)
            {
                const auto world = primitive->InstanceToWorld(i);
                const float scale = (std::max)({glm::length(glm::vec3(world[0])), glm::length(glm::vec3(world[1])),
                                                glm::length(glm::vec3(world[2]))});
                if (!(scale > 0.f)) { continue; }
                for (const auto& shape : primitive->occlusionCapsules)
                {
                    if (!shape.IsValid() || shape.strength == 0.f) { continue; }
                    capsules.push_back({glm::vec3(world * glm::vec4(shape.start, 1.f)), shape.radius * scale,
                                        glm::vec3(world * glm::vec4(shape.end, 1.f)), shape.range, shape.strength});
                }
            }
        }
        if (capsules.empty()) { return; }
        inputs.occlusionCapsuleCount = static_cast<uint32>(capsules.size());
        const auto desc = RenderBackendBufferDescription::Create(sizeof(SceneShader::SceneOcclusionCapsule),
            inputs.occlusionCapsuleCount, RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
        inputs.occlusionCapsules = graph.CreateBuffer(desc, "OcclusionCapsules");
        graph.UploadBufferDeferred(inputs.occlusionCapsules, capsules.data(), desc.size, RenderGraphSourceDataLifetimeHint::OnlyValidNow);
    }

    void SceneRenderer::RenderScreenSpaceLighting(RenderGraph& graph)
    {
        const Scene& scene = *view.GetScene();
        ScenePassInputs inputs{};
        inputs.depth = textures.depth;
        inputs.normals = textures.normals;
        const auto& mask = scene.GetEnvironment().shadingMask;
        if (textures.shadingMask && mask.shader->ambientOcclusion)
        {
            auto occlusion = inputs;
            if (mask.shader->layout.readsSurfaceMask) { occlusion.surfaceMask = textures.surfaceMask; }
            if (!AddScreenPass(graph, "AmbientOcclusion", mask, occlusion, textures.shadingMask, ScreenPassEntry::AmbientOcclusion))
            { valid = false; return; }
        }
        if (!textures.lighting) { return; }
        BindOcclusionCapsules(graph, scene, inputs);
        if (!AddScreenPass(graph, "ScreenSpaceLighting", scene.GetEnvironment().lighting, inputs, textures.lighting))
        { valid = false; }
    }
}
