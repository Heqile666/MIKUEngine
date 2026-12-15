#pragma once
#include "Foundation/FundamentalTypes.h"
#include "Rendering/Shader/ShaderParameters.h"
#include <memory>
#include <vector>

namespace MIKU
{
    struct TextureResource;
    struct BufferResource;
    struct ShaderResource;
    using BufferRef = std::shared_ptr<const BufferResource>;
    using TextureRef = std::shared_ptr<const TextureResource>;
    using ShaderRef = std::shared_ptr<const ShaderResource>;

    template<class Resource>
    struct ShaderResourceBinding
    {
        uint32 byteOffset;
        Resource owner;
    };

    // Shared by mesh surfaces and full-screen effects. Descriptor indices belong to the renderer.
    struct ShaderBindings
    {
        ShaderRef shader;
        std::vector<uint32> words;
        std::vector<ShaderResourceBinding<TextureRef>> textures;
        std::vector<ShaderResourceBinding<BufferRef>> buffers;

        void Initialize(const ShaderRef& program);
        void Set(const ShaderParameter& field, const ShaderParameterValue& value);
        void Set(const ShaderParameter& field, const TextureRef& texture);
        void Set(const ShaderParameter& field, const BufferRef& buffer);
    };
}
