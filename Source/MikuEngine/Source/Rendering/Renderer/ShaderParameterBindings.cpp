#include "mikupch.h"
#include "ShaderParameterBindings.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include <algorithm>

namespace MIKU
{
    bool AppendShaderParameters(RenderGraph& graph, const ShaderParameterBindings& bindings,
        std::vector<uint32>& words, std::vector<RenderGraphTextureHandle>& textures,
        std::vector<RenderGraphBufferHandle>& buffers, uint32& byteOffset)
    {
        if (words.size() + bindings.words.size() > UINT32_MAX / sizeof(uint32))
        { return Log::Error("Shader parameters exceed the addressable buffer size"); }
        const size_t firstWord = words.size();
        byteOffset = static_cast<uint32>(firstWord * sizeof(uint32));
        words.insert(words.end(), bindings.words.begin(), bindings.words.end());
        for (const SurfaceTextureBinding& binding : bindings.textures)
        {
            const uint32 word = binding.byteOffset / sizeof(uint32);
            const int32 descriptor = binding.texture ? binding.texture->GetShaderResourceIndex() : -1;
            if (descriptor < 0 || binding.byteOffset % sizeof(uint32) || word >= bindings.words.size())
            { return Log::Error("Invalid shader texture parameter binding"); }
            words[firstWord + word] = static_cast<uint32>(descriptor);
            const RenderGraphTextureHandle handle = graph.ImportExternalTexture(binding.texture, "ShaderTexture");
            if (std::find(textures.begin(), textures.end(), handle) == textures.end()) { textures.push_back(handle); }
        }
        for (const SurfaceBufferBinding& binding : bindings.buffers)
        {
            const uint32 word = binding.byteOffset / sizeof(uint32);
            const int32 descriptor = binding.buffer ? binding.buffer->GetShaderResourceIndex() : -1;
            if (descriptor < 0 || binding.byteOffset % sizeof(uint32) || word >= bindings.words.size())
            { return Log::Error("Invalid shader buffer parameter binding"); }
            words[firstWord + word] = static_cast<uint32>(descriptor);
            const RenderGraphBufferHandle handle = graph.ImportExternalBuffer(binding.buffer, "ShaderBuffer");
            if (std::find(buffers.begin(), buffers.end(), handle) == buffers.end()) { buffers.push_back(handle); }
        }
        return true;
    }
}
