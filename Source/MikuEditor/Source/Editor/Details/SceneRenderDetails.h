#pragma once
#include "InspectorProperties.h"
#include "DetailsTypes.h"

namespace MIKU::Inspector
{
    template<class T>
    void DrawLight(InspectorGroup<T>& group, LightDirectionDrag& drag, const ShaderParameterLayout* layout);
    void DrawPostProcessVolume(InspectorGroup<PostProcessVolumeComponent>& group, const InspectorAssets& assets,
                               ShaderAssignment& assignment, ShaderParameterEdit& pending);
    void DrawEnvironment(InspectorGroup<WorldEnvironmentComponent>& group, const InspectorAssets& assets,
                         ShaderAssignment& assignment, ShaderParameterEdit& pending);
    bool DrawWorldSettings(EntityRegistry& registry);
}
