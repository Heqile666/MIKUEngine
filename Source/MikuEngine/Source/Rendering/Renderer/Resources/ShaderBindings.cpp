#include "mikupch.h"
#include "ShaderBindings.h"
#include "RenderResources.h"
#include <cstring>

namespace MIKU
{
    void ShaderBindings::Initialize(const ShaderRef& program)
    {
        shader = program;
        words.assign(program ? program->layout.byteSize / sizeof(uint32) : 0, 0);
        textures.clear();
        buffers.clear();
    }

    void ShaderBindings::BindParameters(const ShaderRef& program, const ShaderParameterResources& resources,
                                        const ShaderParameterValues& defaults, const ShaderParameterValues* overrides,
                                        const TextureRef& baseColor)
    {
        Initialize(program);
        if (!shader) { return; }
        for (const ShaderParameter& parameter : shader->layout.parameters)
        {
            if (!parameter.usedByEntry) { continue; }
            const auto type = parameter.defaultValue.type;
            const auto& value = ResolveShaderParameterValue(parameter, defaults, overrides);
            if (type == ShaderParameterType::ByteAddressBuffer)
            {
                auto found = resources.buffers.find(value.resourceKey);
                if (found == resources.buffers.end() || !found->second) { found = resources.buffers.find(DefaultShaderResource(type)); }
                if (found == resources.buffers.end() || !found->second) { MIKU_CORE_ERROR("Missing default shader buffer"); continue; }
                Set(parameter, found->second);
            }
            else if (IsShaderTextureParameter(type))
            {
                // An explicit white override wins over the material's fallback.
                if (&value == &parameter.defaultValue && parameter.fallback != TextureFallback::White)
                {
                    if (parameter.fallback == TextureFallback::BaseColor && baseColor)
                    { Set(parameter, baseColor); continue; }
                    const auto fallback = resources.fallbackTextures.find(parameter.fallback);
                    if (fallback != resources.fallbackTextures.end() && fallback->second)
                    { Set(parameter, fallback->second); continue; }
                }
                auto found = resources.textures.find(value.resourceKey);
                const auto valid = [&] {
                    return found != resources.textures.end() && found->second.linear && found->second.linear->type == type;
                };
                if (!valid()) { found = resources.textures.find(DefaultShaderResource(type)); }
                if (!valid()) { MIKU_CORE_ERROR("Missing default shader texture"); continue; }
                const auto& views = found->second;
                Set(parameter, parameter.srgb && views.srgb ? views.srgb : views.linear);
            }
            else
            {
                Set(parameter, value);
            }
        }
    }

    void ShaderBindings::Set(const ShaderParameter& field, const TextureRef& texture)
    {
        textures.push_back({field.byteOffset, texture});
    }

    void ShaderBindings::Set(const ShaderParameter& field, const BufferRef& buffer)
    {
        buffers.push_back({field.byteOffset, buffer});
    }

    void ShaderBindings::Set(const ShaderParameter& field, const ShaderParameterValue& value)
    {
        const auto offset = field.byteOffset / sizeof(uint32);
        const auto width = ShaderParameterComponents(value.type);
        if (field.byteOffset % sizeof(uint32) || !field.Accepts(value) || IsShaderResourceParameter(value.type) ||
            offset > words.size() || width > words.size() - offset)
        {
            MIKU_CORE_ERROR("Invalid numeric shader binding for {}", field.name);
            return;
        }
        std::memcpy(words.data() + offset, value.numbers.data(), width * sizeof(float));
    }
}
