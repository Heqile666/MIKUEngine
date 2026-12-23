#pragma once
#include "ShaderBindings.h"
#include "Rendering/Shader/GBufferFormats.h"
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
        bool selectionDepthPass = false;
        void Declare(RenderGraphBuilder& builder) const;
        RenderBackendPushConstantValues Resolve(const RenderGraphResourceRegistry& registry,
            uint32 drawIndex = 0, uint32 parameterOffset = 0, uint32 vertexParameterOffset = 0) const;
    };

    struct ScenePassInputs
    {
        RenderGraphTextureHandle color, bloom, depth, normals, shadingMask, shadowDepth, lighting, colorGrading;
        RenderGraphTextureHandle reflections, surfaceContact, customDepth;
        RenderGraphTextureHandle localExposureGrid, logLuminance;
        RenderGraphTextureHandle surfaceMask, layerDepth, lightWrap;
        std::array<RenderGraphTextureHandle, GBufferFormats.size()> gBuffer{};
        RenderGraphBufferHandle lights, lightParameters, occlusionCapsules, shadowRegions;
        RenderGraphBufferHandle velocityDraws, previousTransforms, previousPositions;
        uint32 lightCount = 0, occlusionCapsuleCount = 0;
        uint32 cartoonPass = 0;
        bool readOnlyDepthAttachment = false;

        RenderGraphBufferHandle Build(RenderGraph& graph) const;
    };
}
