#pragma once
#include "Foundation/FundamentalTypes.h"
#include "Rendering/Shader/ShaderParameters.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace MIKU
{
    struct TextureResource;
    struct BufferResource;
    struct ShaderResource;
    using BufferRef = std::shared_ptr<const BufferResource>;
    using TextureRef = std::shared_ptr<const TextureResource>;
    using ShaderRef = std::shared_ptr<const ShaderResource>;

    struct ShaderTextureViews
    {
        TextureRef linear;
        TextureRef srgb;
    };

    // Read-only during binding. A draw retains only the resource versions its shader uses.
    struct ShaderParameterResources
    {
        std::map<std::string, ShaderTextureViews> textures;
        std::map<std::string, BufferRef> buffers;
        std::map<TextureFallback, TextureRef> fallbackTextures;
    };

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
        void BindParameters(const ShaderRef& program, const ShaderParameterResources& resources,
                            const ShaderParameterValues& defaults, const ShaderParameterValues* overrides = nullptr,
                            const TextureRef& baseColor = {});
        void Set(const ShaderParameter& field, const ShaderParameterValue& value);
        void Set(const ShaderParameter& field, const TextureRef& texture);
        void Set(const ShaderParameter& field, const BufferRef& buffer);
    };
}
