#pragma once
#include "DetailsTypes.h"

namespace MIKU::Inspector
{
    bool DrawNumericParameter(const ShaderParameter& parameter, ShaderParameterValue& value,
                              bool hasOverride, bool& reset, bool mixed = false);

    bool DrawShaderReference(const InspectorAssets& assets, const std::string& effectiveShader,
                             std::string_view origin, bool mixed, bool hasOverride, ShaderAssignment& request);

    void DrawPassShader(const InspectorAssets& assets, ShaderTarget domain, const std::string& shader,
                        const ShaderParameterValues& values, const EntityRegistry& registry, const std::vector<SceneEntity>& targets,
                        ShaderAssignment& assignment, ShaderParameterEdit& pending);

    // Draw rows in the current inspector property table.
    void DrawShaderParameters(const InspectorAssets& assets, const std::string& shader,
        const std::string& slot, const ShaderParameterValues& imported, const EntityRegistry& registry,
        const std::vector<SceneEntity>& targets, const MeshComponent& primary, ShaderParameterEdit& pending);
}
