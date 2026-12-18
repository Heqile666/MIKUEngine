#pragma once
#include "InspectorProperties.h"
#include "DetailsTypes.h"

namespace MIKU::Inspector
{
    template<class T>
    void DrawLight(InspectorGroup<T>& group, LightDirectionDrag& drag, const ShaderParameterLayout* layout);
    void DrawAudioSource(InspectorGroup<AudioSourceComponent>& group, SceneEntity entity, const InspectorAssets& assets,
                         std::string& filter, std::string& error);
    void DrawParticleEmitter(InspectorGroup<ParticleEmitterComponent>& group);
    void DrawPostProcessVolume(InspectorGroup<PostProcessVolumeComponent>& group, const InspectorAssets& assets,
                               ShaderAssignment& assignment, ShaderParameterEdit& pending,
                               PostProcessMaterialDraft& draft);
    void DrawEnvironment(InspectorGroup<WorldEnvironmentComponent>& group, const InspectorAssets& assets,
                         LightingModelAssignment& assignment, ShaderParameterEdit& pending);
    bool DrawWorldSettings(EntityRegistry& registry);
}
