#include "mikupch.h"
#include "ParticlePass.h"
#include "Rendering/Renderer/Scene/PrimitiveSceneProxy.h"
#include "Rendering/Renderer/Resources/ShaderArguments.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include <cmath>

namespace MIKU
{
    bool ParticlePass::AddDraw(const PrimitiveSceneProxy& primitive, const MeshBatch& batch, uint32 first, uint32 end,
                               uint32& rangeIndex, SceneShader::DrawData& data, uint32& argumentIndex, uint32 recordOffset)
    {
        const auto& emitter = *primitive.gpuEmitter;
        const auto& motion = emitter.motion;
        if (rangeIndex == UINT32_MAX)
        {
            const uint64 count = uint64(end - first) * motion.particlesPerSource;
            if (!count || count + particleCount > UINT32_MAX / sizeof(SceneShader::DrawTransform) ||
                runs.size() >= UINT32_MAX / sizeof(SceneShader::ParticleRange))
            { return Log::Error("Particle transform buffer overflow"); }
            rangeIndex = static_cast<uint32>(runs.size());
            auto& range = runs.emplace_back().range;
            range.parent = primitive.localToWorld;
            range.spawnExtent = motion.spawnExtent;
            range.velocity = motion.velocity;
            range.velocitySpread = motion.velocitySpread;
            range.acceleration = motion.acceleration;
            range.lifetime = motion.lifetime;
            range.spin = glm::radians(motion.spinDegreesPerSecond);
            range.startScale = motion.startScale;
            range.endScale = motion.endScale;
            range.fadeIn = motion.fadeIn;
            range.fadeOut = motion.fadeOut;
            range.seed = motion.seed;
            // Only the fractional part crosses to the GPU as a float. Long-running scenes keep sub-frame precision.
            const double generation = std::floor(emitter.cycles);
            range.generation = static_cast<uint32>(std::fmod(generation, 4294967296.0));
            range.phase = static_cast<float>(emitter.cycles - generation);
            range.copies = motion.particlesPerSource;
            range.flags = (primitive.cameraFacing ? SceneShader::ParticleFaceCamera : 0u) |
                          (primitive.isSky ? SceneShader::ParticleSky : 0u);
            range.sourceBase = static_cast<uint32>(sources.words.size() * sizeof(uint32) / sizeof(glm::mat4));
            range.firstSource = first;
            for (uint32 i = first; i < end; ++i)
            { sources.Append(primitive.instances.empty() ? glm::mat4(1.f) : primitive.instances[i]); }
            range.particleBase = particleCount;
            range.particleCount = static_cast<uint32>(count);
            range.tileBase = tileCount;
            range.tileCount = (range.particleCount + SceneShader::ParticleTileSize - 1) / SceneShader::ParticleTileSize;
            particleCount += range.particleCount;
            tileCount += range.tileCount;
        }
        auto& run = runs[rangeIndex];
        run.range.bounds = glm::max(run.range.bounds, glm::abs(batch.localCenter) + batch.localExtent);
        if (recordOffsets.size() >= UINT32_MAX / sizeof(SceneShader::ParticleDraw))
        { return Log::Error("Particle draw buffer overflow"); }
        argumentIndex = static_cast<uint32>(recordOffsets.size());
        recordOffsets.push_back(recordOffset);
        data.firstInstance = 0;
        data.transformIndex = run.range.particleBase;
        auto& draw = run.draws.emplace_back();
        draw.argumentIndex = argumentIndex;
        draw.vertexCount = batch.vertexCount;
        draw.sourceOffset = data.meshInputOffset;
        draw.outputOffset = outputBytes;
        draw.stateOffset = UINT32_MAX;
        if (!batch.meshInputs.words.empty())
        {
            const auto& layout = batch.surface->parameters.shader->layout.inputs;
            draw.headerBytes = layout.headerBytes;
            draw.stride = layout.instanceStride;
            const auto* state = layout.Find(ParticleMotion::StateInput);
            if (state && state->kind == MeshInputKind::InstanceData && state->field.defaultValue.type == ShaderParameterType::Float4)
            { draw.stateOffset = state->field.byteOffset; }
            const uint64 bytes = uint64(draw.stride) * run.range.particleCount + draw.headerBytes;
            if (bytes > UINT32_MAX - outputBytes) { return Log::Error("Particle mesh inputs exceed buffer capacity"); }
            data.meshInputOffset = outputBytes;
            outputBytes += static_cast<uint32>(bytes);
            inputOffsets.push_back(recordOffset);
        }
        return true;
    }

    static void DispatchRanges(RenderGraph& graph, const char* name, RenderBackendShaderHandle shader,
                               ShaderArguments args, const std::vector<uint32>& groups)
    {
        graph.AddPass(name, RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
            args.Declare(builder);
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                for (uint32 index = 0; index < groups.size(); ++index)
                { commands.Dispatch(shader, args.Resolve(registry, index), groups[index], 1, 1); }
            };
        });
    }

    bool ParticlePass::Build(RenderGraph& graph, ShaderLibrary& shaders, RenderGraphBufferHandle view,
                             RenderGraphBufferHandle inputs, RenderGraphParameters& records, RenderGraphBufferHandle& arguments)
    {
        if (runs.empty()) { return true; }
        using Buffer = RenderBackendBufferDescription;
        using Pass = SceneShader::ParticlePassData;
        using Record = SceneShader::DrawData;
        constexpr auto write = RenderGraphParameters::Access::UAV;
        const auto simulate = shaders.GetOrLoadShader(ShaderID::ParticleSimulateCS);
        const auto pack = shaders.GetOrLoadShader(ShaderID::ParticleBuildDrawsCS);
        if (!simulate || !pack) { return Log::Error("Missing particle compute shaders"); }

        RenderGraphParameters ranges, draws;
        std::vector<uint32> groups;
        uint32 drawBase = 0;
        for (auto& run : runs)
        {
            run.range.drawBase = drawBase;
            run.range.drawCount = static_cast<uint32>(run.draws.size());
            drawBase += run.range.drawCount;
            ranges.Append(run.range);
            for (const auto& draw : run.draws) { draws.Append(draw); }
            groups.push_back(run.range.tileCount);
        }
        const auto rangeBuffer = graph.CreateParameterBuffer(std::move(ranges), "ParticleRanges", sizeof(SceneShader::ParticleRange));
        const auto sourceBuffer = graph.CreateParameterBuffer(std::move(sources), "ParticleSources", sizeof(glm::mat4));
        const auto drawBuffer = graph.CreateParameterBuffer(std::move(draws), "ParticleDraws", sizeof(SceneShader::ParticleDraw));
        const auto samples = graph.CreateBuffer(Buffer::CreateStructured(sizeof(SceneShader::ParticleResult), particleCount), "ParticleSamples");
        const auto masks = graph.CreateBuffer(Buffer::CreateStructured(sizeof(glm::uvec4), tileCount), "ParticleVisibility");
        RenderGraphParameters simulation;
        simulation.Append(Pass{});
        simulation.Bind(offsetof(Pass, sources), sourceBuffer);
        simulation.Bind(offsetof(Pass, particles), samples, write);
        simulation.Bind(offsetof(Pass, masks), masks, write);
        const auto simPass = graph.CreateParameterBuffer(std::move(simulation), "ParticleSimulateParameters", sizeof(Pass));
        DispatchRanges(graph, "Particles::Simulate", simulate, {view, simPass, rangeBuffer, {}}, groups);

        const auto transforms = graph.CreateBuffer(Buffer::CreateStructured(sizeof(SceneShader::DrawTransform), particleCount), "ParticleTransforms");
        static_assert(sizeof(RenderBackendDrawIndirectArguments) == 16);
        arguments = graph.CreateBuffer(Buffer::CreateIndirectArguments(sizeof(RenderBackendDrawIndirectArguments) * recordOffsets.size()),
                                       "ParticleIndirectArguments");
        RenderGraphParameters packing;
        packing.Append(Pass{});
        packing.Bind(offsetof(Pass, particles), samples);
        packing.Bind(offsetof(Pass, masks), masks);
        packing.Bind(offsetof(Pass, draws), drawBuffer);
        packing.Bind(offsetof(Pass, transforms), transforms, write);
        packing.Bind(offsetof(Pass, arguments), arguments, write);
        if (outputBytes)
        {
            const auto output = graph.CreateBuffer(Buffer::CreateByteAddress(outputBytes), "ParticleMeshInputs");
            packing.Bind(offsetof(Pass, sourceInputs), inputs);
            packing.Bind(offsetof(Pass, outputInputs), output, write);
            for (uint32 offset : inputOffsets) { records.Bind(offset + offsetof(Record, meshInputBufferIndex), output); }
        }
        for (uint32 offset : recordOffsets) { records.Bind(offset + offsetof(Record, transformsBufferIndex), transforms); }
        const auto drawPass = graph.CreateParameterBuffer(std::move(packing), "ParticleDrawParameters", sizeof(Pass));
        DispatchRanges(graph, "Particles::BuildDrawCommands", pack, {view, drawPass, rangeBuffer, {}}, groups);
        return graph.IsValid();
    }
}
