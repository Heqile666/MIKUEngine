#pragma once
#include "ScenePanels.h"

namespace MIKU::Inspector
{
    bool DrawSlotShaderReference(const InspectorAssets& assets, const std::string& effectiveShader,
                                 std::string_view origin, bool mixed, bool hasOverride, ShaderAssignment& request);

    // Draw rows in the current inspector property table.
    void DrawShaderParameters(const InspectorAssets& assets, const std::string& shader,
        const std::string& slot, const ShaderParameterValues& imported, const EntityRegistry& registry,
        const std::vector<SceneEntity>& targets, const MeshComponent& primary, ShaderParameterEdit& pending);
}
