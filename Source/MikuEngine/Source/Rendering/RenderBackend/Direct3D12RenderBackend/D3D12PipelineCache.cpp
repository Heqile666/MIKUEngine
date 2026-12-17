#include "mikupch.h"
#include "D3D12PipelineCache.h"
#include "Foundation/Hash/Sha256.h"
#include "Foundation/IO/TextFile.h"
#include <fstream>
#include <string_view>

namespace MIKU
{
    namespace
    {
        template<class T> void Append(std::string& key, const T& value)
        { key.append(reinterpret_cast<const char*>(&value), sizeof(value)); }

        std::string_view Bytes(const D3D12_SHADER_BYTECODE& shader)
        { return shader.BytecodeLength ? std::string_view(static_cast<const char*>(shader.pShaderBytecode), shader.BytecodeLength) : std::string_view{}; }

        void AppendStencil(std::string& key, const D3D12_DEPTH_STENCILOP_DESC& stencil)
        {
            Append(key, stencil.StencilFailOp); Append(key, stencil.StencilDepthFailOp);
            Append(key, stencil.StencilPassOp); Append(key, stencil.StencilFunc);
        }
    }

    D3D12PipelineCache::~D3D12PipelineCache()
    {
        if (!directory.empty())
        { MIKU_CORE_INFO("PSO disk cache: {} hits, {} misses, {} rejected", hits, misses, rejected); }
    }

    void D3D12PipelineCache::Initialize(const std::filesystem::path& root, const std::string& identity,
                                       const void* signature, std::size_t size)
    {
        if (root.empty()) { return; }
        const std::string scope = Sha256({"d3d12-graphics-cache-v1", identity, std::string_view(static_cast<const char*>(signature), size)});
        if (scope.empty()) { return; }
        std::error_code error;
        std::filesystem::create_directories(root / scope, error);
        if (error) { MIKU_CORE_WARN("Cannot open pipeline cache: {}", error.message()); return; }
        directory = root / scope;
    }

    std::string D3D12PipelineCache::Key(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc) const
    {
        // This renderer uses vertex pulling. Do not cache future input-layout / stream-output variants until their contents have a canonical key.
        if (directory.empty() || desc.InputLayout.NumElements || desc.StreamOutput.NumEntries || desc.StreamOutput.NumStrides) { return {}; }
        std::string states;
        Append(states, desc.VS.BytecodeLength); Append(states, desc.PS.BytecodeLength); Append(states, desc.HS.BytecodeLength);
        Append(states, desc.DS.BytecodeLength); Append(states, desc.GS.BytecodeLength);
        Append(states, desc.SampleMask); Append(states, desc.IBStripCutValue); Append(states, desc.PrimitiveTopologyType);
        Append(states, desc.NumRenderTargets); Append(states, desc.DSVFormat);
        for (DXGI_FORMAT format : desc.RTVFormats) { Append(states, format); }
        Append(states, desc.SampleDesc.Count); Append(states, desc.SampleDesc.Quality);
        Append(states, desc.NodeMask); Append(states, desc.Flags);
        Append(states, desc.BlendState.AlphaToCoverageEnable); Append(states, desc.BlendState.IndependentBlendEnable);
        for (const D3D12_RENDER_TARGET_BLEND_DESC& blend : desc.BlendState.RenderTarget)
        {
            Append(states, blend.BlendEnable); Append(states, blend.LogicOpEnable);
            Append(states, blend.SrcBlend); Append(states, blend.DestBlend); Append(states, blend.BlendOp);
            Append(states, blend.SrcBlendAlpha); Append(states, blend.DestBlendAlpha); Append(states, blend.BlendOpAlpha);
            Append(states, blend.LogicOp); Append(states, blend.RenderTargetWriteMask);
        }
        const D3D12_RASTERIZER_DESC& raster = desc.RasterizerState;
        Append(states, raster.FillMode); Append(states, raster.CullMode); Append(states, raster.FrontCounterClockwise);
        Append(states, raster.DepthBias); Append(states, raster.DepthBiasClamp); Append(states, raster.SlopeScaledDepthBias);
        Append(states, raster.DepthClipEnable); Append(states, raster.MultisampleEnable); Append(states, raster.AntialiasedLineEnable);
        Append(states, raster.ForcedSampleCount); Append(states, raster.ConservativeRaster);
        const D3D12_DEPTH_STENCIL_DESC& depth = desc.DepthStencilState;
        Append(states, depth.DepthEnable); Append(states, depth.DepthWriteMask); Append(states, depth.DepthFunc);
        Append(states, depth.StencilEnable); Append(states, depth.StencilReadMask); Append(states, depth.StencilWriteMask);
        AppendStencil(states, depth.FrontFace); AppendStencil(states, depth.BackFace);
        return Sha256({states, Bytes(desc.VS), Bytes(desc.PS), Bytes(desc.HS), Bytes(desc.DS), Bytes(desc.GS)});
    }

    std::string D3D12PipelineCache::Load(const std::filesystem::path& file)
    {
        std::ifstream input(file, std::ios::binary | std::ios::ate);
        const std::streamoff length = input ? static_cast<std::streamoff>(input.tellg()) : 0;
        if (length <= 65 || length > 64 * 1024 * 1024) { return {}; }
        std::string data(static_cast<std::size_t>(length), '\0');
        input.seekg(0);
        if (!input.read(data.data(), length)) { return {}; }
        const std::string_view payload(data.data() + 65, data.size() - 65);
        if (data[64] == '\n' && Sha256({payload}) == data.substr(0, 64)) { return std::string(payload); }
        ++rejected;
        MIKU_CORE_WARN("Ignoring damaged pipeline cache entry: {}", file.filename().u8string());
        return {};
    }

    void D3D12PipelineCache::Save(const std::filesystem::path& file, ID3D12PipelineState& pipeline)
    {
        Microsoft::WRL::ComPtr<ID3DBlob> blob;
        if (FAILED(pipeline.GetCachedBlob(&blob)) || !blob || !blob->GetBufferSize()) { return; }
        const std::string payload(static_cast<const char*>(blob->GetBufferPointer()), blob->GetBufferSize());
        const std::string checksum = Sha256({payload});
        if (checksum.empty()) { return; }
        WriteTextFileAtomically(file, checksum + '\n' + payload);
    }

    HRESULT D3D12PipelineCache::CreateGraphicsPipeline(ID3D12Device& device, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& description,
                                                       Microsoft::WRL::ComPtr<ID3D12PipelineState>& output)
    {
        const std::string key = Key(description);
        if (key.empty()) { return device.CreateGraphicsPipelineState(&description, IID_PPV_ARGS(&output)); }
        const std::filesystem::path file = directory / (key + ".pso");
        std::string cached = Load(file);
        D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = description;
        if (!cached.empty()) { desc.CachedPSO = {cached.data(), cached.size()}; }
        HRESULT result = device.CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&output));
        if (FAILED(result) && !cached.empty())
        {
            ++rejected;
            MIKU_CORE_WARN("Driver rejected cached pipeline (HRESULT {:#x}); rebuilding", static_cast<unsigned>(result));
            cached.clear();
            desc.CachedPSO = {};
            result = device.CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&output));
        }
        if (SUCCEEDED(result))
        {
            if (cached.empty()) { ++misses; Save(file, *output.Get()); }
            else { ++hits; }
        }
        return result;
    }
}
