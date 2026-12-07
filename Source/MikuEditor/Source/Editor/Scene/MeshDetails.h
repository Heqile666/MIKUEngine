#pragma once
#include "InspectorProperties.h"
#include "ScenePanels.h"

namespace MIKU::Inspector
{
    std::vector<SceneEntity> MeshEntities(const EntityRegistry& registry, const std::vector<SceneEntity>& selection);
    void DrawMeshDetails(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                         MeshAssignment& pendingModel, ShaderAssignment& pendingShader, std::string& selectedBone,
                         const InspectorAssets& assets, ShaderParameterEdit& pendingParameter);
    void DrawMeshMaterials(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets,
                           ShaderAssignment& pendingShader, ShaderParameterEdit& pendingParameter, MaterialSlotTextureEdit& pendingTexture);
}
