#pragma once
#include "Rendering/RenderGraph/RenderGraphParameters.h"
#include "Shared/ParticleData.h"

namespace MIKU
{
    class RenderGraph;
    class ShaderLibrary;
    struct PrimitiveSceneProxy;
    struct MeshBatch;

    // Per view. A run shares simulation, visibility and transforms across every section of a mesh.
    class ParticlePass
    {
    public:
        bool AddDraw(const PrimitiveSceneProxy& primitive, const MeshBatch& batch, uint32 first, uint32 end,
                     uint32& rangeIndex, SceneShader::DrawData& data, uint32& argumentIndex, uint32 recordOffset);
        bool Build(RenderGraph& graph, ShaderLibrary& shaders, RenderGraphBufferHandle view, RenderGraphBufferHandle inputs,
                   RenderGraphParameters& records, RenderGraphBufferHandle& arguments);

    private:
        struct Run
        {
            SceneShader::ParticleRange range{};
            std::vector<SceneShader::ParticleDraw> draws;
        };
        std::vector<Run> runs;
        RenderGraphParameters sources;
        std::vector<uint32> recordOffsets, inputOffsets;
        uint32 particleCount = 0, tileCount = 0, outputBytes = 0;
    };
}
