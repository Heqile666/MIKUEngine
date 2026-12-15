#include "mikupch.h"
#include "LightSceneProxy.h"
#include <cstring>

namespace MIKU
{
    void LightSceneProxy::SetParameters(const ShaderParameterLayout& layout, const ShaderParameterValues& values)
    {
        parameters.assign(layout.byteSize / sizeof(uint32), 0);
        for (const auto& field : layout.parameters)
        {
            const float value = ResolveShaderParameterValue(field, values).numbers[0];
            auto& word = parameters[field.byteOffset / sizeof(uint32)];
            if (field.unsignedInteger) { word = static_cast<uint32>(value); }
            else { std::memcpy(&word, &value, sizeof(value)); }
        }
    }
}
