#include "mikupch.h"
#include "MeshBatch.h"
#include <cstring>

namespace MIKU
{
    void MeshBatch::UpdatePrimitiveVector(const std::string& name, const glm::vec4& value)
    {
        if (!surface || !surface->parameters.shader) { return; }
        const auto& layout = surface->parameters.shader->layout.inputs;
        for (const auto& input : layout.fields)
        {
            const auto& field = input.field;
            if (input.kind != MeshInputKind::PrimitiveData || field.name != name ||
                field.defaultValue.type != ShaderParameterType::Float4) { continue; }
            const auto offset = field.byteOffset / sizeof(uint32);
            if (offset + 4 <= meshInputs.words.size())
            { std::memcpy(meshInputs.words.data() + offset, &value.x, 4 * sizeof(float)); }
            return;
        }
    }

    void MeshBatch::UpdateInstanceVectors(const std::string& name, const std::vector<glm::vec4>& values)
    {
        if (!surface || !surface->parameters.shader) { return; }
        const auto& layout = surface->parameters.shader->layout.inputs;
        if (!layout.instanceStride || layout.headerBytes + values.size() * layout.instanceStride > meshInputs.words.size() * sizeof(uint32))
        { return; }
        for (const auto& input : layout.fields)
        {
            const auto& field = input.field;
            if (input.kind != MeshInputKind::InstanceData || field.name != name ||
                field.defaultValue.type != ShaderParameterType::Float4) { continue; }
            size_t offset = (layout.headerBytes + field.byteOffset) / sizeof(uint32);
            for (const auto& value : values)
            {
                std::memcpy(meshInputs.words.data() + offset, &value.x, 4 * sizeof(float));
                offset += layout.instanceStride / sizeof(uint32);
            }
            return;
        }
    }

    void MeshBatch::BindInputs(const std::map<std::string, MeshAttributeStream>& attributes,
                               const ShaderParameterValues& primitive, const std::vector<const ShaderParameterValues*>& instances)
    {
        meshInputs = {};
        if (!surface) { return; }
        const auto& shader = surface->parameters.shader;
        if (!shader || shader->layout.inputs.fields.empty()) { return; }
        const auto& layout = shader->layout.inputs;
        auto& output = meshInputs;
        const size_t count = instances.empty() ? 1 : instances.size();
        output.words.resize((layout.headerBytes + count * layout.instanceStride) / sizeof(uint32));
        for (const MeshInput& input : layout.fields)
        {
            const ShaderParameter& field = input.field;
            const auto width = ShaderParameterComponents(field.defaultValue.type);
            const auto offset = field.byteOffset / sizeof(uint32);
            if (input.kind == MeshInputKind::VertexAttribute)
            {
                const auto found = attributes.find(input.attribute);
                output.words[offset] = UINT32_MAX; // Missing or different width uses the shader default.
                if (found != attributes.end() && found->second.components == width)
                {
                    const auto& buffer = found->second.buffer;
                    output.buffers.push_back({field.byteOffset, buffer});
                }
                continue;
            }
            const auto write = [&](size_t base, const ShaderParameterValues* data) {
                const auto* value = &field.defaultValue;
                if (data)
                {
                    const auto found = data->find(field.name);
                    if (found != data->end() && found->second.type == value->type) { value = &found->second; }
                }
                std::memcpy(output.words.data() + base / sizeof(uint32) + offset, value->numbers.data(), width * sizeof(float));
            };
            if (input.kind == MeshInputKind::PrimitiveData) { write(0, &primitive); continue; }
            for (size_t i = 0; i < count; ++i)
            {
                write(layout.headerBytes + layout.instanceStride * i, instances.empty() ? nullptr : instances[i]);
            }
        }
    }
}
