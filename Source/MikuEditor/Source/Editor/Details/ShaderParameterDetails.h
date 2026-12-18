#pragma once
#include "DetailsTypes.h"
#include "InspectorProperties.h"

namespace MIKU::Inspector
{
    bool DrawNumericParameter(const ShaderParameter& parameter, ShaderParameterValue& value,
                              bool hasOverride, bool& reset, bool mixed = false);

    bool DrawAssetReference(const InspectorAssets& assets, const std::string& key,
                             std::string_view origin, bool mixed, bool hasOverride, ShaderAssignment& request,
                            bool offerSaveMaterial = false);

    void DrawPostProcessMaterialEditor(const InspectorAssets& assets, PostProcessMaterialDraft& draft,
                                       ShaderAssignment& assignment, ShaderParameterEdit& pending);
    void DrawEnvironmentParameters(const InspectorAssets& assets, ShaderTarget domain, const std::string& shader,
                        const ShaderParameterValues& values, const EntityRegistry& registry, const std::vector<SceneEntity>& targets,
                        ShaderParameterEdit& pending);

    enum class ShaderParameterSection { Values, Textures };

    void DrawShaderParameters(ShaderParameterSection section, const ShaderParameterLayout& layout,
                              const InspectorAssets& assets, const std::string& shader, const MeshSlot& slot,
                              const InspectorGroup<MeshComponent>& group, const std::vector<SceneEntity>& targets,
                              ShaderParameterEdit& pending);
}
