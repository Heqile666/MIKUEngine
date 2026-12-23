#include "mikupch.h"
#include "ShaderArguments.h"
#include "RenderResources.h"
#include "Rendering/Shader/ShaderLayout.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Shared/SceneDrawData.h"
#include "Shared/ShaderRoot.h"
#include <cstring>

namespace MIKU
{
    bool AppendShaderParameters(RenderGraph& graph, const ShaderBindings& bindings,
        RenderGraphParameters& block, uint32& byteOffset, const ShaderParameterUsage* usage)
    {
        if (usage && usage->mask.size() != bindings.words.size()) { return Log::Error("Shader entry and parameter layout disagree"); }
        const auto words = usage ? usage->WordCount() : bindings.words.size();
        if (block.words.size() + words > UINT32_MAX / sizeof(uint32))
        { return Log::Error("Shader parameters exceed the addressable buffer size"); }
        byteOffset = static_cast<uint32>(block.words.size() * sizeof(uint32));
        block.words.insert(block.words.end(), bindings.words.begin(), bindings.words.begin() + words);
        const auto validOffset = [&](uint32 offset) { return offset % 4 == 0 && offset / 4 < bindings.words.size(); };
        for (const auto& binding : bindings.textures)
        {
            if (!binding.owner || !binding.owner->view || !validOffset(binding.byteOffset)) { return Log::Error("Invalid shader texture parameter"); }
            if (usage && !usage->Uses(binding.byteOffset)) { continue; }
            block.Bind(byteOffset + binding.byteOffset, graph.ImportExternalTexture(binding.owner->view, "ShaderTexture"));
        }
        for (const auto& binding : bindings.buffers)
        {
            if (!binding.owner || !binding.owner->view || !validOffset(binding.byteOffset)) { return Log::Error("Invalid shader buffer parameter"); }
            if (usage && !usage->Uses(binding.byteOffset)) { continue; }
            block.Bind(byteOffset + binding.byteOffset, graph.ImportExternalBuffer(binding.owner->view, "ShaderBuffer"));
        }
        return graph.IsValid();
    }

    void ShaderArguments::Declare(RenderGraphBuilder& builder) const
    {
        for (auto handle : {view, pass, draw, parameters})
        { if (handle) { builder.ReadBuffer(handle, RenderBackendResourceState::ShaderResource); } }
    }

    RenderBackendPushConstantValues ShaderArguments::Resolve(const RenderGraphResourceRegistry& registry,
        uint32 drawIndex, uint32 parameterOffset, uint32 vertexParameterOffset) const
    {
        auto descriptor = [&](RenderGraphBufferHandle handle) -> uint32 {
            return handle ? registry.GetBufferSRVBindlessResourceDescriptorIndex(handle) : UINT32_MAX;
        };
        const SceneShader::ShaderRoot root{descriptor(view), 0, descriptor(pass), 0,
            descriptor(draw), drawIndex, descriptor(parameters), parameterOffset, vertexParameterOffset, selectionDepthPass};
        RenderBackendPushConstantValues result{};
        static_assert(sizeof(root) <= sizeof(result.data));
        std::memcpy(result.data, &root, sizeof(root));
        return result;
    }

    RenderGraphBufferHandle ScenePassInputs::Build(RenderGraph& graph) const
    {
        using Data = SceneShader::ScenePassData;
        using Access = RenderGraphParameters::Access;
        RenderGraphParameters block;
        Data data{};
        std::memset(&data, 0xff, sizeof(data));
        data.lightCount = lightCount;
        data.cartoonPass = cartoonPass;
        data.occlusionCapsuleCount = occlusionCapsuleCount;
        block.Append(data);
        static_assert(std::size(data.gBufferIndices) == GBufferFormats.size());
        for (uint32 i = 0; i < gBuffer.size(); ++i)
        {
            if (gBuffer[i]) { block.Bind(offsetof(Data, gBufferIndices) + i * sizeof(uint32), gBuffer[i]); }
        }
        if (lights) { block.Bind(offsetof(Data, lightsBufferIndex), lights); }
        if (lightParameters) { block.Bind(offsetof(Data, lightParametersIndex), lightParameters); }
        if (occlusionCapsules) { block.Bind(offsetof(Data, occlusionCapsulesIndex), occlusionCapsules); }
        if (shadowRegions) { block.Bind(offsetof(Data, shadowRegionsIndex), shadowRegions); }
        if (customDepth)
        {
            block.Bind(offsetof(Data, customDepthTextureIndex), customDepth);
            block.Bind(offsetof(Data, customStencilTextureIndex), customDepth, Access::StencilSRV);
        }
        if (shadowDepth) { block.Bind(offsetof(Data, shadowTextureIndex), shadowDepth); }
        if (depth) { block.Bind(offsetof(Data, sceneDepthTextureIndex), depth, readOnlyDepthAttachment ? Access::ReadOnlyDepth : Access::SRV); }
        if (normals) { block.Bind(offsetof(Data, sceneNormalTextureIndex), normals); }
        if (shadingMask) { block.Bind(offsetof(Data, sceneShadingMaskTextureIndex), shadingMask); }
        if (color) { block.Bind(offsetof(Data, sceneColorTextureIndex), color); }
        if (bloom) { block.Bind(offsetof(Data, sceneBloomTextureIndex), bloom); }
        if (lighting) { block.Bind(offsetof(Data, sceneLightingTextureIndex), lighting); }
        if (reflections) { block.Bind(offsetof(Data, sceneReflectionTextureIndex), reflections); }
        if (surfaceContact) { block.Bind(offsetof(Data, surfaceContactTextureIndex), surfaceContact); }
        if (colorGrading) { block.Bind(offsetof(Data, colorGradingTextureIndex), colorGrading); }
        if (surfaceMask) { block.Bind(offsetof(Data, surfaceMaskTextureIndex), surfaceMask); }
        if (layerDepth) { block.Bind(offsetof(Data, layerDepthTextureIndex), layerDepth); }
        if (velocityDraws) { block.Bind(offsetof(Data, velocityDrawsIndex), velocityDraws); }
        if (previousTransforms) { block.Bind(offsetof(Data, previousTransformsIndex), previousTransforms); }
        if (previousPositions) { block.Bind(offsetof(Data, previousPositionsIndex), previousPositions); }
        if (lightWrap) { block.Bind(offsetof(Data, lightWrapTextureIndex), lightWrap); }
        if (localExposureGrid) { block.Bind(offsetof(Data, localExposureGridTextureIndex), localExposureGrid); }
        if (logLuminance) { block.Bind(offsetof(Data, logLuminanceTextureIndex), logLuminance); }
        return graph.CreateParameterBuffer(std::move(block), "ScenePass", sizeof(Data));
    }
}
