#pragma once
#include "RenderGraphHandles.h"
#include <type_traits>

namespace MIKU
{
    // Owned by the graph. Bindings keep graph handles until the allocation phase.
    // byteOffset is relative to the beginning of this buffer, including any prior records.
    struct RenderGraphParameters
    {
        enum class Access { SRV, UAV, ReadOnlyDepth };
        struct Binding
        {
            uint32 byteOffset;
            RenderGraphTextureHandle texture;
            RenderGraphBufferHandle buffer;
            Access access;
            uint32 mip;
        };
        std::vector<uint32> words;
        std::vector<Binding> bindings;

        template<class T>
        uint32 Append(const T& value)
        {
            static_assert(std::is_trivially_copyable_v<T> && sizeof(T) % sizeof(uint32) == 0);
            const size_t first = words.size();
            words.resize(first + sizeof(T) / sizeof(uint32));
            std::memcpy(words.data() + first, &value, sizeof(T));
            return static_cast<uint32>(first * sizeof(uint32));
        }

        void Bind(uint32 byteOffset, RenderGraphTextureHandle texture, Access access = Access::SRV, uint32 mip = UINT32_MAX)
        { bindings.push_back({byteOffset, texture, {}, access, mip}); }

        void Bind(uint32 byteOffset, RenderGraphBufferHandle buffer, Access access = Access::SRV)
        { bindings.push_back({byteOffset, {}, buffer, access, UINT32_MAX}); }
    };
}
