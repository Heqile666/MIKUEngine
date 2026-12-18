#pragma once
#include "InspectorProperties.h"
#include "DetailsTypes.h"

namespace MIKU::Inspector
{
    std::vector<SceneEntity> MeshEntities(const EntityRegistry& registry, const std::vector<SceneEntity>& selection);
    const MeshAssetInfo* FindModelInfo(const std::vector<PanelMeshOption>& models, const MeshComponent& mesh);
    std::string SectionName(const MeshAssetInfo& info, size_t section);
    struct MeshGroupHeading
    {
        const char* table;
        const char* id;
        const char* label;
        const char* hint;
        bool defaultOpen = false;
        const char* valueLabel = nullptr;
    };
    bool BeginMeshGroup(const MeshGroupHeading& heading, size_t count, bool filtered);
    void EndMeshGroup();
    void DrawMeshInputs(InspectorGroup<MeshComponent>& group, const MeshAssetInfo* info, const InspectorAssets& assets);
    // Returns true when the instance summary was used to open the instance editor.
    bool DrawMeshDetails(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                         MeshAssignment& pendingModel, std::string& selectedBone, const InspectorAssets& assets);
    void DrawMeshInstances(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                           const InspectorAssets& assets);
    bool MatchesMeshSections(const MeshComponent& mesh, const std::vector<PanelMeshOption>& models,
                            const InspectorAssets& assets, const std::string& filter);
    void DrawMeshSections(InspectorGroup<MeshComponent>& group, const std::vector<PanelMeshOption>& models,
                         const InspectorAssets& assets, ShaderAssignment& pendingShader,
                         ShaderParameterEdit& pendingParameter);
}
