#include "mikupch.h"
#include "SurfaceShaderReflection.h"
#include "Rendering/Shader/GBufferFormats.h"
#include "Rendering/Shader/ShaderLayout.h"
#include <windows.h>
#include <oaidl.h>
#include <dxcapi.h>
#include <d3d12shader.h>
#include <wrl/client.h>

namespace MIKU
{
    namespace
    {
        // A PSO accepts missing MRT outputs, but lighting needs all five attachments.
        bool CheckGBufferOutputs(ID3D12ShaderReflection& reflection, UINT count)
        {
            std::array<bool, GBufferFormats.size()> seen{};
            if (count != seen.size()) { return false; }
            for (UINT i = 0; i < count; ++i)
            {
                D3D12_SIGNATURE_PARAMETER_DESC output{};
                if (FAILED(reflection.GetOutputParameterDesc(i, &output)) || output.SystemValueType != D3D_NAME_TARGET ||
                    output.SemanticIndex >= seen.size() || seen[output.SemanticIndex]) { return false; }
                seen[output.SemanticIndex] = true;
                const auto& format = RenderBackendGetTextureFormatDesc(GBufferFormats[output.SemanticIndex]);
                const auto type = format.Type == RenderBackendTextureFormatType::Uint
                    ? D3D_REGISTER_COMPONENT_UINT32 : D3D_REGISTER_COMPONENT_FLOAT32;
                if (output.ComponentType != type || output.Mask != (1u << format.channels) - 1u) { return false; }
            }
            return true;
        }

        bool CheckGlobalVariables(ID3D12ShaderReflectionConstantBuffer& globals, const ShaderParameterLayout& layout, ShaderParameterUsage& usage,
                                  const std::filesystem::path& source, std::string* error)
        {
            D3D12_SHADER_BUFFER_DESC buffer{};
            if (FAILED(globals.GetDesc(&buffer))) { return Log::Error("Cannot reflect shader constants in " + source.u8string(), error); }
            for (UINT i = 0; i < buffer.Variables; ++i)
            {
                ID3D12ShaderReflectionVariable* variable = globals.GetVariableByIndex(i);
                D3D12_SHADER_VARIABLE_DESC field{};
                if (!variable || FAILED(variable->GetDesc(&field)))
                { return Log::Error("Cannot reflect shader parameter in " + source.u8string(), error); }
                if (!(field.uFlags & D3D_SVF_USED)) { continue; }
                const ShaderParameter* parameter = layout.Find(field.Name);
                ID3D12ShaderReflectionType* reflectedType = variable->GetType();
                D3D12_SHADER_TYPE_DESC type{};
                if (!parameter || !reflectedType || FAILED(reflectedType->GetDesc(&type)) ||
                    type.Type != D3D_SVT_FLOAT || (type.Class != D3D_SVC_SCALAR && type.Class != D3D_SVC_VECTOR) ||
                    type.Elements != 0 || type.Rows != 1 || IsShaderResourceParameter(parameter->defaultValue.type) ||
                    type.Columns != ShaderParameterComponents(parameter->defaultValue.type))
                {
                    return Log::Error(source.u8string() + ": unsupported global '" + field.Name +
                        "'. Declare editable float, float2, float3 or float4 parameters at the top of the main HLSL file.", error);
                }
                usage.Mark(*parameter);
            }
            return true;
        }
    }

    bool ValidateSurfaceShaderReflection(IDxcContainerReflection& container, IDxcBlob& dxil, const std::string& entry,
        const ShaderParameterLayout& layout, ShaderParameterUsage& usage, const std::filesystem::path& source, std::string* error)
    {
        usage.mask.assign(layout.byteSize / 4, '0');
        UINT32 part = 0;
        Microsoft::WRL::ComPtr<ID3D12ShaderReflection> reflection;
        D3D12_SHADER_DESC shader{};
        if (FAILED(container.Load(&dxil)) || FAILED(container.FindFirstPartKind(DXC_PART_DXIL, &part)) ||
            FAILED(container.GetPartReflection(part, IID_PPV_ARGS(&reflection))) || FAILED(reflection->GetDesc(&shader)))
        { return Log::Error("Cannot reflect mesh shader " + source.u8string(), error); }

        if (entry == "GBufferPSMain" && !CheckGBufferOutputs(*reflection.Get(), shader.OutputParameters))
        { return Log::Error(source.u8string() + ": GBufferPSMain requires float4 SV_Target0 through SV_Target3 and uint2 SV_Target4", error); }

        for (UINT i = 0; i < shader.BoundResources; ++i)
        {
            D3D12_SHADER_INPUT_BIND_DESC binding{};
            if (FAILED(reflection->GetResourceBindingDesc(i, &binding)))
            { return Log::Error("Cannot read a shader resource binding in " + source.u8string(), error); }
            const std::string name(binding.Name);
            if (binding.Type == D3D_SIT_CBUFFER && name == "$Globals")
            {
                ID3D12ShaderReflectionConstantBuffer* globals = reflection->GetConstantBufferByName(binding.Name);
                if (!globals) { return Log::Error("Missing reflected global constants in " + source.u8string(), error); }
                if (!CheckGlobalVariables(*globals, layout, usage, source, error)) { return false; }
                continue;
            }
            // MeshSurface.hlsli supplies these bindings through the shared mesh root signature.
            if ((binding.Type == D3D_SIT_CBUFFER && name == "bindings" && binding.BindPoint == 999 && binding.Space == 0) ||
                (binding.Type == D3D_SIT_SAMPLER && binding.Space == 0 && binding.BindCount == 1 &&
                 binding.BindPoint >= 100 && binding.BindPoint <= 113)) { continue; }
            const ShaderParameter* texture = layout.Find(name);
            if (texture && binding.BindCount == 1)
            {
                const ShaderParameterType type = texture->defaultValue.type;
                if ((type == ShaderParameterType::Texture2D && binding.Type == D3D_SIT_TEXTURE && binding.Dimension == D3D_SRV_DIMENSION_TEXTURE2D) ||
                    (type == ShaderParameterType::TextureCube && binding.Type == D3D_SIT_TEXTURE && binding.Dimension == D3D_SRV_DIMENSION_TEXTURECUBE) ||
                    (type == ShaderParameterType::Texture3D && binding.Type == D3D_SIT_TEXTURE && binding.Dimension == D3D_SRV_DIMENSION_TEXTURE3D) ||
                    (type == ShaderParameterType::ByteAddressBuffer && binding.Type == D3D_SIT_BYTEADDRESS))
                {
                    usage.Mark(*texture);
                    continue;
                }
            }
            return Log::Error(source.u8string() + ": unsupported resource '" + name +
                "'. Declare editable texture or buffer inputs in the main HLSL file and use the shared scene samplers.", error);
        }
        return true;
    }
}
