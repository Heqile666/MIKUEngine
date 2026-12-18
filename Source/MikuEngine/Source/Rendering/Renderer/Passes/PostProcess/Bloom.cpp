#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"
#include "Rendering/Renderer/Resources/RenderResources.h"

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::AddConvolutionBloomPasses(RenderGraph& graph, RenderGraphTextureHandle color,
        const ShaderBindings& bindings)
    {
        using Format = RenderBackendTextureFormat;
        using Data = SceneShader::ScreenPassConstants;
        const auto* field = bindings.shader->layout.Find(bindings.shader->layout.convolutionBloom);
        RenderGraphTextureHandle kernel;
        for (const auto& texture : bindings.textures)
        {
            if (field && texture.byteOffset == field->byteOffset && texture.owner && texture.owner->view)
            {
                kernel = graph.ImportExternalTexture(texture.owner->view, "BloomSpectrum");
                break;
            }
        }

        // The FFT variant uses a 1024-point transform. Keep a guard band
        // against circular wrap and scale the image without stretching it.
        constexpr uint32 side = 1024;
        if (!kernel || graph.GetTextureDesc(kernel).width != side || graph.GetTextureDesc(kernel).height != side)
        {
            return AddBloomPasses(graph, color);
        }
        const float scale = float(side - side / 16) / float((std::max)(view.displayWidth, view.displayHeight));
        const uint32 width = (std::max)(1u, uint32(std::round(view.displayWidth * scale)));
        const uint32 height = (std::max)(1u, uint32(std::round(view.displayHeight * scale)));
        auto source = CreateScreenPassTarget(graph, "ConvolutionSource", width, height, Format::R11G11B10Float);
        Data settings{};
        settings.inverseSize = 1.0f / glm::vec2(width, height);
        settings.parameters = {float(width), float(height), textures.normals ? 1.0f : 0.0f, 0.0f};
        AddScreenPass(graph, "ConvolutionBloom::Setup", ShaderID::ConvolutionSourcePS,
            ScreenPassInputs{}.Color(color).Normal(textures.normals), source, width, height, settings);

        auto transform = [&](const char* eventName, const char* outputName, ShaderID id,
                             uint32 count, uint32 outputWidth, Format format, bool multiply) {
            const auto shader = shaders.GetOrLoadShader(id);
            if (!shader) { valid = false; return; }
            auto desc = RenderBackendTextureDesc::CreateTexture2D(outputWidth, height, 1, format);
            desc.flags = RenderBackendTextureCreateFlags::UnorderedAccess | RenderBackendTextureCreateFlags::ShaderResource;
            const auto output = graph.CreateTexture(desc, outputName);
            RenderGraphParameters block;
            block.Append(settings);
            block.Bind(offsetof(Data, colorIndex), source);
            if (multiply) { block.Bind(offsetof(Data, bloomIndex), kernel); }
            block.Bind(offsetof(Data, outputIndex), output, RenderGraphParameters::Access::UAV, 0);
            ShaderArguments args;
            args.pass = graph.CreateParameterBuffer(std::move(block), "ConvolutionBloomConstants", sizeof(Data));
            graph.AddPass(eventName, RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
                args.Declare(builder);
                return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    commands.Dispatch(shader, args.Resolve(registry), count, 1, 1);
                };
            });
            source = output;
        };
        transform("ConvolutionBloom::ForwardFFT", "BloomForward", ShaderID::BloomForwardCS,
                  height, side, Format::R32G32B32A32Float, false);
        transform("ConvolutionBloom::Convolve", "BloomConvolve", ShaderID::BloomConvolveCS,
                  side, side, Format::R32G32B32A32Float, true);
        transform("ConvolutionBloom::InverseFFT", "BloomInverse", ShaderID::BloomInverseCS,
                  height, width, Format::R16G16B16A16Float, false);
        return source;
    }

    RenderGraphTextureHandle SceneRenderer::AddBloomPyramidPasses(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (!postProcess.bloomMipCount || postProcess.bloomMipCount > 12)
        { valid = Log::Error("Bloom mip count must be between 1 and 12"); return {}; }
        std::vector<RenderGraphTextureHandle> levels;
        std::vector<glm::uvec2> extents;
        glm::uvec2 extent{view.displayWidth, view.displayHeight};
        RenderGraphTextureHandle source = color;
        SceneShader::ScreenPassConstants settings{};
        for (uint32 mip = 0; mip < postProcess.bloomMipCount; ++mip)
        {
            const glm::uvec2 sourceExtent = extent;
            extent = glm::max((extent + 1u) / 2u, glm::uvec2(1));
            const RenderGraphTextureHandle level = CreateScreenPassTarget(graph, "BloomDownsample",
                extent.x, extent.y, RenderBackendTextureFormat::R11G11B10Float);
            settings.inverseSize = 1.0f / glm::vec2(mip ? extent : sourceExtent);
            const float knee = postProcess.bloomThreshold * postProcess.bloomKnee + 0.00001f;
            settings.parameters = {postProcess.bloomThreshold, postProcess.bloomThreshold - knee, knee * 2, 0.25f / knee};
            const auto eventName = IndexedPostProcessEvent(mip ? "Bloom::Downsample" : "Bloom::Setup", mip);
            AddScreenPass(graph, eventName.c_str(),
                mip ? ShaderID::BloomReducePS : ShaderID::BloomPrefilterPS,
                ScreenPassInputs{}.Color(source), level, extent.x, extent.y, settings);
            levels.push_back(level);
            extents.push_back(extent);
            source = level;
            if (extent == glm::uvec2(1)) { break; }
        }
        for (size_t mip = levels.size() - 1; mip > 0; --mip)
        {
            const glm::uvec2 outputExtent = extents[mip - 1];
            const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "BloomUpsample",
                outputExtent.x, outputExtent.y, RenderBackendTextureFormat::R11G11B10Float);
            settings.inverseSize = 1.0f / glm::vec2(outputExtent);
            settings.parameters = {postProcess.bloomScatter, 0, 0, 0};
            const auto eventName = IndexedPostProcessEvent("Bloom::Upsample", mip - 1);
            AddScreenPass(graph, eventName.c_str(), ShaderID::BloomUpsamplePS,
                ScreenPassInputs{}.Color(source).Bloom(levels[mip - 1]), output, outputExtent.x, outputExtent.y, settings);
            source = output;
        }
        return source;
    }

    RenderGraphTextureHandle SceneRenderer::AddBloomPasses(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (postProcess.bloomIntensity <= 0.0f) { return {}; }
        if (postProcess.bloomMipCount > 1) { return AddBloomPyramidPasses(graph, color); }
        const uint32 width = (std::max)(view.displayWidth / 4, 1u);
        const uint32 height = (std::max)(view.displayHeight / 4, 1u);
        const RenderBackendTextureFormat format = RenderBackendTextureFormat::R16G16B16A16Float;
        const RenderGraphTextureHandle downsample = CreateScreenPassTarget(graph, "BloomDownsample", width, height, format);
        const RenderGraphTextureHandle horizontal = CreateScreenPassTarget(graph, "BloomHorizontal", width, height, format);
        const RenderGraphTextureHandle vertical = CreateScreenPassTarget(graph, "BloomVertical", width, height, format);
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.0f / view.displayWidth, 1.0f / view.displayHeight};
        settings.parameters.x = postProcess.bloomThreshold;
        AddScreenPass(graph, "Bloom::Downsample", ShaderID::BloomDownsamplePS, ScreenPassInputs{}.Color(color), downsample, width, height, settings);
        settings.inverseSize = {1.0f / width, 1.0f / height};
        settings.direction = {1, 0};
        AddScreenPass(graph, "Bloom::BlurHorizontal", ShaderID::BloomBlurPS, ScreenPassInputs{}.Color(downsample), horizontal, width, height, settings);
        settings.direction = {0, 1};
        AddScreenPass(graph, "Bloom::BlurVertical", ShaderID::BloomBlurPS, ScreenPassInputs{}.Color(horizontal), vertical, width, height, settings);
        return vertical;
    }
}
