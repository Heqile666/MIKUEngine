#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/SceneRendering.h"
#include "Rendering/Renderer/ShaderCollection.h"
#include "SceneDrawData.h"
#include <cstring>

namespace MIKU
{
    bool AddScreenPass(SceneRenderContext& context, const char* name, RenderBackendShaderHandle pixelShader,
        const ShaderParameterBindings& bindings, const AuthoredScreenPassInputs& inputs, RenderGraphTextureHandle output)
    {
        const RenderBackendShaderHandle vertexShader = context.shaders.GetOrLoadShader(ShaderID::ScreenSurfaceVS);
        if (!pixelShader || !vertexShader || !output) { return Log::Error("Missing screen-pass shader or output"); }

        std::vector<uint32> words;
        std::vector<RenderGraphTextureHandle> textures;
        std::vector<RenderGraphBufferHandle> buffers;
        uint32 byteOffset = 0;
        if (!AppendShaderParameters(context.graph, bindings, words, textures, buffers, byteOffset)) { return false; }
        RenderGraphBufferHandle parameters;
        if (!words.empty())
        {
            const RenderBackendBufferDescription description = RenderBackendBufferDescription::Create(
                sizeof(uint32), static_cast<uint32>(words.size()), RenderBackendBufferCreateFlags::ShaderResource);
            parameters = context.graph.CreateBuffer(description, "ScreenShaderParameters");
            context.graph.UploadBufferDeferred(parameters, words.data(), description.size, RenderGraphSourceDataLifetimeHint::OnlyValidNow);
        }
        const RenderGraphBufferHandle view = context.meshes->GetViewUniforms();
        const RenderGraphBufferHandle lights = context.meshes->GetLightBuffer();
        const uint32 lightCount = context.meshes->GetLightCount();
        const uint32 width = inputs.outputExtent.x ? inputs.outputExtent.x : context.view.displayWidth;
        const uint32 height = inputs.outputExtent.y ? inputs.outputExtent.y : context.view.displayHeight;
        context.graph.AddPass(name, RenderGraphPassFlags::Graphics, [=](RenderGraphBuilder& builder) {
            const RenderGraphTextureHandle sceneInputs[] = {inputs.color, inputs.bloom, inputs.depth, inputs.normals, inputs.shadingMask, inputs.shadowDepth, inputs.lighting};
            for (RenderGraphTextureHandle texture : sceneInputs)
            { if (texture) { builder.ReadTexture(texture, RenderBackendResourceState::ShaderResource); } }
            for (RenderGraphTextureHandle texture : textures) { builder.ReadTexture(texture, RenderBackendResourceState::ShaderResource); }
            for (RenderGraphBufferHandle buffer : buffers) { builder.ReadBuffer(buffer, RenderBackendResourceState::ShaderResource); }
            if (parameters) { builder.ReadBuffer(parameters, RenderBackendResourceState::ShaderResource); }
            builder.ReadBuffer(view, RenderBackendResourceState::ShaderResource);
            if (lights) { builder.ReadBuffer(lights, RenderBackendResourceState::ShaderResource); }
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, output, RenderBackendRenderPassLoadOperation::Discard, RenderBackendRenderPassStoreOperation::Store);
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                SceneShader::DrawConstants data{};
                data.viewBufferIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(view);
                data.lightCount = lightCount;
                data.lightsBufferIndex = lights ? registry.GetBufferSRVBindlessResourceDescriptorIndex(lights) : UINT32_MAX;
                const auto descriptor = [&](RenderGraphTextureHandle texture) -> uint32 {
                    return texture ? registry.GetTextureSRVBindlessResourceDescriptorIndex(texture) : UINT32_MAX;
                };
                data.sceneColorTextureIndex = descriptor(inputs.color);
                data.sceneBloomTextureIndex = descriptor(inputs.bloom);
                data.sceneDepthTextureIndex = descriptor(inputs.depth);
                data.sceneNormalTextureIndex = descriptor(inputs.normals);
                data.sceneShadingMaskTextureIndex = descriptor(inputs.shadingMask);
                data.shadowTextureIndex = descriptor(inputs.shadowDepth);
                data.sceneLightingTextureIndex = descriptor(inputs.lighting);
                if (parameters) { data.surfaceParametersIndex = registry.GetBufferSRVBindlessResourceDescriptorIndex(parameters); }
                RenderBackendPushConstantValues constants{};
                std::memcpy(constants.data, &data, sizeof(data));
                commands.Draw(vertexShader, pixelShader, {}, constants, 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
            };
        });
        return context.graph.IsValid();
    }

    RenderGraphTextureHandle CreateScreenPassTarget(SceneRenderContext& context, const char* name,
        uint32 width, uint32 height, RenderBackendTextureFormat format)
    {
        return context.graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(width, height, 1, format), name);
    }

    template<size_t OutputCount>
    static void AddBuiltinScreenPass(SceneRenderContext& context, const char* name, ShaderID shader,
        const std::array<RenderGraphTextureHandle, 4>& inputs, const std::array<RenderGraphTextureHandle, OutputCount>& outputs,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants settings)
    {
        const RenderBackendShaderHandle vertex = context.shaders.GetOrLoadShader(ShaderID::ScreenVS);
        const RenderBackendShaderHandle pixel = context.shaders.GetOrLoadShader(shader);
        if (!vertex || !pixel) { context.valid = Log::Error("Missing built-in screen-pass shader"); return; }
        context.graph.AddPass(name, RenderGraphPassFlags::Graphics, [=](RenderGraphBuilder& builder) {
            for (RenderGraphTextureHandle texture : inputs)
            { if (texture) { builder.ReadTexture(texture, RenderBackendResourceState::ShaderResource); } }
            builder.SetRenderArea(0, 0, width, height);
            for (uint32 index = 0; index < OutputCount; ++index)
            { builder.SetRenderTargetBinding(index, outputs[index], RenderBackendRenderPassLoadOperation::Discard, RenderBackendRenderPassStoreOperation::Store); }
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                SceneShader::ScreenPassConstants data = settings;
                const auto descriptor = [&](RenderGraphTextureHandle texture) -> uint32 {
                    return texture ? registry.GetTextureSRVBindlessResourceDescriptorIndex(texture) : UINT32_MAX;
                };
                data.colorIndex = descriptor(inputs[0]);
                data.depthIndex = descriptor(inputs[1]);
                data.normalIndex = descriptor(inputs[2]);
                data.bloomIndex = descriptor(inputs[3]);
                RenderBackendPushConstantValues constants{};
                std::memcpy(constants.data, &data, sizeof(data));
                commands.Draw(vertex, pixel, {}, constants, 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
            };
        });
    }

    void AddScreenPass(SceneRenderContext& context, const char* name, ShaderID shader,
        const std::array<RenderGraphTextureHandle, 4>& inputs, RenderGraphTextureHandle output,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants settings)
    {
        AddBuiltinScreenPass(context, name, shader, inputs, std::array<RenderGraphTextureHandle, 1>{output}, width, height, settings);
    }

    void AddScreenPassMrt(SceneRenderContext& context, const char* name, ShaderID shader,
        const std::array<RenderGraphTextureHandle, 4>& inputs, const std::array<RenderGraphTextureHandle, 2>& outputs,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants settings)
    {
        AddBuiltinScreenPass(context, name, shader, inputs, outputs, width, height, settings);
    }
}
