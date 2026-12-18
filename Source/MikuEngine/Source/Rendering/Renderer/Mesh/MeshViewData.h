#pragma once
#include "Rendering/Renderer/Mesh/MeshBatch.h"
#include "Rendering/Renderer/Passes/ParticlePass.h"
#include "MeshDrawCommand.h"
#include "Rendering/RenderGraph/RenderGraphParameters.h"
#include <map>

namespace MIKU
{
    class RenderGraph;
    class SceneView;
    class ShaderLibrary;
    struct SceneTextures;
    struct SceneShadowData;
    struct PrimitiveSceneProxy;

    // One shadow atlas can use both a material entry and a built-in entry for a
    // surface. Keep their parameter ranges independent when filtering resources.
    struct MeshPassBindings
    {
        RenderGraphParameters block;
        std::map<std::pair<uint64, bool>, uint32> offsets;

        bool Bind(RenderGraph& graph, const SurfaceBinding& surface, MeshDrawCommand* draw, uint32 instances);
    };

    // Per-view lifetime. All shadow faces and the camera reference the same instance, mesh input
    // and draw buffers. A run is keyed by its original first instance, even after culling.
    struct MeshViewData
    {
        const SceneView& view;
        const ShaderLibrary& shaders;
        const SceneTextures& textures;
        const SceneShadowData& shadows;
        bool depthPrepass;

        struct Instance
        {
            glm::mat4 world;
            bool mirrored;
            uint32 particleRange = UINT32_MAX;
        };
        struct Section
        {
            const PrimitiveSceneProxy* primitive;
            const MeshBatch* batch;
            uint32 instanceBase, boundsBase;
            uint32 inputOffset = UINT32_MAX;
        };
        struct Bounds
        {
            glm::vec3 center, extent;
            uint32 record = UINT32_MAX;
            uint32 argumentIndex = UINT32_MAX;
        };
        std::vector<Instance> instances;
        std::vector<Section> sections;
        std::vector<Bounds> bounds;
        std::vector<uint32> transformIndices, meshInputBindings, transformBindings;
        RenderGraphParameters transforms, records, meshInputs;
        ParticlePass particles;
        MeshPassBindings shadowBindings;
        RenderGraphBufferHandle shadowPass;

        bool Gather();
        bool GetRecord(RenderGraph& graph, Section& section, uint32 first, uint32 end, uint32& index);
        bool Upload(RenderGraph& graph, ShaderLibrary& library, RenderGraphBufferHandle uniforms,
                    RenderGraphBufferHandle& data, RenderGraphBufferHandle& indirect, RenderGraphBufferHandle& sourceInputs);
    };
}
