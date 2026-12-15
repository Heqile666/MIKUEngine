#pragma once
#include "ShaderBindings.h"
#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include "Rendering/RenderBackend/RenderBackendTypes.h"

namespace MIKU
{
    class RenderGraph;
    struct ShaderParameterUsage;
    struct RenderGraphParameters;
    class RenderGraphBuilder;
    class RenderGraphResourceRegistry;

    bool AppendShaderParameters(RenderGraph& graph, const ShaderBindings& bindings,
        RenderGraphParameters& block, uint32& byteOffset, const ShaderParameterUsage* usage = nullptr);

    struct ShaderArguments
    {
        RenderGraphBufferHandle view, pass, draw, parameters;
        void Declare(RenderGraphBuilder& builder) const;
        RenderBackendPushConstantValues Resolve(const RenderGraphResourceRegistry& registry,
            uint32 drawIndex = 0, uint32 parameterOffset = 0) const;
    };

    struct ScenePassInputs
    {
        RenderGraphTextureHandle color, bloom, depth, normals, shadingMask, shadowDepth, lighting, colorGrading;
        RenderGraphBufferHandle lights, lightParameters, occlusionCapsules;
        uint32 lightCount = 0, occlusionCapsuleCount = 0;
        bool readOnlyDepthAttachment = false;

        RenderGraphBufferHandle Build(RenderGraph& graph) const;
    };
}
