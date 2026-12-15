#include "mikupch.h"
#include "ShaderBindings.h"
#include "RenderResources.h"
#include <cstring>

namespace MIKU
{
    void ShaderBindings::Initialize(const ShaderRef& program)
    {
        shader = program;
        words.assign(program->layout.byteSize / sizeof(uint32), 0);
        textures.clear();
        buffers.clear();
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
