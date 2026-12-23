#include "mikupch.h"
#include "MeshViewData.h"
#include "Rendering/Renderer/Resources/ShaderArguments.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Shared/SceneDrawData.h"

namespace MIKU
{
    static const CompiledShader* FindEntry(const ShaderResource& shader, RenderBackendShaderHandle handle)
    {
        for (const auto* entry : {shader.primary.get(), shader.gBuffer.get(), shader.depthNormals.get(), shader.shadowDepth.get(), shader.customDepth.get()})
        { if (entry && entry->GetHandle() == handle) { return entry; } }
        return nullptr;
    }

    bool MeshPassBindings::Bind(RenderGraph& graph, const SurfaceBinding& surface, MeshDrawCommand* draw, uint32 instances)
    {
        const auto& parameters = surface.parameters;
        if (!draw) { return true; }
        draw->instanceCount = instances;
        if (!parameters.shader) { return true; }
        const auto* entry = FindEntry(*parameters.shader, draw->pixelShader);
        const auto& layout = parameters.shader->layout;
        if (parameters.shader->vertex) { draw->vertexOverride = parameters.shader->vertex->GetHandle(); }
        if (parameters.words.empty()) { return true; }
        // Built-in passes consume the matching texture directly in the material
        // buffer. Vertex modifiers always address the original layout from its start.
        const auto* texture = entry ? nullptr : layout.Find(DefaultSurfaceTextureName);
        if (texture && (!texture->usedByEntry || texture->defaultValue.type != ShaderParameterType::Texture2D)) { texture = nullptr; }
        if (!entry && !texture && !layout.vertexModifier) { return true; }
        const auto [offset, added] = offsets.try_emplace(std::make_pair(surface.id, entry != nullptr), 0u);
        if (added)
        {
            ShaderParameterUsage builtIn;
            const auto* usage = entry ? &entry->GetUsage() : nullptr;
            if (!entry && !layout.vertexModifier)
            {
                builtIn.mask.assign(parameters.words.size(), '0');
                builtIn.Mark(*texture);
                usage = &builtIn;
            }
            if (!AppendShaderParameters(graph, parameters, block, offset->second, usage)) { return false; }
        }
        draw->vertexParameterOffset = offset->second;
        if (entry) { draw->parameterOffset = offset->second; }
        else if (texture) { draw->parameterOffset = offset->second + texture->byteOffset; }
        return true;
    }

    bool MeshViewData::Gather()
    {
        const auto viewToWorld = glm::transpose(view.GetWorldToViewRotation());
        for (const auto* primitive : view.GetScene()->GetPrimitives())
        {
            if (!primitive->visible || primitive->meshBatches.empty()) { continue; }
            const auto count = primitive->InstanceCount();
            if (count > UINT32_MAX / sizeof(SceneShader::DrawTransform) - instances.size())
            { return Log::Error("Mesh instances exceed the transform buffer capacity"); }
            const auto base = static_cast<uint32>(instances.size());
            for (size_t i = 0; i < count; ++i)
            {
                const auto world = primitive->InstanceForView(i, viewToWorld);
                instances.push_back({world, glm::determinant(world) < 0.f});
            }
            for (const auto& batch : primitive->meshBatches)
            {
                if (!batch.geometry || !batch.surface || !batch.Vertices())
                { return Log::Error("Mesh batch resources are missing"); }
                if (count > UINT32_MAX - bounds.size()) { return Log::Error("Too many mesh bounds"); }
                sections.push_back({primitive, &batch, base, static_cast<uint32>(bounds.size())});
                for (size_t i = 0; i < count; ++i)
                {
                    const auto& world = instances[base + i].world;
                    const auto& e = batch.localExtent;
                    const glm::vec3 extent = glm::abs(glm::vec3(world[0])) * e.x +
                        glm::abs(glm::vec3(world[1])) * e.y + glm::abs(glm::vec3(world[2])) * e.z;
                    bounds.push_back({glm::vec3(world * glm::vec4(batch.localCenter, 1.f)), extent});
                }
            }
        }
        transformIndices.resize(instances.size(), UINT32_MAX);
        return true;
    }

    bool MeshViewData::GetRecord(RenderGraph& graph, Section& section, uint32 first, uint32 end, uint32& index)
    {
        using Data = SceneShader::DrawData;
        auto& record = bounds[section.boundsBase + first].record;
        if (record != UINT32_MAX) { index = record; return true; }
        const auto& primitive = *section.primitive;
        const auto& batch = *section.batch;
        auto& base = transformIndices[section.instanceBase];
        if (!primitive.gpuEmitter && base == UINT32_MAX)
        {
            base = static_cast<uint32>(transforms.words.size() * sizeof(uint32) / sizeof(SceneShader::DrawTransform));
            const glm::mat4 rotation(view.GetWorldToViewRotation());
            for (size_t i = 0; i < primitive.InstanceCount(); ++i)
            {
                const auto& world = instances[section.instanceBase + i].world;
                const auto normal = glm::determinant(world) != 0.f ? glm::transpose(glm::inverse(world)) : glm::mat4(1.f);
                transforms.Append(SceneShader::DrawTransform{view.GetWorldToClipMatrix() * world, normal, world, rotation * normal});
            }
        }
        if (section.inputOffset == UINT32_MAX &&
            !AppendShaderParameters(graph, batch.meshInputs, meshInputs, section.inputOffset)) { return false; }
        Data data{};
        data.transformIndex = base;
        data.firstInstance = first;
        data.meshInputOffset = section.inputOffset;
        data.baseColorFactor = batch.surface->baseColorFactor * primitive.meshTint;
        data.alphaThreshold = batch.surface->renderState.alphaMode == SurfaceBlendMode::Mask ? batch.surface->renderState.alphaCutoff : 0.f;
        data.firstVertex = batch.firstVertex;
        data.blendAlpha = batch.surface->renderState.alphaMode == SurfaceBlendMode::Blend;
        data.viewMode = static_cast<uint32>(view.GetViewMode());
        data.isSky = primitive.isSky;
        const auto& state = batch.surface->renderState;
        data.skipShadowMaps = !state.receivesShadowMaps;
        data.directionalShadowMask = state.receivesShadowMaps ? state.directionalShadowMask : 0u;
        if (records.words.size() > (UINT32_MAX - sizeof(Data)) / sizeof(uint32))
        { return Log::Error("Draw records exceed buffer capacity"); }
        const uint32 start = static_cast<uint32>(records.words.size() * sizeof(uint32));
        if (primitive.gpuEmitter)
        {
            auto& run = instances[section.instanceBase + first].particleRange;
            auto& argument = bounds[section.boundsBase + first].argumentIndex;
            if (!particles.AddDraw(primitive, batch, first, end, run, data, argument, start)) { return false; }
        }
        else
        {
            transformBindings.push_back(start + offsetof(Data, transformsBufferIndex));
            if (!batch.meshInputs.words.empty()) { meshInputBindings.push_back(start + offsetof(Data, meshInputBufferIndex)); }
        }
        records.Append(data);
        records.Bind(start + offsetof(Data, vertexBufferIndex), graph.ImportExternalBuffer(batch.Vertices(), "SceneVertices"));
        index = record = start / sizeof(Data);
        return true;
    }

    bool MeshViewData::Upload(RenderGraph& graph, ShaderLibrary& library, RenderGraphBufferHandle uniforms,
                              RenderGraphBufferHandle& data, RenderGraphBufferHandle& indirect, RenderGraphBufferHandle& sourceInputs)
    {
        if (records.words.empty()) { return true; }
        RenderGraphBufferHandle inputs;
        if (!meshInputs.words.empty())
        {
            inputs = graph.CreateParameterBuffer(std::move(meshInputs), "MeshInputs");
            for (const auto offset : meshInputBindings) { records.Bind(offset, inputs); }
        }
        if (!transforms.words.empty())
        {
            const auto matrices = graph.CreateParameterBuffer(std::move(transforms), "DrawTransforms", sizeof(SceneShader::DrawTransform));
            for (const auto offset : transformBindings) { records.Bind(offset, matrices); }
        }
        if (!particles.Build(graph, library, uniforms, inputs, records, indirect)) { return false; }
        // The GPU copies attribute descriptors into its output. Retain their original dependencies for raster passes.
        if (indirect) { sourceInputs = inputs; }
        data = graph.CreateParameterBuffer(std::move(records), "DrawData", sizeof(SceneShader::DrawData));
        return graph.IsValid();
    }
}
