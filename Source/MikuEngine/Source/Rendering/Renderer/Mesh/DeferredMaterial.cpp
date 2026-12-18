#include "mikupch.h"
#include "DeferredMaterial.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include <cstring>

namespace MIKU
{
    void BindDeferredFields(ShaderLayout& layout, ShaderResource& program)
    {
        using Record = SceneShader::DeferredMaterial;
        struct Field { std::string_view type, name; uint32 offset, bytes; };
        static constexpr Field fields[] = {
#define MIKU_VALUE(Type, Name) {#Type, #Name, offsetof(Record, Name), sizeof(Record::Name)},
#define MIKU_TEXTURE(Type, Name) {#Type, #Name, offsetof(Record, Name), 0},
#include "Shared/DeferredMaterial.inc"
#undef MIKU_TEXTURE
#undef MIKU_VALUE
        };
        const auto bind = [&](ShaderParameter& parameter, bool primitive) {
            for (const auto& field : fields)
            {
                if (parameter.name != field.name || ShaderParameterTypeName(parameter.defaultValue.type) != field.type) { continue; }
                // The full-screen programs consume fields even if neither mesh entry samples them.
                parameter.usedByEntry = true;
                program.deferredFields.push_back({parameter.byteOffset, field.offset, field.bytes, primitive});
                break;
            }
        };
        for (auto& parameter : layout.parameters) { bind(parameter, false); }
        // Animated mesh inputs are per draw and may change without a material rebind.
        for (auto& input : layout.inputs.fields)
        {
            if (input.kind == MeshInputKind::PrimitiveData) { bind(input.field, true); }
        }
    }

    // A GBuffer pixel references the original draw and instance, so adjacent materials
    // and instanced faces can share a single screen draw without sharing parameters.
    bool BindDeferredMaterial(RenderGraph& graph, const ShaderBindings& bindings, const ShaderBindings& meshInputs,
                              uint32 drawIndex, RenderGraphParameters& records)
    {
        using Record = SceneShader::DeferredMaterial;
        if (drawIndex >= UINT32_MAX / sizeof(Record)) { return Log::Error("Deferred material buffer exceeds 4 GB"); }
        const uint32 base = drawIndex * sizeof(Record);
        const size_t end = (base + sizeof(Record)) / sizeof(uint32);
        if (records.words.size() < end) { records.words.resize(end); }
        Record record{};
        record.ReflectionCube = record.EnvironmentBRDF = record.FaceShadowAnchors = UINT32_MAX;
        std::memcpy(&records.words[base / sizeof(uint32)], &record, sizeof(record));
        if (!bindings.shader) { return true; }
        for (const auto& field : bindings.shader->deferredFields)
        {
            const uint32 offset = base + field.destination;
            if (field.bytes)
            {
                const auto& words = field.primitive ? meshInputs.words : bindings.words;
                if (field.source + field.bytes > words.size() * sizeof(uint32))
                { return Log::Error("Invalid deferred material field"); }
                std::memcpy(&records.words[offset / sizeof(uint32)], &words[field.source / sizeof(uint32)], field.bytes);
                continue;
            }
            for (const auto& binding : bindings.textures)
            {
                if (binding.byteOffset == field.source && binding.owner && binding.owner->view)
                {
                    records.Bind(offset, graph.ImportExternalTexture(binding.owner->view, "DeferredTexture"));
                    break;
                }
            }
        }
        return graph.IsValid();
    }
}
