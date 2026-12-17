#include "mikupch.h"
#include "Shared/SceneDrawData.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/View/SceneViewState.h"

namespace MIKU
{
    // The project supplies the coverage and response. Filter only its isolated
    // background radiance, at scene resolution before late translucency.
    void SceneRenderer::AddLightWrapPasses(RenderGraph& graph)
    {
        const auto& bindings = view.GetPostProcessBindings();
        constexpr auto format = RenderBackendTextureFormat::R16G16B16A16Float;
        const glm::uvec2 full{view.renderWidth, view.renderHeight};
        std::array<glm::uvec2, 5> sizes{};
        auto size = full;
        for (auto& level : sizes)
        {
            size = (size + 1u) / 2u;
            level = size;
        }
        ScenePassInputs inputs{};
        inputs.color = textures.color;
        inputs.depth = textures.depth;
        inputs.layerDepth = textures.layerDepth;
        inputs.surfaceMask = textures.surfaceMask;
        // A point sample on the boundary of a 2x2 footprint depends on the
        // physical texture extent. Keep the coverage grid aligned to the
        // half-resolution pass, even when the last footprint is incomplete.
        const glm::uvec2 extent = sizes[0] * 2u;
        const auto mode = bindings.shader->layout.lightWrapMask;
        if (mode != LightWrapMaskMode::Native && extent != full)
        {
            const auto mask = textures.surfaceMask;
            const bool offsets = mode == LightWrapMaskMode::PixelOffsets;
            const auto padded = CreateScreenPassTarget(graph, "LightWrapCoverage", extent.x, extent.y,
                offsets ? RenderBackendTextureFormat::R8G8B8A8Unorm : graph.GetTextureDesc(mask).format);
            SceneShader::ScreenPassConstants params{};
            params.parameters.x = offsets ? 1.f : 0.f;
            AddScreenPass(graph, "LightWrapCoverage", ShaderID::LightWrapCoveragePS,
                ScreenPassInputs{}.Color(mask), padded, extent.x, extent.y, params);
            inputs.surfaceMask = padded;
        }
        auto setup = CreateScreenPassTarget(graph, "LightWrapSetup", sizes[0].x, sizes[0].y, format);
        if (!AddScreenPass(graph, "LightWrapSetup", bindings, inputs, setup, ScreenPassEntry::LightWrapSetup))
        { valid = false; return; }

        auto source = setup;
        auto filter = [&](size_t from, size_t to) {
            const bool up = to < from;
            const auto name = up ? "LightWrapUp" : "LightWrapDown";
            const auto dest = sizes[to];
            auto target = CreateScreenPassTarget(graph, name, dest.x, dest.y, format);
            SceneShader::ScreenPassConstants params{};
            params.inverseSize = 1.f / glm::vec2(sizes[from]);
            params.direction = 1.f / glm::vec2(dest);
            ScreenPassInputs samples{};
            samples.color = source;
            if (to == 0) { samples.blurred = setup; }
            AddScreenPass(graph, name, up ? ShaderID::LightWrapUpPS : ShaderID::LightWrapDownPS,
                          samples, target, dest.x, dest.y, params);
            source = target;
        };
        for (size_t i = 1; i < sizes.size(); ++i) { filter(i - 1, i); }
        for (size_t i = sizes.size() - 1; i != 0; --i) { filter(i, i - 1); }

        inputs.layerDepth = {};
        inputs.lightWrap = source;
        auto result = CreateScreenPassTarget(graph, "LightWrapComposite", full.x, full.y, format);
        if (!AddScreenPass(graph, "LightWrapComposite", bindings, inputs, result, ScreenPassEntry::LightWrapComposite))
        { valid = false; return; }
        textures.color = result;
    }

    void SceneRenderer::AddLocalExposurePasses(RenderGraph& graph, ScenePassInputs& inputs)
    {
        using Format = RenderBackendTextureFormat;
        using Data = SceneShader::ScreenPassConstants;
        glm::uvec2 size{view.displayWidth, view.displayHeight};
        auto source = inputs.color;
        // Accumulate the bilateral grid at quarter resolution. The low-frequency
        // path continues reducing linear color before applying the logarithm.
        for (uint32 level = 0; level < 4; ++level)
        {
            // Use a 4x4 box for the grid input. Later reductions use the
            // overlapping four-tap filter at half the destination texel size.
            const uint32 scale = level ? 2u : 4u;
            Data settings{};
            settings.inverseSize = 1.0f / glm::vec2(size);
            size = (size + (scale - 1u)) / scale;
            settings.direction = (level ? 0.5f : 0.25f) / glm::vec2(size);
            const auto target = CreateScreenPassTarget(graph, "ExposureReduce", size.x, size.y, Format::R11G11B10Float);
            AddScreenPass(graph, "ExposureReduce", ShaderID::ExposureReducePS,
                ScreenPassInputs{}.Color(source), target, size.x, size.y, settings);
            source = target;
            if (level != 0) { continue; }

            const glm::uvec2 tiles = (size + 63u) / 64u;
            const auto shader = shaders.GetOrLoadShader(ShaderID::LocalExposureGridCS);
            if (!shader) { valid = false; return; }
            auto desc = RenderBackendTextureDesc::CreateTexture2D(tiles.x * 32u, tiles.y, 1, Format::R32G32Float);
            desc.flags = RenderBackendTextureCreateFlags::UnorderedAccess | RenderBackendTextureCreateFlags::ShaderResource;
            inputs.localExposureGrid = graph.CreateTexture(desc, "LocalExposureGrid");
            RenderGraphParameters block;
            block.Append(Data{});
            block.Bind(offsetof(Data, colorIndex), source);
            block.Bind(offsetof(Data, outputIndex), inputs.localExposureGrid, RenderGraphParameters::Access::UAV, 0);
            ShaderArguments args;
            args.pass = graph.CreateParameterBuffer(std::move(block), "LocalExposureGrid", sizeof(Data));
            graph.AddPass("LocalExposureGrid", RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
                args.Declare(builder);
                return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    commands.Dispatch(shader, args.Resolve(registry), tiles.x, tiles.y, 1);
                };
            });
        }

        // An optional project entry supplies the log luminance and a second
        // scalar field to filter with the same separable kernel.
        const auto& bindings = view.GetPostProcessBindings();
        const auto format = bindings.shader->localExposure ? Format::R16G16Float : Format::R16Float;
        const auto logLight = CreateScreenPassTarget(graph, "LogLuminance", size.x, size.y, format);
        if (bindings.shader->localExposure)
        {
            ScenePassInputs reduced{};
            reduced.color = source;
            reduced.normals = inputs.normals;
            reduced.depth = inputs.depth;
            if (!AddScreenPass(graph, "LocalExposureSetup", bindings, reduced, logLight, ScreenPassEntry::LocalExposure))
            { valid = false; return; }
        }
        else
        {
            AddScreenPass(graph, "LocalExposureSetup", ShaderID::ExposureLogPS, ScreenPassInputs{}.Color(source),
                logLight, size.x, size.y, Data{});
        }
        const uint32 halfWidth = (size.x + 1u) / 2u;
        const auto horizontal = CreateScreenPassTarget(graph, "ExposureHorizontal", halfWidth, size.y, format);
        inputs.logLuminance = CreateScreenPassTarget(graph, "ExposureVertical", size.x, size.y, format);
        Data blur{};
        blur.direction = {1.0f / size.x, 0};
        AddScreenPass(graph, "ExposureHorizontal", ShaderID::ExposureBlurPS, ScreenPassInputs{}.Color(logLight),
            horizontal, halfWidth, size.y, blur);
        blur.direction = {0, 1.0f / size.y};
        AddScreenPass(graph, "ExposureVertical", ShaderID::ExposureBlurPS, ScreenPassInputs{}.Color(horizontal),
            inputs.logLuminance, size.x, size.y, blur);
    }

    void SceneRenderer::RenderPostProcessing(RenderGraph& graph)
    {
        if (!view.UsesHdr()) { return; }
        const RenderGraphTextureHandle outlined = AddOutlinePass(graph, textures.color);
        const RenderGraphTextureHandle antialiased = AddTemporalAntiAliasingPass(graph, outlined);
        const auto& postShader = view.GetPostProcessBindings();
        const bool convolution = postShader.shader && !postShader.shader->layout.convolutionBloom.empty() && postProcess.bloomIntensity > 0;
        const RenderGraphTextureHandle bloom = convolution ? AddConvolutionBloom(graph, antialiased, postShader)
                                                          : AddBloomPasses(graph, antialiased);
        if (view.GetPostProcessBindings().shader)
        {
            const auto& bindings = view.GetPostProcessBindings();
            const RenderGraphTextureHandle output = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(
                view.displayWidth, view.displayHeight, 1, RenderBackendTextureFormat::R8G8B8A8Unorm), "PostProcessColor");
            ScenePassInputs inputs{};
            inputs.color = antialiased;
            inputs.bloom = bloom;
            inputs.depth = textures.depth;
            inputs.normals = textures.normals;
            inputs.shadingMask = textures.shadingMask;
            inputs.shadowDepth = shadows.depth;
            inputs.lighting = textures.lighting;
            if (bindings.shader->layout.localExposure)
            {
                AddLocalExposurePasses(graph, inputs);
                if (!valid) { return; }
            }
            if (bindings.shader && bindings.shader->colorGrading)
            {
                auto* state = view.GetViewState();
                const auto& program = bindings.shader;
                auto** cache = state && program->layout.staticColorGrading
                    ? &state->PrepareColorGrading(program->id) : nullptr;
                if (cache && *cache) { inputs.colorGrading = graph.ImportExternalTexture(*cache, "ColorGradingLUT"); }
                else
                {
                    constexpr uint32 side = SceneShader::ColorGradingLUTSide;
                    inputs.colorGrading = CreateScreenPassTarget(graph, "ColorGradingLUT", side * side, side,
                        RenderBackendTextureFormat::R16G16B16A16Float);
                    if (!AddScreenPass(graph, "ColorGrading", bindings, {}, inputs.colorGrading, ScreenPassEntry::ColorGrading))
                    { valid = false; return; }
                    if (cache) { graph.ExportTextureDeferred(inputs.colorGrading, cache); }
                }
            }
            if (!AddScreenPass(graph, "PostProcessShader", bindings, inputs, output))
            { valid = false; return; }
            textures.color = AddAntiAliasingPass(graph, output);
            return;
        }
        const RenderGraphTextureHandle tonemapped = AddTonemapPass(graph, antialiased, bloom);
        textures.color = AddAntiAliasingPass(graph, tonemapped);
    }
}
