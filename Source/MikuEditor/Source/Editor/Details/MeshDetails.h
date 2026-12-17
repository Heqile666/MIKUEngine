#pragma once
#include "InspectorProperties.h"
#include "DetailsTypes.h"

namespace MIKU::Inspector
{
    std::vector<SceneEntity> MeshEntities(const EntityRegistry& registry, const std::vector<SceneEntity>& selection);
    const MeshAssetInfo* FindModelInfo(const std::vector<PanelMeshOption>& models, const MeshComponent& mesh);
    void DrawMeshInputs(InspectorGroup<MeshComponent>& group, const MeshAssetInfo* info, const InspectorAssets& assets);
    // Returns true when the instance summary was used to open the instance editor.
    bool DrawMeshDetails(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                         MeshAssignment& pendingModel, std::string& selectedBone, const InspectorAssets& assets);
    void DrawMeshInstances(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                           const InspectorAssets& assets);
    bool MatchesMeshBatches(const MeshComponent& mesh, const std::vector<PanelMeshOption>& models,
                            const PrimitiveSceneProxy* primitive, const std::string& filter);
    void DrawMeshBatches(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                         const InspectorAssets& assets, ShaderAssignment& pendingShader,
                         ShaderParameterEdit& pendingParameter, SlotTextureEdit& pendingTexture);
}
