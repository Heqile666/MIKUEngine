#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Mesh/MeshViewData.h"
#include "Rendering/Renderer/View/SceneViewState.h"
#include "Rendering/Shader/ShaderLibrary.h"

namespace MIKU
{
    // Static geometry needs only its previous transform. A skinned stream is
    // updated in place, so retain its XYZ separately for each rendered view.
    static bool SavePositions(RenderGraph& graph, ShaderLibrary& shaders, RenderGraphParameters sections,
                              uint32 count, RenderGraphPersistentBuffer*& history)
    {
        const auto save = shaders.GetOrLoadShader(ShaderID::SavePositionsCS);
        if (!save) { return false; }
        const auto output = graph.CreateBuffer(RenderBackendBufferDescription::CreateStructured(sizeof(glm::vec3), count),
                                               "CurrentMeshPositions");
        RenderGraphParameters block;
        block.Append(0u);
        block.Bind(0, output, RenderGraphParameters::Access::UAV);
        std::vector<uint32> groups;
        for (size_t i = 3; i < sections.words.size(); i += 4) { groups.push_back((sections.words[i] + 63) / 64); }
        ShaderArguments args;
        args.pass = graph.CreateParameterBuffer(std::move(block), "PositionOutput", sizeof(uint32));
        args.draw = graph.CreateParameterBuffer(std::move(sections), "DeformedSections", sizeof(glm::uvec4));
        graph.AddPass("Velocity::StorePreviousPositions", RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
            args.Declare(builder);
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                for (uint32 i = 0; i < groups.size(); ++i)
                { commands.Dispatch(save, args.Resolve(registry, i), groups[i], 1, 1); }
            };
        });
        graph.ExportBufferDeferred(output, &history);
        return graph.IsValid();
    }

    bool SceneRenderer::BuildVelocity(RenderGraph& graph, const MeshViewData& shared, MeshDrawList& meshes)
    {
        auto& history = view.GetViewState()->GetMeshMotion();
        auto transforms = std::move(history.transforms);
        auto previous = std::move(history.sections);
        history.transforms.clear();
        history.sections.clear();

        // Index the same instance runs as the depth pass, including mirrored
        // batches. Culling can change draw indices between successive frames.
        std::map<uint32, const MeshViewData::Section*> runs;
        for (const auto& section : shared.sections)
        {
            const auto& primitive = *section.primitive;
            if (primitive.gpuEmitter || primitive.isSky) { continue; }
            for (size_t i = 0; i < primitive.InstanceCount(); ++i)
            {
                const auto index = shared.bounds[section.boundsBase + i].record;
                if (index != UINT32_MAX) { runs.emplace(index, &section); }
            }
        }
        RenderGraphParameters ranges, matrices, sections;
        std::map<uint64, uint32> moving;
        uint32 count = 0;
        for (const auto& draw : meshes.depth)
        {
            const auto run = runs.find(draw.drawIndex);
            if (run == runs.end() || !draw.pipeline.depthStencilState.depthWriteEnable) { continue; }
            const auto& section = *run->second;
            const auto& batch = *section.batch;
            const auto& primitive = *section.primitive;
            const auto id = primitive.registration;
            auto& current = history.transforms[id];
            const auto last = transforms.find(id);
            if (current.empty())
            {
                current.reserve(primitive.InstanceCount());
                for (size_t i = 0; i < primitive.InstanceCount(); ++i)
                { current.push_back(shared.instances[section.instanceBase + i].world); }
                if (last != transforms.end() && last->second.size() == current.size() && last->second != current)
                {
                    moving[id] = static_cast<uint32>(matrices.words.size() / 16);
                    for (const auto& world : last->second) { matrices.Append(world); }
                }
            }
            const auto key = std::make_pair(id, batch.sectionIndex);
            const MeshMotionHistory::Section range{count, primitive.poseRevision};
            if (batch.deformation && history.sections.emplace(key, range).second)
            {
                if (batch.vertexCount > UINT32_MAX / sizeof(glm::vec3) - count)
                { return Log::Error("Deformed vertex positions exceed the history buffer capacity"); }
                const auto source = graph.ImportExternalBuffer(batch.Vertices(), "SceneVertices");
                // Split very large sections at the one-dimensional dispatch limit.
                for (uint32 start = 0; start < batch.vertexCount;)
                {
                    const uint32 size = std::min(batch.vertexCount - start, 65535u * 64u);
                    const auto offset = sections.Append(glm::uvec4(0, batch.firstVertex + start, count, size));
                    sections.Bind(offset, source);
                    count += size;
                    start += size;
                }
            }
            if (last == transforms.end() || last->second.size() != current.size()) { continue; }
            const auto old = previous.find(key);
            const bool hasPositions = old != previous.end() && history.positions;
            if (batch.deformation && !hasPositions) { continue; }
            const bool deformed = hasPositions && (!batch.deformation || old->second.pose != primitive.poseRevision);
            if (!deformed && !moving.count(id)) { continue; }
            auto [base, added] = moving.try_emplace(id, static_cast<uint32>(matrices.words.size() / 16));
            if (added) { for (const auto& world : last->second) { matrices.Append(world); } }
            const size_t slot = size_t(draw.drawIndex) * 2;
            if (ranges.words.size() < slot + 2) { ranges.words.resize(slot + 2); }
            ranges.words[slot] = base->second;
            ranges.words[slot + 1] = deformed ? old->second.offset : UINT32_MAX;
            meshes.velocity.push_back(draw);
        }

        if (!meshes.velocity.empty())
        {
            const auto pixel = shaders.GetOrLoadShader(ShaderID::MeshVelocityPS);
            if (!pixel) { return false; }
            for (auto& draw : meshes.velocity)
            {
                draw.pixelShader = pixel;
                draw.pipeline.colorBlendState = {};
                auto& depth = draw.pipeline.depthStencilState;
                depth = {};
                depth.depthTestEnable = true;
                depth.depthWriteEnable = false;
                depth.depthCompareFunction = RenderBackendCompareOp::Equal;
            }
            auto& args = meshes.velocityArguments;
            args = meshes.depthArguments;
            ScenePassInputs inputs;
            inputs.lights = meshes.lights;
            inputs.lightCount = meshes.lightCount;
            inputs.lightParameters = meshes.lightParameters;
            inputs.shadowRegions = meshes.GetShadowRegions();
            inputs.velocityDraws = graph.CreateParameterBuffer(std::move(ranges), "VelocityDraws", sizeof(glm::uvec2));
            inputs.previousTransforms = graph.CreateParameterBuffer(std::move(matrices), "PreviousTransforms", sizeof(glm::mat4));
            if (history.positions) { inputs.previousPositions = graph.ImportExternalBuffer(history.positions, "PreviousPositions"); }
            args.pass = inputs.Build(graph);
        }
        // A paused animation can reuse the immutable snapshot until a pose
        // changes or a different set of visible sections needs packing.
        if (history.positions && history.sections == previous) { return graph.IsValid(); }
        return !count || SavePositions(graph, shaders, std::move(sections), count, history.positions);
    }

    void SceneRenderer::RenderVelocity(RenderGraph& graph)
    {
        if (meshDraws->velocity.empty()) { return; }
        textures.velocity = RenderMeshPassToTexture(graph, "Velocity", "MeshVelocity", meshDraws->velocity,
            meshDraws->velocityArguments, RenderBackendTextureFormat::R16G16B16A16Unorm);
    }
}
