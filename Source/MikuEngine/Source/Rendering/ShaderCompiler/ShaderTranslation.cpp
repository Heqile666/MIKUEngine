#include "mikupch.h"
#include "HlslSource.h"
#include <sstream>
#include <cstring>

namespace MIKU
{
    namespace fs = std::filesystem;

    static std::string ParameterAccessors(const ShaderParameterLayout& layout)
    {
        std::ostringstream output;
        for (const ShaderParameter& parameter : layout.parameters)
        {
            const ShaderParameterType type = parameter.defaultValue.type;
            if (IsShaderResourceParameter(type))
            {
                const std::string spelling = std::string(ShaderParameterTypeName(type)) + (IsShaderTextureParameter(type) ? "<float4>" : "");
                output << spelling << " Get" << parameter.name << "() { " << spelling << " result = "
                       << SurfaceParameterReadExpression(parameter) << "; return result; }\n";
            }
            else
            {
                output << ShaderParameterTypeName(type) << " Get" << parameter.name << "() { return "
                       << SurfaceParameterReadExpression(parameter) << "; }\n";
            }
        }
        return output.str();
    }

    static std::string VertexFields(const MeshInputLayout& inputs)
    {
        if (!inputs.HasVertexAttributes()) { return {}; }
        std::ostringstream code;
        code << "#define MIKU_MESH_FIELDS";
        unsigned semantic = 0;
        for (const auto& input : inputs.fields)
        {
            if (input.kind != MeshInputKind::VertexAttribute) { continue; }
            code << " " << ShaderParameterTypeName(input.field.defaultValue.type) << " " << input.field.name
                 << " : MIKU_ATTRIBUTE" << semantic++ << ";";
        }
        code << "\n";
        return code.str();
    }

    // Both stages share VertexFields. The vertex factory owns all fixed inputs and
    // transforms. Only the typed loads below depend on the shader's requested fields.
    std::string MeshVertexTranslationUnit(const ShaderLayout& layout, bool standalone, const fs::path& source, const fs::path& includes)
    {
        std::ostringstream code;
        const auto& inputs = layout.inputs;
        if (layout.vertexModifier) { code << SurfaceTranslationUnit(layout, standalone, source, includes); }
        else
        {
            code << VertexFields(inputs)
                 << "#include \"" << (includes / "MeshSurface.hlsli").generic_u8string() << "\"\n";
        }
        code << "#include \"" << (includes / "LocalVertexFactory.hlsli").generic_u8string() << "\"\n"
             << "VertexOutput VSMain(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID) {\n"
             << "    VertexOutput result = BuildVertexOutput(vertexID, instanceID);\n"
             << "    ByteAddressBuffer data = ResourceDescriptorHeap[draw.meshInputBufferIndex];\n"
             << "    uint header = draw.meshInputOffset;\n";
        for (const auto& input : inputs.fields)
        {
            if (input.kind != MeshInputKind::VertexAttribute) { continue; }
            const auto& field = input.field;
            const auto& value = field.defaultValue;
            const auto width = ShaderParameterComponents(value.type);
            const auto load = width == 1 ? "Load" : "Load" + std::to_string(width);
            code << "    { uint descriptor = data.Load(header + " << field.byteOffset << "u);\n"
                 << "      if (descriptor != 0xffffffffu) {\n"
                 << "          ByteAddressBuffer stream = ResourceDescriptorHeap[descriptor];\n"
                 << "          result." << field.name << " = asfloat(stream." << load << "(vertexID * " << 4 * width << "u));\n"
                 << "      } else { result." << field.name << " = " << ShaderParameterTypeName(value.type) << "(";
            for (unsigned i = 0; i < width; ++i)
            {
                std::uint32_t bits;
                std::memcpy(&bits, &value.numbers[i], sizeof(bits));
                code << (i ? ", " : "") << "asfloat(" << bits << "u)";
            }
            code << "); } }\n";
            if (input.positionFromOffset)
            {
                code << "    result." << field.name << " = result.worldPosition + mul((float3x3)GetDrawTransform(result).localToWorld, result."
                     << field.name << ");\n";
            }
        }
        if (layout.vertexModifier)
        {
            // BuildVertexOutput has already applied firstInstance for this draw range.
            code << MeshDataAssignments(inputs, "result", "data")
                 << "    ModifySurfaceVertex(result);\n";
        }
        code << "    return result;\n}\n";
        return code.str();
    }

    std::string SurfaceTranslationUnit(const ShaderLayout& layout, bool standalone, const fs::path& source,
                                       const fs::path& includeDirectory)
    {
        return VertexFields(layout.inputs) +
            "#include \"" + (includeDirectory / "MeshSurface.hlsli").generic_u8string() + "\"\n" +
            "#include \"" + (includeDirectory / "MeshLighting.hlsli").generic_u8string() + "\"\n" +
            (standalone ? std::string{} : "#define MIKU_SHADER_DESCRIPTOR 1\n" + ParameterAccessors(layout)) +
            "#include \"" + source.generic_u8string() + "\"\n";
    }
}
