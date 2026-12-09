#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <filesystem>
#include <string>

namespace MIKU
{
    class D3D12PipelineCache
    {
    public:
        ~D3D12PipelineCache();
        void Initialize(const std::filesystem::path& directory, const std::string& deviceIdentity,
                        const void* rootSignature, std::size_t rootSignatureSize);
        HRESULT CreateGraphicsPipeline(ID3D12Device& device, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& description,
                                       Microsoft::WRL::ComPtr<ID3D12PipelineState>& output);
    private:
        std::string Key(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& description) const;
        std::string Load(const std::filesystem::path& file);
        void Save(const std::filesystem::path& file, ID3D12PipelineState& pipeline);
        std::filesystem::path directory;
        std::size_t hits = 0, misses = 0, rejected = 0;
    };
}
